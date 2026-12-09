// ELanguageWPF - D09 WPF托盘图标
//
// 使用 Shell_NotifyIcon 的原生托盘实现；菜单用 TrackPopupMenu。
// 与 WPF 无关，没有 Core.dll 也能工作。
#include "elwp.h"
#include <shellapi.h>
#include <stdio.h>
#include <string.h>

#define TRAY_CALLBACK_MSG (WM_APP + 20)

static CUnit* TrayUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_TRAY) ? u : NULL;
}

static void ToWide(const char* s, WCHAR* out, int cap)
{
    if (out == NULL || cap <= 0)
        return;
    out[0] = 0;
    if (s == NULL || s[0] == 0)
        return;
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, s, -1, out, cap);
}

static HICON LoadTrayIcon(const char* path)
{
    if (path == NULL || path[0] == 0)
        return NULL;
    WCHAR w[MAX_PATH] = { 0 };
    ToWide(path, w, MAX_PATH);
    HICON icon = (HICON)LoadImageW(NULL, w, IMAGE_ICON, 16, 16,
                                  LR_LOADFROMFILE | LR_DEFAULTSIZE);
    if (icon == NULL)
        icon = (HICON)LoadImageW(NULL, w, IMAGE_ICON, 32, 32,
                                 LR_LOADFROMFILE | LR_DEFAULTSIZE);
    return icon;
}

void TrayRemove(CUnit* u)
{
    if (u == NULL || u->kind != K_TRAY)
        return;
    if (u->hwnd != NULL)
    {
        NOTIFYICONDATAW nid;
        ZeroMemory(&nid, sizeof(nid));
        nid.cbSize = sizeof(nid);
        nid.hWnd = u->hwnd;
        nid.uID = 1;
        Shell_NotifyIconW(NIM_DELETE, &nid);
    }
    if (u->trayIcon != NULL)
    {
        DestroyIcon(u->trayIcon);
        u->trayIcon = NULL;
    }
    u->trayAdded = FALSE;
}

void TrayApply(CUnit* u)
{
    if (u == NULL || u->kind != K_TRAY || u->hwnd == NULL)
        return;

    HICON icon = LoadTrayIcon(u->prop.trayIcon);
    if (icon == NULL)
        icon = CopyIcon(LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION));

    if (u->trayIcon != NULL && u->trayIcon != icon)
    {
        DestroyIcon(u->trayIcon);
        u->trayIcon = NULL;
    }
    if (icon != NULL)
        u->trayIcon = icon;

    NOTIFYICONDATAW nid;
    ZeroMemory(&nid, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = u->hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = TRAY_CALLBACK_MSG;
    nid.hIcon = icon;
    ToWide(u->prop.trayTip[0] ? u->prop.trayTip : "ELanguageWPF",
           nid.szTip, (int)(sizeof(nid.szTip) / sizeof(WCHAR)));

    if (u->prop.trayVisible)
    {
        if (!u->trayAdded)
        {
            if (Shell_NotifyIconW(NIM_ADD, &nid))
                u->trayAdded = TRUE;
        }
        else
        {
            Shell_NotifyIconW(NIM_MODIFY, &nid);
        }
    }
    else if (u->trayAdded)
    {
        Shell_NotifyIconW(NIM_DELETE, &nid);
        u->trayAdded = FALSE;
    }
}

static void TrimTray(char* s)
{
    if (s == NULL)
        return;
    char* p = s;
    while (*p == ' ' || *p == '\t' || *p == '\r') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
        s[--n] = 0;
}

