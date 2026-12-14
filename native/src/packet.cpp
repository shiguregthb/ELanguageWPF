// ELanguageWPF - Recv/Send 不可视封包组件
//
// 只 Hook 当前进程的 ws2_32!recv / ws2_32!send。Flash ActiveX（WPF_Flash）在本进程，
// 因此可以抓到它的 Socket；Ruffle/WebView2 的网络在独立子进程，抓不到。
//
// 事件是同步的：FireEvent -> E 事件处理 -> 命令 改写封包/丢弃封包 -> 回到 Hook 应用。
// 六进制文本作为事件参数，避免跨进程序列化字节集。
#include "elwp.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "psapi.lib")

typedef int (WSAAPI *PFN_RECV)(SOCKET, char*, int, int);
typedef int (WSAAPI *PFN_SEND)(SOCKET, const char*, int, int);
typedef int (WSAAPI *PFN_WSARECV)(SOCKET, LPWSABUF, DWORD, LPDWORD, LPDWORD,
                                  LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
typedef int (WSAAPI *PFN_WSASEND)(SOCKET, LPWSABUF, DWORD, LPDWORD, DWORD,
                                  LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);

static PFN_RECV  g_realRecv = NULL;
static PFN_SEND  g_realSend = NULL;
static PFN_WSARECV g_realWSARecv = NULL;
static PFN_WSASEND g_realWSASend = NULL;
static BYTE*    g_trampRecv = NULL;
static BYTE*    g_trampSend = NULL;
static BOOL     g_hooked = FALSE;
static volatile LONG g_rescanStarted = 0;
static CRITICAL_SECTION g_cs;
static BOOL     g_csReady = FALSE;

// 当前正在派发的封包；命令通过 formId/unitId 匹配。
static BOOL     g_pktActive = FALSE;
static DWORD    g_pktFormId = 0;
static DWORD    g_pktUnitId = 0;
static const BYTE* g_pktData = NULL;
static INT      g_pktSize = 0;
static BYTE*    g_pktRepl = NULL;
static INT      g_pktReplSize = 0;
static BOOL     g_pktDrop = FALSE;

static void Lock()   { if (g_csReady) EnterCriticalSection(&g_cs); }
static void Unlock() { if (g_csReady) LeaveCriticalSection(&g_cs); }

static CRITICAL_SECTION g_dispatchCs;
static BOOL g_dispatchReady = FALSE;

static void EnsureDispatchLock()
{
    if (!g_dispatchReady)
    {
        InitializeCriticalSection(&g_dispatchCs);
        g_dispatchReady = TRUE;
    }
}

// 封包 Hook 在 IE/Flash/代理的网络线程上运行，但 E 组件事件必须在组件窗口
// 所在的 UI 线程上派发。直接 FireEvent 会让 E 事件处理在任意线程执行，
// 页面加载期间容易崩溃；这里 PostMessage 到组件窗口并等待处理完成。
static void FirePacketOnUi(CUnit* u, INT eventIndex, INT argCount, const INT* args,
                           const BYTE* data, INT size)
{
    if (u == NULL || u->hwnd == NULL)
        return;
    DWORD uiThread = GetWindowThreadProcessId(u->hwnd, NULL);
    if (uiThread == GetCurrentThreadId())
    {
        FireEventBin(u, eventIndex, argCount, args, data, size);
        return;
    }

    PacketEventPacket* req = (PacketEventPacket*)calloc(1, sizeof(PacketEventPacket));
    if (req == NULL) return;
    req->unit = u;
    req->eventIndex = eventIndex;
    req->argCount = argCount;
    for (INT i = 0; i < argCount && i < 2; i++) req->args[i] = args ? args[i] : 0;
    req->data = data;
    req->size = size;
    req->done = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (req->done == NULL)
    {
        free(req);
        return;
    }
    if (!PostMessageA(u->hwnd, ELWP_MSG_PACKET_EVENT, 0, (LPARAM)req))
    {
        CloseHandle(req->done);
        free(req);
        return;
    }
    // 给 UI 线程一个有限时间；超时不能释放 req（消息可能已排队），
    // 优先避免 use-after-free，宁可泄漏极小请求。
    if (WaitForSingleObject(req->done, 5000) == WAIT_OBJECT_0)
    {
        CloseHandle(req->done);
        free(req);
    }
}

static int HexVal(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static BYTE* ParseHex(const char* s, INT* outLen)
{
    *outLen = 0;
    if (s == NULL) return NULL;
    INT cap = (INT)strlen(s) / 2 + 4;
    BYTE* out = (BYTE*)malloc((size_t)cap);
    if (out == NULL) return NULL;
    INT n = 0;
    int hi = -1;
    for (const char* p = s; *p; p++)
    {
        if (*p == ' ' || *p == ',' || *p == '\t' || *p == '\r' || *p == '\n' || *p == '-')
            continue;
        if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) { p++; continue; }
        int v = HexVal(*p);
        if (v < 0) continue;
        if (hi < 0) hi = v;
        else
        {
            if (n >= cap) break;
            out[n++] = (BYTE)((hi << 4) | v);
            hi = -1;
        }
    }
    *outLen = n;
    return out;
}

static char* ToHex(const BYTE* data, INT size)
{
    if (data == NULL || size <= 0)
    {
        char* empty = (char*)malloc(1);
        if (empty) empty[0] = 0;
        return empty;
    }
    static const char* H = "0123456789ABCDEF";
    char* out = (char*)malloc((size_t)size * 2 + 1);
    if (out == NULL) return NULL;
    for (INT i = 0; i < size; i++)
    {
        out[i * 2] = H[data[i] >> 4];
        out[i * 2 + 1] = H[data[i] & 15];
    }
    out[size * 2] = 0;
    return out;
}

static WORD SocketPort(SOCKET s)
{
    sockaddr_in addr;
    int len = sizeof(addr);
    if (getpeername(s, (sockaddr*)&addr, &len) == 0)
        return ntohs(addr.sin_port);
    len = sizeof(addr);
    if (getsockname(s, (sockaddr*)&addr, &len) == 0)
        return ntohs(addr.sin_port);
    return 0;
}

// 派发给第一个匹配的组件；返回是否产生了改写/丢弃。
struct DispatchGuard
{
    DispatchGuard() { EnsureDispatchLock(); EnterCriticalSection(&g_dispatchCs); }
    ~DispatchGuard() { LeaveCriticalSection(&g_dispatchCs); }
};

static BOOL Capture(INT kind, SOCKET s, const BYTE* data, INT size,
                    BYTE** repl, INT* replSize, BOOL* drop)
{
    *repl = NULL;
    *replSize = 0;
    *drop = FALSE;
    if (data == NULL || size <= 0) return FALSE;
    DispatchGuard dispatchGuard;

    WORD port = SocketPort(s);
    CUnit* units[128];
    INT count = SnapshotUnits(units, 128);
    for (INT i = 0; i < count; i++)
    {
        CUnit* u = units[i];
        if (u == NULL || u->kind != kind) continue;
        if (u->prop.packetEnabled == 0) continue;
        if (u->prop.packetPort != 0 && (WORD)u->prop.packetPort != port) continue;

        Lock();
        g_pktActive = TRUE;
        g_pktFormId = u->formId;
        g_pktUnitId = u->unitId;
        g_pktData = data;
        g_pktSize = size;
        g_pktRepl = NULL;
        g_pktReplSize = 0;
        g_pktDrop = FALSE;
        Unlock();

        INT args[2];
        args[0] = (INT)port;
        args[1] = size;
        FirePacketOnUi(u, 0, 2, args, data, size);

        Lock();
        *repl = g_pktRepl;
        *replSize = g_pktReplSize;
        *drop = g_pktDrop;
        g_pktRepl = NULL;
        g_pktReplSize = 0;
        g_pktActive = FALSE;
        g_pktData = NULL;
        g_pktSize = 0;
        Unlock();
        return TRUE;
    }
    return FALSE;
}

static int WSAAPI HookRecv(SOCKET s, char* buf, int len, int flags)
{
    int n = g_realRecv ? g_realRecv(s, buf, len, flags) : SOCKET_ERROR;
    if (n <= 0) return n;

    BYTE* repl = NULL;
    INT replSize = 0;
    BOOL drop = FALSE;
    if (Capture(K_RECV, s, (const BYTE*)buf, n, &repl, &replSize, &drop))
    {
        if (drop)
        {
            free(repl);
            WSASetLastError(WSAECONNRESET);
            return SOCKET_ERROR;
        }
        if (repl != NULL)
        {
            // recv 的调用方缓冲区只有 len，改写更长时只能截断。
            int copy = replSize < n ? replSize : n;
            if (copy > 0) memcpy(buf, repl, (size_t)copy);
            n = copy;
        }
    }
    free(repl);
    return n;
}

static int WSAAPI HookSend(SOCKET s, const char* buf, int len, int flags)
{
    BYTE* repl = NULL;
    INT replSize = 0;
    BOOL drop = FALSE;
    BOOL patched = Capture(K_SEND, s, (const BYTE*)buf, len, &repl, &replSize, &drop);
    if (patched && drop)
    {
        free(repl);
        return len;   // 假装发送成功，实际丢弃
    }
    if (patched && repl != NULL)
    {
        int n = g_realSend ? g_realSend(s, (const char*)repl, replSize, flags) : SOCKET_ERROR;
        free(repl);
        return n;
    }
    free(repl);
    return g_realSend ? g_realSend(s, buf, len, flags) : SOCKET_ERROR;
}

// 把多个 WSABUF 拼成连续缓冲区，便于事件/改写。
static BYTE* FlattenBuffers(LPWSABUF bufs, DWORD count, DWORD* total)
{
    *total = 0;
    if (bufs == NULL || count == 0) return NULL;
    for (DWORD i = 0; i < count; i++) *total += bufs[i].len;
    if (*total == 0) return NULL;
    BYTE* flat = (BYTE*)malloc(*total);
    if (flat == NULL) return NULL;
    DWORD off = 0;
    for (DWORD i = 0; i < count; i++)
    {
        if (bufs[i].len > 0)
        {
            memcpy(flat + off, bufs[i].buf, bufs[i].len);
            off += bufs[i].len;
        }
    }
    return flat;
}

// 只拼前 use 个有效字节（recv 的 WSABUF.len 是容量，不是实际收到的长度）。
static BYTE* FlattenBuffersN(LPWSABUF bufs, DWORD count, DWORD use, DWORD* total)
{
    *total = 0;
    if (bufs == NULL || count == 0 || use == 0) return NULL;
    BYTE* flat = (BYTE*)malloc(use);
    if (flat == NULL) return NULL;
    DWORD off = 0;
    for (DWORD i = 0; i < count && off < use; i++)
    {
        DWORD n = bufs[i].len;
        if (n > use - off) n = use - off;
        if (n > 0) { memcpy(flat + off, bufs[i].buf, n); off += n; }
    }
    *total = off;
    return flat;
}

static void SpreadBuffers(LPWSABUF bufs, DWORD count, const BYTE* flat, DWORD size)
{
    DWORD off = 0;
    for (DWORD i = 0; i < count && off < size; i++)
    {
        DWORD n = bufs[i].len;
        if (n > size - off) n = size - off;
        if (n > 0) { memcpy(bufs[i].buf, flat + off, n); off += n; }
    }
}

static int WSAAPI HookWSASend(SOCKET s, LPWSABUF bufs, DWORD count, LPDWORD sent,
                              DWORD flags, LPWSAOVERLAPPED ov, LPWSAOVERLAPPED_COMPLETION_ROUTINE done)
{
    DWORD total = 0;
    BYTE* flat = FlattenBuffers(bufs, count, &total);
    BYTE* repl = NULL;
    INT replSize = 0;
    BOOL drop = FALSE;
    BOOL patched = (flat != NULL)
        ? Capture(K_SEND, s, flat, (INT)total, &repl, &replSize, &drop) : FALSE;
    free(flat);

    if (patched && drop)
    {
        free(repl);
        if (sent) *sent = total;
        return 0;
    }
    if (patched && repl != NULL)
    {
        if (ov != NULL || done != NULL)
        {
            // overlapped WSASend 会在函数返回后继续读取 WSABUF；这里用临时
            // repl 缓冲会变成 use-after-free，导致 IE/Flash 随后的完成回调崩溃。
            // 异步发送先保持原缓冲，只让事件记录/改写请求失效，避免崩溃。
            free(repl);
            return g_realWSASend ? g_realWSASend(s, bufs, count, sent, flags, ov, done) : SOCKET_ERROR;
        }
        WSABUF one;
        one.buf = (char*)repl;
        one.len = (ULONG)replSize;
        int rc = g_realWSASend ? g_realWSASend(s, &one, 1, sent, flags, ov, done) : SOCKET_ERROR;
        free(repl);
        return rc;
    }
    free(repl);
    return g_realWSASend ? g_realWSASend(s, bufs, count, sent, flags, ov, done) : SOCKET_ERROR;
}

static int WSAAPI HookWSARecv(SOCKET s, LPWSABUF bufs, DWORD count, LPDWORD received,
                              LPDWORD flags, LPWSAOVERLAPPED ov, LPWSAOVERLAPPED_COMPLETION_ROUTINE done)
{
    int rc = g_realWSARecv ? g_realWSARecv(s, bufs, count, received, flags, ov, done) : SOCKET_ERROR;
    // 只处理同步完成；overlapped/IO_PENDING 的完成回调里没有原始调用栈，暂不改写。
    if (rc == 0 && received != NULL && *received > 0 && (flags == NULL || (*flags & MSG_PARTIAL) == 0))
    {
        DWORD total = 0;
        BYTE* flat = FlattenBuffersN(bufs, count, *received, &total);
        if (flat != NULL && total > 0)
        {
            BYTE* repl = NULL;
            INT replSize = 0;
            BOOL drop = FALSE;
            if (Capture(K_RECV, s, flat, (INT)total, &repl, &replSize, &drop))
            {
                if (drop)
                {
                    free(repl);
                    free(flat);
                    WSASetLastError(WSAECONNRESET);
                    return SOCKET_ERROR;
                }
                if (repl != NULL)
                {
                    DWORD copy = (DWORD)replSize;
                    if (copy > total) copy = total;
                    SpreadBuffers(bufs, count, repl, copy);
                    *received = copy;
                }
            }
            free(repl);
            free(flat);
        }
    }
    return rc;
}

// 用 IAT Hook，不修改 ws2_32 的代码段。这样不会因函数序言长度/热补丁跳转
// 识别错误而崩溃；缺点是只覆盖静态导入 recv/send 的模块（Flash ActiveX 通常就是）。
static WORD ExportOrdinal(HMODULE mod, void* target)
{
    if (mod == NULL || target == NULL) return 0;
    BYTE* base = (BYTE*)mod;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (dir.VirtualAddress == 0) return 0;
    IMAGE_EXPORT_DIRECTORY* exp = (IMAGE_EXPORT_DIRECTORY*)(base + dir.VirtualAddress);

    DWORD* funcs = (DWORD*)(base + exp->AddressOfFunctions);
    WORD* ords = (WORD*)(base + exp->AddressOfNameOrdinals);
    for (DWORD i = 0; i < exp->NumberOfNames; i++)
    {
        if (base + funcs[ords[i]] == (BYTE*)target)
            return (WORD)(exp->Base + ords[i]);
    }
    return 0;
}

static BOOL PatchModuleIat(HMODULE mod, void* target, WORD ordinal, void* detour, void** realOut)
{
    if (mod == NULL || target == NULL) return FALSE;
    BYTE* base = (BYTE*)mod;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return FALSE;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return FALSE;

    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) return FALSE;

    BOOL patched = FALSE;
    IMAGE_IMPORT_DESCRIPTOR* imp =
        (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress);
    for (; imp->Name != 0; imp++)
    {
        const char* dll = (const char*)(base + imp->Name);
        if (_stricmp(dll, "ws2_32.dll") != 0) continue;
        IMAGE_THUNK_DATA* orig = imp->OriginalFirstThunk
            ? (IMAGE_THUNK_DATA*)(base + imp->OriginalFirstThunk) : NULL;
        IMAGE_THUNK_DATA* iat = (IMAGE_THUNK_DATA*)(base + imp->FirstThunk);
        if (iat == NULL) continue;
        // 既支持按地址（普通 name import），也支持按序号（fnesim/Flash 常见 ordinal import）。
        for (INT i = 0; i < 4096; i++, iat++)
        {
            if (iat->u1.Function == 0) break;
            BOOL match = ((void*)(ULONG_PTR)iat->u1.Function == target);
            if (!match && orig != NULL && ordinal != 0 &&
                IMAGE_SNAP_BY_ORDINAL(orig[i].u1.Ordinal) &&
                IMAGE_ORDINAL(orig[i].u1.Ordinal) == ordinal)
                match = TRUE;
            if (!match) continue;

            if (realOut != NULL && *realOut == NULL) *realOut = (void*)(ULONG_PTR)iat->u1.Function;
            DWORD oldProtect = 0;
            if (!VirtualProtect(&iat->u1.Function, sizeof(void*),
                                PAGE_EXECUTE_READWRITE, &oldProtect))
                continue;
            iat->u1.Function = (ULONG_PTR)detour;
            VirtualProtect(&iat->u1.Function, sizeof(void*), oldProtect, &oldProtect);
            patched = TRUE;
        }
    }
    return patched;
}

