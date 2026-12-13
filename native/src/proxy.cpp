// ELanguageWPF - WPF_Proxy 本地 TCP 代理
//
// 客户端连本地监听端口，代理连目标主机/端口；两个方向分别触发
// 发送封包（客户端->服务器）和 收到封包（服务器->客户端），
// 事件里可 改写封包/丢弃封包。适合 Ruffle/WebView2 等独立进程，
// 只要把 SWF/网页的连接目标改成本机监听端口即可。
#include "elwp.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "ws2_32.lib")

struct ProxyState
{
    CUnit* unit;
    SOCKET listen;
    volatile LONG stop;
    volatile LONG refs;
    CRITICAL_SECTION cs;
    SOCKET clients[64];
    INT clientCount;
    HANDLE acceptThread;
};

struct ProxyConn
{
    ProxyState* state;
    SOCKET from;
    SOCKET to;
    INT eventIndex;   // 0=发送封包（client->server），1=收到封包（server->client）
};

static volatile LONG g_wsaRefs = 0;
static CRITICAL_SECTION g_wsaCs;
static BOOL g_wsaCsReady = FALSE;

static void WsaAddRef()
{
    if (!g_wsaCsReady)
    {
        InitializeCriticalSection(&g_wsaCs);
        g_wsaCsReady = TRUE;
    }
    EnterCriticalSection(&g_wsaCs);
    if (g_wsaRefs++ == 0)
    {
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
    }
    LeaveCriticalSection(&g_wsaCs);
}

static void WsaRelease()
{
    EnterCriticalSection(&g_wsaCs);
    if (--g_wsaRefs == 0) WSACleanup();
    LeaveCriticalSection(&g_wsaCs);
}

static void StateAddRef(ProxyState* st)
{
    InterlockedIncrement(&st->refs);
}

static void StateRelease(ProxyState* st)
{
    if (InterlockedDecrement(&st->refs) == 0)
    {
        DeleteCriticalSection(&st->cs);
        free(st);
    }
}

static void StateCloseClients(ProxyState* st)
{
    EnterCriticalSection(&st->cs);
    for (INT i = 0; i < st->clientCount; i++)
    {
        if (st->clients[i] != INVALID_SOCKET)
        {
            closesocket(st->clients[i]);
            st->clients[i] = INVALID_SOCKET;
        }
    }
    st->clientCount = 0;
    LeaveCriticalSection(&st->cs);
}

static BOOL SendAll(SOCKET s, const BYTE* data, INT size)
{
    INT off = 0;
    while (off < size)
    {
        int n = send(s, (const char*)data + off, size - off, 0);
        if (n <= 0) return FALSE;
        off += n;
    }
    return TRUE;
}

static DWORD WINAPI RelayThread(LPVOID param)
{
    ProxyConn* conn = (ProxyConn*)param;
    ProxyState* st = conn->state;
    BYTE buf[8192];
    for (;;)
    {
        if (st->stop) break;
        int n = recv(conn->from, (char*)buf, sizeof(buf), 0);
        if (n <= 0) break;

        BYTE* repl = NULL;
        INT replSize = 0;
        BOOL drop = FALSE;
        if (PacketProxyCapture(st->unit, conn->eventIndex, buf, n, &repl, &replSize, &drop))
        {
            if (drop) { free(repl); continue; }
            if (repl != NULL)
            {
                if (!SendAll(conn->to, repl, replSize)) { free(repl); break; }
                free(repl);
                continue;
            }
        }
        free(repl);
        if (!SendAll(conn->to, buf, n)) break;
    }
    closesocket(conn->from);
    closesocket(conn->to);
    StateRelease(st);
    free(conn);
    return 0;
}

static DWORD WINAPI AcceptThread(LPVOID param)
{
    ProxyState* st = (ProxyState*)param;
    while (!st->stop)
    {
        sockaddr_in peer;
        int len = sizeof(peer);
        SOCKET client = accept(st->listen, (sockaddr*)&peer, &len);
        if (client == INVALID_SOCKET) break;
        if (st->stop) { closesocket(client); break; }

        CUnit* u = st->unit;
        hostent* he = gethostbyname(u->prop.proxyHost);
        if (he == NULL || he->h_addr_list[0] == NULL)
        {
            closesocket(client);
            continue;
        }
        sockaddr_in target;
        ZeroMemory(&target, sizeof(target));
        target.sin_family = AF_INET;
        target.sin_port = htons((u_short)u->prop.proxyTargetPort);
        memcpy(&target.sin_addr, he->h_addr_list[0], 4);

        SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (server == INVALID_SOCKET ||
            connect(server, (sockaddr*)&target, sizeof(target)) != 0)
        {
            if (server != INVALID_SOCKET) closesocket(server);
            closesocket(client);
            continue;
        }

        EnterCriticalSection(&st->cs);
        if (st->clientCount < 64)
            st->clients[st->clientCount++] = client;
        LeaveCriticalSection(&st->cs);

        for (INT dir = 0; dir < 2; dir++)
        {
            ProxyConn* conn = (ProxyConn*)malloc(sizeof(ProxyConn));
            if (conn == NULL) continue;
            conn->state = st;
            conn->from = (dir == 0) ? client : server;
            conn->to = (dir == 0) ? server : client;
            conn->eventIndex = dir;
            StateAddRef(st);
            HANDLE th = CreateThread(NULL, 0, RelayThread, conn, 0, NULL);
            if (th != NULL) CloseHandle(th);
            else { StateRelease(st); free(conn); }
        }
    }
    StateRelease(st);
    return 0;
}

void ProxyApply(CUnit* u)
{
    if (u == NULL || u->kind != K_PROXY) return;
    ProxyStop(u);
    if (u->prop.proxyEnabled == 0 || u->design) return;

    ProxyState* st = (ProxyState*)calloc(1, sizeof(ProxyState));
    if (st == NULL) return;
    st->unit = u;
    st->listen = INVALID_SOCKET;
    st->stop = 0;
    st->refs = 1;   // 组件自身持有
    InitializeCriticalSection(&st->cs);
    for (INT i = 0; i < 64; i++) st->clients[i] = INVALID_SOCKET;

    WsaAddRef();
    st->listen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (st->listen == INVALID_SOCKET)
    {
        WsaRelease();
        StateRelease(st);
        return;
    }
    BOOL reuse = TRUE;
    setsockopt(st->listen, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));

    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((u_short)u->prop.proxyListen);
    if (bind(st->listen, (sockaddr*)&addr, sizeof(addr)) != 0 ||
        listen(st->listen, 16) != 0)
    {
        closesocket(st->listen);
        WsaRelease();
        StateRelease(st);
        return;
    }

    st->acceptThread = CreateThread(NULL, 0, AcceptThread, st, 0, NULL);
    if (st->acceptThread == NULL)
    {
        closesocket(st->listen);
        WsaRelease();
        StateRelease(st);
        return;
    }
    u->proxyState = st;
}

void ProxyStop(CUnit* u)
{
    if (u == NULL || u->proxyState == NULL) return;
    ProxyState* st = (ProxyState*)u->proxyState;
    u->proxyState = NULL;
    st->stop = 1;
    if (st->listen != INVALID_SOCKET)
    {
        closesocket(st->listen);
        st->listen = INVALID_SOCKET;
    }
    StateCloseClients(st);
    if (st->acceptThread != NULL)
    {
        WaitForSingleObject(st->acceptThread, 800);
        CloseHandle(st->acceptThread);
        st->acceptThread = NULL;
    }
    WsaRelease();
    StateRelease(st);
}
