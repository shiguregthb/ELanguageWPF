// ELanguageWPF 3 - CLR 宿主与异步托管桥
//
// 关键点：
//   * 只在运行期、第一次需要 WPF 时加载 CLR；设计期完全不碰 CLR。
//   * 原生 -> 托管：GlobalAlloc 一个 BridgeCommand，PostMessage 到 WPF 线程的
//     消息窗口；托管侧处理完负责 GlobalFree。UI 线程从不阻塞等待 WPF。
//   * 托管 -> 原生：托管调用启动时传入的函数指针，函数里只做 PostMessage。
//   * 不修改进程 DPI 感知级别，只把宿主线程的感知上下文交给 WPF 线程。
#include "elwp.h"

#include <mscoree.h>
#include <metahost.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#pragma comment(lib, "mscoree.lib")

static void __stdcall OnManagedEvent(INT bridgeId, INT eventId, INT arg, LPCSTR utf8Text);

static ICLRRuntimeHost* g_clr = NULL;
static BOOL             g_attempted = FALSE;
static BOOL             g_started = FALSE;
static HWND             g_msgWnd = NULL;
static WCHAR            g_asmPath[MAX_PATH] = { 0 };
static volatile LONG    g_nextBridge = 0;

// ---------------------------------------------------------------------------
// 日志

extern void CopyUtf8(char* dst, size_t cap, const char* src);

static void BLog(const char* fmt, ...)
{
    char buf[768];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
    va_end(ap);
    Trace("bridge: %s", buf);
}

// ---------------------------------------------------------------------------
// 路径与 CLR