static void PatchAllModules()
{
    HMODULE ws2 = GetModuleHandleA("ws2_32.dll");
    if (ws2 == NULL) ws2 = LoadLibraryA("ws2_32.dll");
    void* targetRecv = ws2 ? (void*)GetProcAddress(ws2, "recv") : NULL;
    void* targetSend = ws2 ? (void*)GetProcAddress(ws2, "send") : NULL;
    void* targetWSARecv = ws2 ? (void*)GetProcAddress(ws2, "WSARecv") : NULL;
    void* targetWSASend = ws2 ? (void*)GetProcAddress(ws2, "WSASend") : NULL;
    WORD ordRecv = ExportOrdinal(ws2, targetRecv);
    WORD ordSend = ExportOrdinal(ws2, targetSend);
    WORD ordWSARecv = ExportOrdinal(ws2, targetWSARecv);
    WORD ordWSASend = ExportOrdinal(ws2, targetWSASend);

    HMODULE mods[256];
    DWORD needed = 0;
    if (!EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &needed))
        return;
    DWORD count = needed / sizeof(HMODULE);
    if (count > 256) count = 256;
    for (DWORD i = 0; i < count; i++)
    {
        PatchModuleIat(mods[i], targetRecv, ordRecv, (void*)HookRecv, (void**)&g_realRecv);
        PatchModuleIat(mods[i], targetSend, ordSend, (void*)HookSend, (void**)&g_realSend);
        PatchModuleIat(mods[i], targetWSARecv, ordWSARecv, (void*)HookWSARecv, (void**)&g_realWSARecv);
        PatchModuleIat(mods[i], targetWSASend, ordWSASend, (void*)HookWSASend, (void**)&g_realWSASend);
    }
    g_hooked = (g_realRecv != NULL || g_realSend != NULL ||
                g_realWSARecv != NULL || g_realWSASend != NULL);
}

