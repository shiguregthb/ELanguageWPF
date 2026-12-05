// ELanguageWPF - CLR 宿主与托管桥
#include "fne.h"
#include <mscoree.h>
#include <metahost.h>
#include <string>
#include <stdarg.h>
#include <stdio.h>

#pragma comment(lib, "mscoree.lib")

static ICLRRuntimeHost* g_host = NULL;
static BOOL             g_ok = FALSE;
static WCHAR            g_asmPath[MAX_PATH] = { 0 };

// 诊断日志：%TEMP%\ELanguageWPF-native.log
static void NLog(const char* fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
    va_end(ap);

    char path[MAX_PATH];
    GetTempPathA(MAX_PATH, path);
    lstrcatA(path, "ELanguageWPF-native.log");

    HANDLE f = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE)
    {
        DWORD written = 0;
        SetFilePointer(f, 0, NULL, FILE_END);
        WriteFile(f, buf, (DWORD)strlen(buf), &written, NULL);
        CloseHandle(f);
    }
}

// ---------------------------------------------------------------------------
// 工具

static const char* kB64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static void Base64Encode(const char* data, int len, std::string& out)
{
    out.clear();
    if (data == NULL || len <= 0)
        return;
    for (int i = 0; i < len; i += 3)
    {
        unsigned char b0 = (unsigned char)data[i];
        unsigned char b1 = (i + 1 < len) ? (unsigned char)data[i + 1] : 0;
        unsigned char b2 = (i + 2 < len) ? (unsigned char)data[i + 2] : 0;

        out += kB64[b0 >> 2];
        out += kB64[((b0 & 0x03) << 4) | (b1 >> 4)];
        out += (i + 1 < len) ? kB64[((b1 & 0x0F) << 2) | (b2 >> 6)] : '=';
        out += (i + 2 < len) ? kB64[b2 & 0x3F] : '=';
    }
}

static void AppendInt(std::string& s, INT v)
{
    char buf[32];
    wsprintfA(buf, "%d", v);
    s += buf;
}

// 把 GBK 文本转 UTF-8 后再 base64
static void AppendText(std::string& s, const char* gbk)
{
    if (gbk == NULL || gbk[0] == '\0')
    {
        s += "-";
        return;
    }
    int wlen = MultiByteToWideChar(936, 0, gbk, -1, NULL, 0);
    if (wlen <= 0)
    {
        s += "-";
        return;
    }
    WCHAR* w = new WCHAR[wlen];
    MultiByteToWideChar(936, 0, gbk, -1, w, wlen);

    int ulen = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char* u = new char[ulen];
    WideCharToMultiByte(CP_UTF8, 0, w, -1, u, ulen, NULL, NULL);

    std::string b64;
    Base64Encode(u, ulen - 1, b64);
    s += b64;

    delete[] u;
    delete[] w;
}

static BOOL FindAssemblyPath()
{
    if (g_asmPath[0] != L'\0')
        return TRUE;

    WCHAR exeDir[MAX_PATH] = { 0 };
    GetModuleFileNameW(NULL, exeDir, MAX_PATH);
    WCHAR* slash = wcsrchr(exeDir, L'\\');
    if (slash)
        *slash = L'\0';

    // 1) 与 .fne 同目录  2) 与宿主 EXE 同目录
    WCHAR modPath[MAX_PATH] = { 0 };
    GetModuleFileNameW(g_hInst, modPath, MAX_PATH);

    const WCHAR* kName = L"\\ELanguageWPF.Core.dll";

    WCHAR cand[MAX_PATH];
    lstrcpynW(cand, modPath, MAX_PATH);
    WCHAR* s1 = wcsrchr(cand, L'\\');
    if (s1)
    {
        *s1 = L'\0';
        lstrcatW(cand, kName);
        if (GetFileAttributesW(cand) != INVALID_FILE_ATTRIBUTES)
        {
            lstrcpynW(g_asmPath, cand, MAX_PATH);
            return TRUE;
        }
    }

    lstrcpynW(cand, exeDir, MAX_PATH);
    lstrcatW(cand, kName);
    if (GetFileAttributesW(cand) != INVALID_FILE_ATTRIBUTES)
    {
        lstrcpynW(g_asmPath, cand, MAX_PATH);
        return TRUE;
    }

    return FALSE;
}

static BOOL Invoke(const std::string& cmd, DWORD* ret)
{
    if (g_host == NULL)
        return FALSE;

    int wlen = MultiByteToWideChar(CP_UTF8, 0, cmd.c_str(), -1, NULL, 0);
    if (wlen <= 0)
        return FALSE;
    WCHAR* w = new WCHAR[wlen];
    MultiByteToWideChar(CP_UTF8, 0, cmd.c_str(), -1, w, wlen);

    DWORD r = 0;
    HRESULT hr = g_host->ExecuteInDefaultAppDomain(g_asmPath, L"ELanguageWPF.Bridge",
                                                   L"Entry", w, &r);
    delete[] w;
    if (FAILED(hr))
    {
        NLog("invoke hr=0x%08X cmd=%.20s\n", (unsigned)hr, cmd.c_str());
        return FALSE;
    }
    if (ret)
        *ret = r;
    return TRUE;
}

