// ELanguageWPF - D06/D07/D08 对话框（全局命令）
//
// WPF 桥可用时，消息框/文件对话框在 WPF 线程上弹出，原生 UI 线程通过
// SendMessage 同步等待结果；没有 Core.dll 时退回 Win32 MessageBox /
// GetOpenFileName / GetSaveFileName / SHBrowseForFolder。
#include "elwp.h"
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#include <stdlib.h>
#include <string>
#include <vector>

static const char* DlgArg(INT n, PMDATA_INF a, INT i, const char* def)
{
    if (n > i && a != NULL && a[i].m_pText != NULL)
        return a[i].m_pText;
    return def;
}

static BOOL DialogTestMode()
{
    char v[8] = { 0 };
    return GetEnvironmentVariableA("ELWP_TEST_DIALOG", v, sizeof(v)) > 0 && v[0] == '1';
}

static std::wstring ToWide(const char* s)
{
    if (s == NULL || s[0] == 0)
        return std::wstring();
    int n = MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, s, -1, NULL, 0);
    if (n <= 0)
        return std::wstring();
    std::wstring w(n, 0);
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, s, -1, &w[0], n);
    if (!w.empty() && w[w.size() - 1] == 0)
        w.resize(w.size() - 1);
    return w;
}

static std::string ToApi(const WCHAR* w)
{
    if (w == NULL || w[0] == 0)
        return std::string();
    int n = WideCharToMultiByte(g_utf8Mode ? CP_UTF8 : 936, 0, w, -1, NULL, 0, NULL, NULL);
    if (n <= 0)
        return std::string();
    std::string s(n, 0);
    WideCharToMultiByte(g_utf8Mode ? CP_UTF8 : 936, 0, w, -1, &s[0], n, NULL, NULL);
    if (!s.empty() && s[s.size() - 1] == 0)
        s.resize(s.size() - 1);
    return s;
}

static std::string ToUtf8(const char* s)
{
    if (s == NULL || s[0] == 0)
        return std::string();
    if (g_utf8Mode)
        return std::string(s);
    int wlen = MultiByteToWideChar(936, 0, s, -1, NULL, 0);
    if (wlen <= 0)
        return std::string();
    std::wstring w(wlen, 0);
    MultiByteToWideChar(936, 0, s, -1, &w[0], wlen);
    if (!w.empty() && w[w.size() - 1] == 0)
        w.resize(w.size() - 1);
    int ulen = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, NULL, 0, NULL, NULL);
    if (ulen <= 0)
        return std::string();
    std::string out(ulen, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &out[0], ulen, NULL, NULL);
    if (!out.empty() && out[out.size() - 1] == 0)
        out.resize(out.size() - 1);
    return out;
}

static std::string FromUtf8(const char* s)
{
    if (s == NULL || s[0] == 0)
        return std::string();
    if (g_utf8Mode)
        return std::string(s);
    int wlen = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (wlen <= 0)
        return std::string();
    std::wstring w(wlen, 0);
    MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], wlen);
    if (!w.empty() && w[w.size() - 1] == 0)
        w.resize(w.size() - 1);
    int glen = WideCharToMultiByte(936, 0, w.c_str(), -1, NULL, 0, NULL, NULL);
    if (glen <= 0)
        return std::string();
    std::string out(glen, 0);
    WideCharToMultiByte(936, 0, w.c_str(), -1, &out[0], glen, NULL, NULL);
    if (!out.empty() && out[out.size() - 1] == 0)
        out.resize(out.size() - 1);
    return out;
}

static void PutUtf8(char* dst, size_t cap, const std::string& s)
{
    if (dst == NULL || cap == 0)
        return;
    size_t n = s.size();
    if (n >= cap)
        n = cap - 1;
    memcpy(dst, s.data(), n);
    dst[n] = 0;
}

typedef INT (WINAPI *PFN_MSGBOX_TIMEOUT)(HWND, LPCWSTR, LPCWSTR, UINT, WORD, DWORD);

static PFN_MSGBOX_TIMEOUT GetMessageBoxTimeout()
{
    static PFN_MSGBOX_TIMEOUT fn = NULL;
    static BOOL tried = FALSE;
    if (!tried)
    {
        tried = TRUE;
        HMODULE user32 = GetModuleHandleA("user32.dll");
        if (user32 != NULL)
            fn = (PFN_MSGBOX_TIMEOUT)GetProcAddress(user32, "MessageBoxTimeoutW");
    }
    return fn;
}