// Flash ActiveX / 目标 DLL 可能在 Recv/Send 创建之后才加载；定时补扫，
// 只补新模块的 IAT，已经替换成 detour 的条目不会再匹配。
static DWORD WINAPI PacketRescanThread(LPVOID)
{
    for (;;)
    {
        Sleep(700);
        Lock();
        PatchAllModules();
        Unlock();
    }
    return 0;
}

void PacketEnsureHook()
{
    if (!g_csReady)
    {
        InitializeCriticalSection(&g_cs);
        g_csReady = TRUE;
    }
    Lock();
    if (!g_hooked)
        PatchAllModules();
    Unlock();

    if (InterlockedCompareExchange(&g_rescanStarted, 1, 0) == 0)
    {
        HANDLE th = CreateThread(NULL, 0, PacketRescanThread, NULL, 0, NULL);
        if (th != NULL) CloseHandle(th);
    }
}

// 供本地代理复用：不依赖 Socket 端口，直接对指定组件派发事件。
BOOL PacketProxyCapture(CUnit* u, INT eventIndex, const BYTE* data, INT size,
                        BYTE** repl, INT* replSize, BOOL* drop)
{
    *repl = NULL;
    *replSize = 0;
    *drop = FALSE;
    if (u == NULL || data == NULL || size <= 0) return FALSE;
    DispatchGuard dispatchGuard;

    Lock();
    g_pktActive = TRUE;
    g_pktFormId = u->formId;
    g_pktUnitId = u->unitId;
    g_pktData = data;
    g_pktSize = size;
    g_pktRepl = NULL;
    g_pktReplSize = 0;
    g_pktDrop = FALSE;
    Unlock();

    INT args[2];
    args[0] = 0;
    args[1] = size;
    FirePacketOnUi(u, eventIndex, 2, args, data, size);

    Lock();
    *repl = g_pktRepl;
    *replSize = g_pktReplSize;
    *drop = g_pktDrop;
    g_pktRepl = NULL;
    g_pktReplSize = 0;
    g_pktActive = FALSE;
    g_pktData = NULL;
    g_pktSize = 0;
    Unlock();
    return TRUE;
}