// ---------------------------------------------------------------------------
// 托管 -> 原生 事件回调

static void __stdcall OnManagedEvent(INT kind, INT handle, INT eventId, INT arg, LPCSTR utf8Text)
{
    (void)kind; (void)utf8Text;
    HWND hWnd = FindHwndByBridge(handle);
    if (hWnd == NULL)
        return;
    PostMessageA(hWnd, WM_APP + 1, (WPARAM)eventId, (LPARAM)arg);
}

// ---------------------------------------------------------------------------
// 初始化

static int GetHostAwareness();

BOOL BridgeInit()
{
    if (g_ok)
        return TRUE;


    // 必须在 CLR/WPF 初始化之前把进程固定为非感知：WPF 初始化时会把进程改成 DPI 感知，
    // 与易语言的非感知父窗口不一致，SetParent 会失败，WPF 窗口就留在桌面左上角。
    {
        HMODULE u32 = GetModuleHandleA("user32.dll");
        if (u32)
        {
            typedef BOOL (WINAPI *PFN_SETPROC)(HANDLE);
            typedef HANDLE (WINAPI *PFN_SETTHREAD)(HANDLE);
            PFN_SETPROC sp = (PFN_SETPROC)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
            PFN_SETTHREAD st = (PFN_SETTHREAD)GetProcAddress(u32, "SetThreadDpiAwarenessContext");
            if (sp) sp((HANDLE)-1);
            if (st) st((HANDLE)-1);
        }
    }

    if (!FindAssemblyPath())
    {
        NLog("assembly not found\n");
        return FALSE;
    }
    NLog("asm=%ls\n", g_asmPath);

    ICLRMetaHost* meta = NULL;
    ICLRRuntimeInfo* info = NULL;

    HRESULT hr = CLRCreateInstance(CLSID_CLRMetaHost, IID_ICLRMetaHost, (LPVOID*)&meta);
    if (FAILED(hr) || meta == NULL)
    {
        NLog("CLRCreateInstance hr=0x%08X\n", (unsigned)hr);
        return FALSE;
    }

    hr = meta->GetRuntime(L"v4.0.30319", IID_ICLRRuntimeInfo, (LPVOID*)&info);
    if (FAILED(hr) || info == NULL)
    {
        NLog("GetRuntime hr=0x%08X\n", (unsigned)hr);
        meta->Release();
        return FALSE;
    }

    hr = info->GetInterface(CLSID_CLRRuntimeHost, IID_ICLRRuntimeHost, (LPVOID*)&g_host);
    info->Release();
    meta->Release();
    if (FAILED(hr) || g_host == NULL)
    {
        NLog("GetInterface hr=0x%08X\n", (unsigned)hr);
        return FALSE;
    }

    hr = g_host->Start();
    if (FAILED(hr))
    {
        NLog("Start hr=0x%08X\n", (unsigned)hr);
        return FALSE;
    }

    std::string init = "init|";
    AppendInt(init, (INT)(INT_PTR)&OnManagedEvent);
    init += "|";
    AppendInt(init, GetHostAwareness());
    Trace("dpi awareness=%d", GetHostAwareness());
    DWORD r = 0;
    if (!Invoke(init, &r) || r != 1)
    {
        NLog("init returned %lu\n", r);
        return FALSE;
    }

    g_ok = TRUE;
    Trace("bridge init ok asm=%ls", g_asmPath);
    return TRUE;
}

// ---------------------------------------------------------------------------
// 命令封装

// 系统缩放百分比：宿主进程 DPI 非感知时，EnumDisplaySettings 返回物理分辨率，
// GetSystemMetrics 返回虚拟分辨率，两者比值就是缩放比例（如 200%）。
static int GetHostAwareness()
{
    HMODULE u32 = GetModuleHandleA("user32.dll");
    if (u32)
    {
        typedef HANDLE (WINAPI *PFN_GETCTX)();
        typedef int (WINAPI *PFN_GETAW)(HANDLE);
        PFN_GETCTX gc = (PFN_GETCTX)GetProcAddress(u32, "GetThreadDpiAwarenessContext");
        PFN_GETAW ga = (PFN_GETAW)GetProcAddress(u32, "GetAwarenessFromDpiAwarenessContext");
        if (gc && ga) return ga(gc());
    }
    return 0;
}

static int GetSysScalePercent()
{
    DEVMODEA dm;
    ZeroMemory(&dm, sizeof(dm));
    dm.dmSize = sizeof(dm);
    int phys = 0;
    if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm))
        phys = (int)dm.dmPelsWidth;
    int virt = GetSystemMetrics(SM_CXSCREEN);
    if (virt > 0 && phys > 0 && phys != virt)
    {
        int p = phys * 100 / virt;
        if (p >= 100 && p <= 400)
            return p;
    }
    return 100;
}