static BOOL FileExistsW(const WCHAR* path)
{
    DWORD a = GetFileAttributesW(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static BOOL FindAssembly()
{
    if (g_asmPath[0] != 0)
        return TRUE;

    WCHAR dir[MAX_PATH] = { 0 };
    HMODULE self = SelfModule();
    if (self == NULL)
        self = GetModuleHandleW(NULL);
    GetModuleFileNameW(self, dir, MAX_PATH);
    WCHAR* slash = wcsrchr(dir, L'\\');
    if (slash)
        *slash = 0;

    const WCHAR* name = L"\\ELanguageWPF.Core.dll";
    WCHAR cand[MAX_PATH];

    lstrcpynW(cand, dir, MAX_PATH);
    lstrcatW(cand, name);
    if (FileExistsW(cand))
    {
        lstrcpynW(g_asmPath, cand, MAX_PATH);
        return TRUE;
    }

    WCHAR exe[MAX_PATH] = { 0 };
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    slash = wcsrchr(exe, L'\\');
    if (slash)
        *slash = 0;
    lstrcpynW(cand, exe, MAX_PATH);
    lstrcatW(cand, name);
    if (FileExistsW(cand))
    {
        lstrcpynW(g_asmPath, cand, MAX_PATH);
        return TRUE;
    }

    return FALSE;
}

static DWORD HostAwarenessContext()
{
    HMODULE user32 = GetModuleHandleA("user32.dll");
    if (user32)
    {
        typedef HANDLE (WINAPI *PFN_GET_CTX)();
        PFN_GET_CTX fn = (PFN_GET_CTX)GetProcAddress(user32, "GetThreadDpiAwarenessContext");
        if (fn)
        {
            HANDLE ctx = fn();
            return (DWORD)(DWORD_PTR)ctx;
        }
    }
    return 0;
}

BOOL BridgeStart()
{
    if (g_attempted)
        return g_started;
    g_attempted = TRUE;

    char off[8] = { 0 };
    if (GetEnvironmentVariableA("ELWP_NO_WPF", off, sizeof(off)) > 0 && off[0] == '1')
    {
        BLog("disabled by ELWP_NO_WPF");
        return FALSE;
    }

    if (!FindAssembly())
    {
        BLog("ELanguageWPF.Core.dll not found");
        return FALSE;
    }

    ICLRMetaHost* meta = NULL;
    ICLRRuntimeInfo* info = NULL;
    HRESULT hr = CLRCreateInstance(CLSID_CLRMetaHost, IID_ICLRMetaHost, (LPVOID*)&meta);
    if (FAILED(hr) || meta == NULL)
    {
        BLog("CLRCreateInstance 0x%08X", (unsigned)hr);
        return FALSE;
    }

    hr = meta->GetRuntime(L"v4.0.30319", IID_ICLRRuntimeInfo, (LPVOID*)&info);
    if (FAILED(hr) || info == NULL)
    {
        BLog("GetRuntime 0x%08X", (unsigned)hr);
        meta->Release();
        return FALSE;
    }

    hr = info->GetInterface(CLSID_CLRRuntimeHost, IID_ICLRRuntimeHost, (LPVOID*)&g_clr);
    info->Release();
    meta->Release();
    if (FAILED(hr) || g_clr == NULL)
    {
        BLog("GetInterface 0x%08X", (unsigned)hr);
        return FALSE;
    }

    hr = g_clr->Start();
    if (FAILED(hr))
    {
        BLog("CLR Start 0x%08X", (unsigned)hr);
        return FALSE;
    }

    WCHAR arg[128];
    wsprintfW(arg, L"%u|%u|%d",
              (unsigned)(UINT_PTR)&OnManagedEvent,
              (unsigned)HostAwarenessContext(),
              g_utf8Mode ? 1 : 0);

    DWORD ret = 0;
    hr = g_clr->ExecuteInDefaultAppDomain(g_asmPath, L"ELanguageWPF.Bridge", L"Start", arg, &ret);
    if (FAILED(hr) || ret == 0)
    {
        BLog("Bridge.Start hr=0x%08X ret=%lu", (unsigned)hr, ret);
        return FALSE;
    }

    g_msgWnd = (HWND)(UINT_PTR)ret;
    if (!IsWindow(g_msgWnd))
    {
        BLog("message window invalid %p", (void*)g_msgWnd);
        g_msgWnd = NULL;
        return FALSE;
    }

    g_started = TRUE;
    BLog("started asm=%ls msg=%p", g_asmPath, (void*)g_msgWnd);
    return TRUE;
}

// 占位：真正的回调在下面定义，这里用前置声明避免顺序问题。
static void __stdcall OnManagedEvent(INT bridgeId, INT eventId, INT arg, LPCSTR utf8Text);

// 占位：真正的回调在下面定义，这里用前置声明避免顺序问题。
static void __stdcall OnManagedEvent(INT bridgeId, INT eventId, INT arg, LPCSTR utf8Text);

BOOL BridgeActive()
{
    return g_started && g_msgWnd != NULL && IsWindow(g_msgWnd);
}

HWND BridgeMessageWindow()
{
    return BridgeActive() ? g_msgWnd : NULL;
}

// ---------------------------------------------------------------------------
// 原生 -> 托管命令

static BridgeCommand* NewCommand(UINT type, CUnit* u)
{
    BridgeCommand* c = (BridgeCommand*)GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(BridgeCommand));
    if (c == NULL)
        return NULL;
    c->size = sizeof(BridgeCommand);
    c->type = type;
    if (u)
    {
        c->bridgeId = u->bridgeId;
        c->kind = u->kind;
        c->hwnd = (INT_PTR)u->hwnd;
    }
    return c;
}

static BOOL PostCommand(BridgeCommand* c)
{
    if (c == NULL)
        return FALSE;
    if (!BridgeActive())
    {
        GlobalFree(c);
        return FALSE;
    }
    if (!PostMessageA(g_msgWnd, ELWP_MSG_COMMAND, 0, (LPARAM)c))
    {
        BLog("PostMessage command failed %lu", GetLastError());
        GlobalFree(c);
        return FALSE;
    }
    return TRUE;
}

void BridgeCreate(CUnit* u, INT ownerBridge)
{
    if (u == NULL || !BridgeActive())
        return;

    if (u->bridgeId == 0)
        u->bridgeId = (INT)InterlockedIncrement(&g_nextBridge);

    BridgeCommand* c = NewCommand(BC_CREATE, u);
    if (c == NULL)
        return;
    c->ownerBridge = ownerBridge;
    c->prop = u->prop;
    c->prop.magic = ELWP_MAGIC;
    c->prop.version = ELWP_BLOB_VERSION;
    c->prop.kind = u->kind;
    c->utf8Mode = g_utf8Mode ? 1 : 0;
    c->intValue = u->visible ? 1 : 0;
    GetWindowRect(u->hwnd, &c->rect);
    u->lastRect = c->rect;

    if (!PostCommand(c))
        u->bridgeId = 0;
    else
        BLog("create id=%d kind=%d owner=%d", u->bridgeId, u->kind, ownerBridge);
}

void BridgeAttach(CUnit* u, INT ownerBridge)
{
    if (u == NULL || u->bridgeId == 0 || ownerBridge == 0)
        return;
    BridgeCommand* c = NewCommand(BC_ATTACH, u);
    if (c == NULL)
        return;
    c->ownerBridge = ownerBridge;
    PostCommand(c);
}

static char* GbkToUtf8Dup(const char* gbk)
{
    if (gbk == NULL || gbk[0] == 0)
        return NULL;
    int wlen = MultiByteToWideChar(936, 0, gbk, -1, NULL, 0);
    if (wlen <= 0)
        return NULL;
    WCHAR* w = (WCHAR*)malloc(sizeof(WCHAR) * wlen);
    if (w == NULL)
        return NULL;
    MultiByteToWideChar(936, 0, gbk, -1, w, wlen);
    int ulen = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char* utf8 = NULL;
    if (ulen > 0)
    {
        utf8 = (char*)malloc(ulen);
        if (utf8)
            WideCharToMultiByte(CP_UTF8, 0, w, -1, utf8, ulen, NULL, NULL);
    }
    free(w);
    return utf8;
}

void BridgeSet(CUnit* u, INT propId, INT intValue, const char* gbkText)
{
    if (u == NULL || u->bridgeId == 0)
        return;
    BridgeCommand* c = NewCommand(BC_SET, u);
    if (c == NULL)
        return;
    c->propId = propId;
    c->intValue = intValue;
    c->utf8Mode = g_utf8Mode ? 1 : 0;
    if (gbkText)
    {
        if (g_utf8Mode)
            CopyUtf8(c->text, sizeof(c->text), gbkText);
        else
            CopyGbk(c->text, sizeof(c->text), gbkText);
    }
    PostCommand(c);
}

// 供“加入/置/取”成员命令使用：同步等待 WPF 处理，保证后续取RTF能看到刚加入的内容。
void BridgeSetDouble(CUnit* u, INT propId, DOUBLE value)
{
    if (u == NULL || u->bridgeId == 0)
        return;
    BridgeCommand* c = NewCommand(BC_SET, u);
    if (c == NULL)
        return;
    c->propId = propId;
    c->dblValue = value;
    c->utf8Mode = g_utf8Mode ? 1 : 0;
    PostCommand(c);
}

void BridgeSetSync(CUnit* u, INT propId, INT intValue, const char* gbkText)
{    if (u == NULL || u->bridgeId == 0 || !BridgeActive())
        return;
    BridgeCommand* c = NewCommand(BC_SET, u);
    if (c == NULL)
        return;
    c->propId = propId;
    c->intValue = intValue;
    c->utf8Mode = g_utf8Mode ? 1 : 0;
    if (gbkText)
    {
        if (g_utf8Mode)
            CopyUtf8(c->text, sizeof(c->text), gbkText);
        else
            CopyGbk(c->text, sizeof(c->text), gbkText);
    }
    SendMessageA(g_msgWnd, ELWP_MSG_COMMAND, 0, (LPARAM)c);
}

void BridgeGeometry(CUnit* u)
{
    if (u == NULL || u->bridgeId == 0)
        return;

    RECT rc;
    if (!GetWindowRect(u->hwnd, &rc))
        return;
    if (EqualRect(&rc, &u->lastRect))
        return;
    u->lastRect = rc;

    BridgeCommand* c = NewCommand(BC_GEOM, u);
    if (c == NULL)
        return;
    c->rect = rc;
    PostCommand(c);
}

void BridgeVisibility(CUnit* u, BOOL show)
{
    if (u == NULL || u->bridgeId == 0)
        return;
    BridgeCommand* c = NewCommand(BC_VIS, u);
    if (c == NULL)
        return;
    c->intValue = show ? 1 : 0;
    PostCommand(c);
}

void BridgeDestroy(CUnit* u)
{
    if (u == NULL || u->bridgeId == 0)
        return;
    BridgeCommand* c = NewCommand(BC_DESTROY, u);
    if (c)
        PostCommand(c);
    u->bridgeId = 0;
    u->bridgeReady = FALSE;
}

void BridgeActivate(CUnit* u)
{
    if (u == NULL || u->bridgeId == 0)
        return;
    PostCommand(NewCommand(BC_ACTIVATE, u));
}

// 同步对话框：WPF 线程弹窗，原生 UI 线程等待结果。
BOOL BridgeShowDialog(DialogRequest* req)
{
    if (req == NULL || !BridgeActive())
        return FALSE;
    req->size = sizeof(DialogRequest);
    return SendMessageW(g_msgWnd, ELWP_MSG_DIALOG, 0, (LPARAM)req) != 0;
}

// 同步工作（zlib/正则）：托管侧在后台线程处理，这里等它 SetEvent。
// 数据量大（10-20MB）时给 5 分钟超时；调用方（易语言）本来就是阻塞的。
BOOL BridgeWork(BinWorkRequest* req)
{
    if (req == NULL || !BridgeActive())
        return FALSE;

    req->size = sizeof(BinWorkRequest);
    HANDLE done = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (done == NULL)
        return FALSE;
    req->done = (UINT_PTR)done;

    Trace("bridge: work op=%d in=%d", req->op, req->inSize);
    SendMessageW(g_msgWnd, ELWP_MSG_WORK, 0, (LPARAM)req);
    DWORD waited = WaitForSingleObject(done, 300000);
    Trace("bridge: work done wait=%lu result=%d out=%d", (unsigned long)waited, req->result, req->outSize);
    CloseHandle(done);
    req->done = 0;
    return waited == WAIT_OBJECT_0;
}

// ---------------------------------------------------------------------------
// 托管 -> 原生回调

static char* Utf8ToGbk(const char* s)
{
    if (s == NULL || s[0] == 0)
        return NULL;

    int wlen = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (wlen <= 0)
        return NULL;
    WCHAR* w = (WCHAR*)malloc(sizeof(WCHAR) * wlen);
    if (w == NULL)
        return NULL;
    MultiByteToWideChar(CP_UTF8, 0, s, -1, w, wlen);

    int glen = WideCharToMultiByte(936, 0, w, -1, NULL, 0, NULL, NULL);
    char* g = NULL;
    if (glen > 0)
    {
        g = (char*)malloc(glen);
        if (g)
            WideCharToMultiByte(936, 0, w, -1, g, glen, NULL, NULL);
    }
    free(w);
    return g;
}

static void __stdcall OnManagedEvent(INT bridgeId, INT eventId, INT arg, LPCSTR utf8Text)
{
    HWND hwnd = HwndByBridge(bridgeId);
    if (hwnd == NULL)
        return;

    EventPacket* p = (EventPacket*)calloc(1, sizeof(EventPacket));
    if (p == NULL)
        return;
    p->eventId = eventId;
    p->arg = arg;
    if (utf8Text == NULL)
        p->text = NULL;
    else if (g_utf8Mode)
        p->text = _strdup(utf8Text);
    else
        p->text = Utf8ToGbk(utf8Text);

    if (!PostMessageA(hwnd, ELWP_MSG_EVENT, 0, (LPARAM)p))
    {
        if (p->text)
            free(p->text);
        free(p);
    }
}