static BOOL MatchCurrent(PMDATA_INF a)
{
    if (a == NULL || !g_pktActive) return FALSE;
    return a[0].m_unit.m_dwFormID == g_pktFormId &&
           a[0].m_unit.m_dwUnitID == g_pktUnitId;
}

extern "C" void __cdecl Cmd_PacketRewrite(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_BOOL;
    pRet->m_bool = FALSE;
    if (n < 2 || a == NULL || a[1].m_pText == NULL) return;
    INT len = 0;
    BYTE* data = ParseHex(a[1].m_pText, &len);
    if (data == NULL) return;

    Lock();
    if (MatchCurrent(a))
    {
        free(g_pktRepl);
        g_pktRepl = data;
        g_pktReplSize = len;
        g_pktDrop = FALSE;
        pRet->m_bool = TRUE;
    }
    else
    {
        free(data);
    }
    Unlock();
}

extern "C" void __cdecl Cmd_PacketDrop(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    pRet->m_dtDataType = SDT_BOOL;
    pRet->m_bool = FALSE;
    Lock();
    if (MatchCurrent(a)) { g_pktDrop = TRUE; pRet->m_bool = TRUE; }
    Unlock();
}

extern "C" void __cdecl Cmd_PacketAllow(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    pRet->m_dtDataType = SDT_BOOL;
    pRet->m_bool = FALSE;
    Lock();
    if (MatchCurrent(a))
    {
        g_pktDrop = FALSE;
        free(g_pktRepl);
        g_pktRepl = NULL;
        g_pktReplSize = 0;
        pRet->m_bool = TRUE;
    }
    Unlock();
}