INT BridgeCreate(CUnit* u)
{
    if (!g_ok || u == NULL)
        return 0;

    RECT rc;
    GetClientRect(u->hWnd, &rc);
    int cw = (int)(rc.right - rc.left);
    int ch = (int)(rc.bottom - rc.top);

    std::string cmd = "create|";
    AppendInt(cmd, u->kind); cmd += "|";
    AppendInt(cmd, (INT)(INT_PTR)u->hWnd); cmd += "|";
    AppendInt(cmd, 0); cmd += "|";
    AppendInt(cmd, 0); cmd += "|";
    AppendInt(cmd, cw); cmd += "|";
    AppendInt(cmd, ch); cmd += "|";
    AppendText(cmd, u->prop.title); cmd += "|";
    AppendText(cmd, u->prop.text); cmd += "|";
    AppendInt(cmd, (INT)u->prop.bg); cmd += "|";
    AppendInt(cmd, (INT)u->prop.fg); cmd += "|";
    AppendInt(cmd, (INT)u->prop.border); cmd += "|";
    AppendInt(cmd, u->prop.radius); cmd += "|";
    AppendInt(cmd, u->prop.enabled); cmd += "|";
    AppendInt(cmd, u->prop.borderless); cmd += "|";
    AppendInt(cmd, u->prop.padding); cmd += "|";
    AppendInt(cmd, u->prop.fontSize); cmd += "|";
    AppendInt(cmd, (INT)u->parentBg);

    DWORD r = 0;
    if (!Invoke(cmd, &r) || r == 0)
        return 0;

    HWND wpf = (HWND)(INT_PTR)r;

    // 组件是“顶层透明 WPF 窗口”，由易语言窗体拥有（owner），不是子窗口：
    // 这样 WPF 可以做逐像素透明，圆角外是真正的透明，且圆角由 WPF 抗锯齿绘制。
    HWND form = GetAncestor(u->hWnd, GA_ROOT);
    if (form == NULL) form = GetParent(u->hWnd);
    SetWindowLongPtrA(wpf, GWLP_HWNDPARENT, (LONG_PTR)form);
    LONG_PTR ex = GetWindowLongPtrA(wpf, GWL_EXSTYLE);
    ex |= WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW;
    SetWindowLongPtrA(wpf, GWL_EXSTYLE, ex);
    RECT wr;
    GetWindowRect(u->hWnd, &wr);
    SetWindowPos(wpf, HWND_TOP, wr.left, wr.top, wr.right - wr.left, wr.bottom - wr.top,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
    u->suppressShow = TRUE;
    ShowWindow(u->hWnd, SW_HIDE);
    u->suppressShow = FALSE;

    Trace("bridge create unit=%p handle=%d", (void*)u, (int)r);
    return (INT)r;
}

void BridgeSet(CUnit* u, INT propId, INT intValue, const char* gbkText)
{
    if (!g_ok || u == NULL || u->bridge == 0)
        return;

    std::string cmd = "set|";
    AppendInt(cmd, u->bridge); cmd += "|";
    AppendInt(cmd, propId); cmd += "|";
    AppendInt(cmd, intValue); cmd += "|";
    AppendText(cmd, gbkText);

    DWORD r = 0;
    Invoke(cmd, &r);

}

void BridgeResize(CUnit* u)
{
    if (!g_ok || u == NULL || u->bridge == 0)
        return;

    RECT rc;
    GetClientRect(u->hWnd, &rc);
    int cw = (int)(rc.right - rc.left);
    int ch = (int)(rc.bottom - rc.top);

    std::string cmd = "resize|";
    AppendInt(cmd, u->bridge); cmd += "|";
    AppendInt(cmd, cw); cmd += "|";
    AppendInt(cmd, ch);

    DWORD r = 0;
    Invoke(cmd, &r);
}

void BridgeSetParentBg(CUnit* u, COLORREF color)
{
    if (!g_ok || u == NULL || u->bridge == 0)
        return;
    std::string cmd = "bgp|";
    AppendInt(cmd, u->bridge); cmd += "|";
    AppendInt(cmd, (INT)color);
    DWORD r = 0;
    Invoke(cmd, &r);
}

void BridgeSyncGeometry(CUnit* u)
{
    if (!g_ok || u == NULL || u->bridge == 0) return;
    RECT wr;
    GetWindowRect(u->hWnd, &wr);
    SetWindowPos((HWND)(INT_PTR)u->bridge, HWND_TOP, wr.left, wr.top,
                 wr.right - wr.left, wr.bottom - wr.top, SWP_NOACTIVATE);
}

void BridgeDestroy(CUnit* u)
{
    if (!g_ok || u == NULL || u->bridge == 0)
        return;

    std::string cmd = "destroy|";
    AppendInt(cmd, u->bridge);

    DWORD r = 0;
    Invoke(cmd, &r);
    u->bridge = 0;
}