void TrayShowMenu(CUnit* u)
{
    if (u == NULL || u->kind != K_TRAY || u->hwnd == NULL)
        return;

    HMENU menu = CreatePopupMenu();
    if (menu == NULL)
        return;

    static char texts[32][128];
    int count = 0;
    int nextId = 1000;

    char copy[512] = { 0 };
    CopyApiText(copy, sizeof(copy), u->prop.trayMenu);
    char* line = copy;
    while (line != NULL && *line && count < 32)
    {
        char* next = strchr(line, '\n');
        if (next != NULL) *next = 0;
        TrimTray(line);

        if (line[0] == 0)
        {
            line = next ? next + 1 : NULL;
            continue;
        }
        if (strcmp(line, "-") == 0 || strcmp(line, "--") == 0)
        {
            AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
            line = next ? next + 1 : NULL;
            continue;
        }

        BOOL checked = FALSE;
        BOOL enabled = TRUE;
        char* item = line;
        while (*item == '*' || *item == '#')
        {
            if (*item == '*') checked = TRUE;
            if (*item == '#') enabled = FALSE;
            item++;
        }
        if (*item == '@')
        {
            char* bar = strchr(item, '|');
            if (bar != NULL && bar[1] != 0)
                item = bar + 1;
        }
        lstrcpynA(texts[count], item, 128);

        UINT flags = MF_STRING;
        if (checked) flags |= MF_CHECKED;
        if (!enabled) flags |= MF_GRAYED;
        WCHAR wide[128] = { 0 };
        ToWide(item, wide, 128);
        AppendMenuW(menu, flags, nextId + count, wide);
        count++;
        line = next ? next + 1 : NULL;
    }

    POINT pt;
    GetCursorPos(&pt);
    HWND root = GetAncestor(u->hwnd, GA_ROOT);
    SetForegroundWindow(root != NULL ? root : u->hwnd);
    int cmd = (int)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                  pt.x, pt.y, 0, u->hwnd, NULL);
    DestroyMenu(menu);
    PostMessageA(u->hwnd, WM_NULL, 0, 0);

    if (cmd >= 1000 && cmd - 1000 < count)
    {
        INT idx = cmd - 1000;
        FireEvent(u, 2, 1, &idx, texts[idx]);
    }
}

void TrayOnCallback(CUnit* u, LPARAM lParam)
{
    if (u == NULL || u->kind != K_TRAY)
        return;
    switch (LOWORD(lParam))
    {
    case WM_LBUTTONUP:
        FireEvent(u, 0, 0, NULL, NULL);
        break;
    case WM_LBUTTONDBLCLK:
        FireEvent(u, 1, 0, NULL, NULL);
        break;
    case WM_RBUTTONUP:
        TrayShowMenu(u);
        break;
    }
}

extern "C" void __cdecl Cmd_TrayHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = TrayUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_TrayShow(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = TrayUnit(a);
    if (u != NULL)
    {
        u->prop.trayVisible = 1;
        TrayApply(u);
    }
}

extern "C" void __cdecl Cmd_TrayHide(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = TrayUnit(a);
    if (u != NULL)
    {
        u->prop.trayVisible = 0;
        TrayApply(u);
    }
}

extern "C" void __cdecl Cmd_TraySetIcon(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = TrayUnit(a);
    if (u == NULL)
        return;
    CopyApiText(u->prop.trayIcon, sizeof(u->prop.trayIcon),
                (n > 1 && a[1].m_pText) ? a[1].m_pText : "");
    TrayApply(u);
}

extern "C" void __cdecl Cmd_TraySetTip(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = TrayUnit(a);
    if (u == NULL)
        return;
    CopyApiText(u->prop.trayTip, sizeof(u->prop.trayTip),
                (n > 1 && a[1].m_pText) ? a[1].m_pText : "");
    TrayApply(u);
}

extern "C" void __cdecl Cmd_TraySetMenu(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = TrayUnit(a);
    if (u == NULL)
        return;
    CopyApiText(u->prop.trayMenu, sizeof(u->prop.trayMenu),
                (n > 1 && a[1].m_pText) ? a[1].m_pText : "");
}

extern "C" void __cdecl Cmd_TrayPopup(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    TrayShowMenu(TrayUnit(a));
}