extern "C" void __cdecl Cmd_PacketGet(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    pRet->m_dtDataType = SDT_TEXT;
    pRet->m_pText = NULL;
    Lock();
    char* hex = (g_pktActive && MatchCurrent(a)) ? ToHex(g_pktData, g_pktSize) : NULL;
    Unlock();
    if (hex != NULL)
    {
        pRet->m_pText = CloneGbkText(hex);
        free(hex);
    }
}

static BYTE* MakePacketBin(const BYTE* data, INT size)
{
    if (size < 0) size = 0;
    BYTE* p = (BYTE*)SysAlloc(sizeof(INT) * 2 + (size_t)size);
    if (p == NULL) return NULL;
    *(INT*)p = 1;
    *(INT*)(p + sizeof(INT)) = size;
    if (size > 0 && data != NULL)
        memcpy(p + sizeof(INT) * 2, data, (size_t)size);
    return p;
}

extern "C" void __cdecl Cmd_PacketRewriteBytes(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_BOOL;
    pRet->m_bool = FALSE;
    if (n < 2 || a == NULL || a[1].m_pBin == NULL) return;
    const BYTE* hdr = a[1].m_pBin;
    INT size = *(const INT*)(hdr + sizeof(INT));
    if (size < 0) return;
    const BYTE* data = hdr + sizeof(INT) * 2;
    Lock();
    if (g_pktActive && MatchCurrent(a))
    {
        free(g_pktRepl);
        g_pktRepl = NULL;
        g_pktReplSize = 0;
        if (size == 0)
        {
            g_pktRepl = (BYTE*)malloc(1);
            if (g_pktRepl != NULL)
            {
                g_pktReplSize = 0;
                g_pktDrop = FALSE;
                pRet->m_bool = TRUE;
            }
        }
        else
        {
            g_pktRepl = (BYTE*)malloc((size_t)size);
            if (g_pktRepl != NULL)
            {
                memcpy(g_pktRepl, data, (size_t)size);
                g_pktReplSize = size;
                g_pktDrop = FALSE;
                pRet->m_bool = TRUE;
            }
        }
    }
    Unlock();
}

extern "C" void __cdecl Cmd_PacketGetBytes(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    pRet->m_dtDataType = SDT_BIN;
    pRet->m_pBin = NULL;
    Lock();
    if (g_pktActive && MatchCurrent(a) && g_pktData != NULL && g_pktSize > 0)
        pRet->m_pBin = MakePacketBin(g_pktData, g_pktSize);
    Unlock();
}