static INT RunMessage(INT type, INT buttons, INT timeout, INT n, PMDATA_INF a)
{
    if (timeout < 0)
        timeout = 0;
    if (DialogTestMode())
        return type == 3 ? 6 : 1;   // 询问框默认按“是”

    const char* defTitle = type == 1 ? "警告" : type == 2 ? "错误" : type == 3 ? "询问" : "提示";
    const char* text = DlgArg(n, a, 0, "");
    const char* title = DlgArg(n, a, 1, defTitle);

    DialogRequest req;
    ZeroMemory(&req, sizeof(req));
    req.type = type;
    req.buttons = buttons;
    req.timeout = timeout;
    PutUtf8(req.title, sizeof(req.title), ToUtf8(title));
    PutUtf8(req.text, sizeof(req.text), ToUtf8(text));
    if (BridgeShowDialog(&req))
        return req.result;

    UINT flags = MB_TOPMOST | MB_SETFOREGROUND;
    if (type == 1) flags |= MB_ICONWARNING;
    else if (type == 2) flags |= MB_ICONERROR;
    else if (type == 3) flags |= MB_ICONQUESTION;
    else flags |= MB_ICONINFORMATION;

    if (buttons == 1) flags |= MB_YESNO;
    else if (buttons == 2) flags |= MB_YESNOCANCEL;
    else flags |= MB_OK;

    // Win32 MessageBox 没有超时参数；用 user32 的 MessageBoxTimeoutW（存在则用）。
    if (timeout > 0)
    {
        PFN_MSGBOX_TIMEOUT fn = GetMessageBoxTimeout();
        if (fn != NULL)
        {
            DWORD start = GetTickCount();
            INT r = fn(NULL, ToWide(text).c_str(), ToWide(title).c_str(), flags, 0, (DWORD)timeout);
            DWORD elapsed = GetTickCount() - start;
            // MessageBoxTimeoutW 的超时返回值随版本不同（0 / 32000 / 默认按钮）；
            // 用实际耗时兜底：到达超时时间一律按“取消”返回。
            if (r == 0 || r == 32000 || elapsed >= (DWORD)timeout)
                return 2;
            return r;
        }
    }

    return (INT)MessageBoxW(NULL, ToWide(text).c_str(), ToWide(title).c_str(), flags);
}

static void MakeFilter(const char* filter, std::vector<WCHAR>& out)
{
    std::wstring w = ToWide(filter);
    if (w.empty())
        w = L"所有文件 (*.*)|*.*";
    if (w.find(L'|') == std::wstring::npos)
        w += L"|*.*";
    for (size_t i = 0; i < w.size(); i++)
        if (w[i] == L'|')
            w[i] = 0;
    out.assign(w.begin(), w.end());
    out.push_back(0);
    out.push_back(0);
}

static std::string RunFileDialog(INT type, INT n, PMDATA_INF a)
{
    if (DialogTestMode())
        return std::string();

    const char* title = DlgArg(n, a, 0, type == 4 ? "打开文件" : type == 5 ? "保存文件" : "选择文件夹");
    const char* filter = DlgArg(n, a, 1, "所有文件 (*.*)|*.*");
    const char* initial = DlgArg(n, a, 2, "");

    DialogRequest req;
    ZeroMemory(&req, sizeof(req));
    req.type = type;
    PutUtf8(req.title, sizeof(req.title), ToUtf8(title));
    PutUtf8(req.filter, sizeof(req.filter), ToUtf8(filter));
    PutUtf8(req.initial, sizeof(req.initial), ToUtf8(initial));
    if (BridgeShowDialog(&req))
        return FromUtf8(req.resultText);

    if (type == 6)
    {
        BROWSEINFOW bi;
        ZeroMemory(&bi, sizeof(bi));
        std::wstring wt = ToWide(title);
        bi.lpszTitle = wt.c_str();
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
        if (pidl == NULL)
            return std::string();
        WCHAR path[MAX_PATH] = { 0 };
        std::string result;
        if (SHGetPathFromIDListW(pidl, path))
            result = ToApi(path);
        CoTaskMemFree(pidl);
        return result;
    }

    std::vector<WCHAR> filterBuf;
    MakeFilter(filter, filterBuf);

    WCHAR file[MAX_PATH * 2] = { 0 };
    if (type == 5 && initial[0] != 0)
    {
        std::wstring w = ToWide(initial);
        lstrcpynW(file, w.c_str(), MAX_PATH * 2);
    }

    std::wstring wTitle = ToWide(title);
    std::wstring wInitial = ToWide(initial);
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFilter = filterBuf.data();
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.lpstrTitle = wTitle.c_str();
    ofn.lpstrInitialDir = wInitial.empty() ? NULL : wInitial.c_str();
    ofn.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR;

    BOOL ok = FALSE;
    if (type == 4)
    {
        ofn.Flags |= OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
        ok = GetOpenFileNameW(&ofn);
    }
    else
    {
        ofn.Flags |= OFN_OVERWRITEPROMPT;
        ok = GetSaveFileNameW(&ofn);
    }
    return ok ? ToApi(file) : std::string();
}

extern "C" void __cdecl Cmd_WpfInfo(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT timeout = (n > 2 && a != NULL) ? a[2].m_int : 0;
    pRet->m_int = RunMessage(0, 0, timeout, n, a);
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WpfWarning(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT timeout = (n > 2 && a != NULL) ? a[2].m_int : 0;
    pRet->m_int = RunMessage(1, 0, timeout, n, a);
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WpfError(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT timeout = (n > 2 && a != NULL) ? a[2].m_int : 0;
    pRet->m_int = RunMessage(2, 0, timeout, n, a);
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WpfQuestion(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT buttons = (n > 2 && a != NULL) ? a[2].m_int : 0;
    INT timeout = (n > 3 && a != NULL) ? a[3].m_int : 0;
    pRet->m_int = RunMessage(3, buttons, timeout, n, a);
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WpfOpenFile(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    std::string path = RunFileDialog(4, n, a);
    pRet->m_pText = CloneGbkText(path.c_str());
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_WpfSaveFile(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    std::string path = RunFileDialog(5, n, a);
    pRet->m_pText = CloneGbkText(path.c_str());
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_WpfSelectFolder(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    std::string path = RunFileDialog(6, n, a);
    pRet->m_pText = CloneGbkText(path.c_str());
    pRet->m_dtDataType = SDT_TEXT;
}
