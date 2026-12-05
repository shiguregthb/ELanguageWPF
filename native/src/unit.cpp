// ELanguageWPF - 组件窗口、属性与事件
#include "fne.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

HINSTANCE      g_hInst = NULL;
PFN_NOTIFY_SYS g_notifySys = NULL;

static const char* kUnitClass = "ELanguageWPF.UnitWnd";
static BOOL        s_classReady = FALSE;
static int         s_trace = -1;

// 诊断跟踪：设置环境变量 ELWP_TRACE=1 后写入 %TEMP%\ELanguageWPF-trace.log
void Trace(const char* fmt, ...)
{
    if (s_trace < 0)
    {
        const char* v = getenv("ELWP_TRACE");
        s_trace = (v && v[0] == '0') ? 0 : 1;   // 默认开启，便于定位设计期问题
    }
    if (!s_trace)
        return;

    char buf[768];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
    va_end(ap);

    char path[MAX_PATH];
    GetModuleFileNameA(g_hInst, path, MAX_PATH);
    char* slash = strrchr(path, '\\');
    if (slash) slash[1] = 0;
    lstrcatA(path, "ELanguageWPF-trace.log");

    HANDLE f = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE)
    {
        char line[896];
        wsprintfA(line, "[%lu] %s\r\n", GetTickCount(), buf);
        DWORD written = 0;
        SetFilePointer(f, 0, NULL, FILE_END);
        WriteFile(f, line, (DWORD)strlen(line), &written, NULL);
        CloseHandle(f);
    }
}

// ---------------------------------------------------------------------------
// 基础工具

INT WINAPI NotifySys(INT nMsg, DWORD dwParam1, DWORD dwParam2)
{
    if (g_notifySys == NULL)
        return 0;
    return g_notifySys(nMsg, dwParam1, dwParam2);
}

void* MAlloc(size_t n)
{
    return (void*)NotifySys(NRS_MALLOC, (DWORD)n, 0);
}

void MFree(void* p)
{
    if (p)
        NotifySys(NRS_MFREE, (DWORD)p, 0);
}

void CopyText(char* dst, size_t cap, const char* src)
{
    if (dst == NULL || cap == 0)
        return;
    dst[0] = '\0';
    if (src == NULL)
        return;
    lstrcpynA(dst, src, (int)cap);
    dst[cap - 1] = '\0';
}

static CUnit* FindUnitByIDs(DWORD formId, DWORD unitId);

CUnit* UnitFromArg(PMDATA_INF pArgInf)
{
    if (pArgInf == NULL)
        return NULL;
    return FindUnitByIDs(pArgInf[0].m_unit.m_dwFormID,
                         pArgInf[0].m_unit.m_dwUnitID);
}

// ---------------------------------------------------------------------------
// 组件注册表

#define ELWP_MAX_UNITS 512
static CUnit*           s_units[ELWP_MAX_UNITS];
static INT              s_unitCount = 0;
static CRITICAL_SECTION s_lock;
static BOOL             s_lockReady = FALSE;

static void EnsureLock()
{
    if (!s_lockReady)
    {
        InitializeCriticalSection(&s_lock);
        s_lockReady = TRUE;
    }
}

void RegisterUnit(CUnit* u)
{
    EnsureLock();
    EnterCriticalSection(&s_lock);
    if (s_unitCount < ELWP_MAX_UNITS)
        s_units[s_unitCount++] = u;
    LeaveCriticalSection(&s_lock);
}

void UnregisterUnit(CUnit* u)
{
    if (!s_lockReady)
        return;
    EnterCriticalSection(&s_lock);
    for (INT i = 0; i < s_unitCount; i++)
    {
        if (s_units[i] == u)
        {
            s_units[i] = s_units[--s_unitCount];
            break;
        }
    }
    LeaveCriticalSection(&s_lock);
}

CUnit* FindUnitByBridge(INT bridgeHandle)
{
    if (bridgeHandle == 0 || !s_lockReady)
        return NULL;
    CUnit* found = NULL;
    EnterCriticalSection(&s_lock);
    for (INT i = 0; i < s_unitCount; i++)
    {
        if (s_units[i]->bridge == bridgeHandle)
        {
            found = s_units[i];
            break;
        }
    }
    LeaveCriticalSection(&s_lock);
    return found;
}

// 回调线程使用：只取窗口句柄，避免持锁后再解引用
HWND FindHwndByBridge(INT bridgeHandle)
{
    if (bridgeHandle == 0 || !s_lockReady)
        return NULL;
    HWND hWnd = NULL;
    EnterCriticalSection(&s_lock);
    for (INT i = 0; i < s_unitCount; i++)
    {
        if (s_units[i]->bridge == bridgeHandle)
        {
            hWnd = s_units[i]->hWnd;
            break;
        }
    }
    LeaveCriticalSection(&s_lock);
    return hWnd;
}

// 按 HUNIT（易系统 CWnd*）反查组件：所有接口回调收到的是这个句柄，不是 CUnit*
CUnit* FindUnitByHUnit(HUNIT hUnit)
{
    if (hUnit == 0 || !s_lockReady)
        return NULL;
    CUnit* found = NULL;
    EnterCriticalSection(&s_lock);
    for (INT i = 0; i < s_unitCount; i++)
    {
        if (s_units[i]->eUnit == hUnit)
        {
            found = s_units[i];
            break;
        }
    }
    LeaveCriticalSection(&s_lock);
    return found;
}

// 按 formID/unitID 查（成员命令、事件都用它）
// 给窗口设置圆角区域：子窗口没有逐像素透明，只能靠窗口区域把四角挖掉
void ApplyWindowRegion(HWND h, int w, int hgt, int radius)
{
    if (h == NULL) return;
    if (radius <= 0 || w <= 0 || hgt <= 0)
    {
        SetWindowRgn(h, NULL, TRUE);
        return;
    }
    HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, hgt + 1, radius * 2, radius * 2);
    if (rgn == NULL) return;
    if (!SetWindowRgn(h, rgn, TRUE))
        DeleteObject(rgn);
}

// 采样组件四周的屏幕颜色：按钮叠在容器上时也能取到容器底色，而不是父窗体底色
static COLORREF SampleSurroundColor(HWND hWnd)
{
    RECT wr;
    GetWindowRect(hWnd, &wr);
    HDC sdc = GetDC(NULL);
    if (sdc == NULL) return RGB(240, 240, 240);
    POINT pts[8] =
    {
        { wr.left - 3, wr.top + 3 }, { wr.right + 3, wr.top + 3 },
        { wr.left - 3, wr.bottom - 3 }, { wr.right + 3, wr.bottom - 3 },
        { wr.left + 3, wr.top - 3 }, { wr.right - 3, wr.top - 3 },
        { wr.left + 3, wr.bottom + 3 }, { wr.right - 3, wr.bottom + 3 }
    };
    COLORREF vals[8];
    int n = 0;
    for (int i = 0; i < 8; i++)
    {
        COLORREF c = GetPixel(sdc, pts[i].x, pts[i].y);
        if (c != CLR_INVALID)
            vals[n++] = c;
    }
    ReleaseDC(NULL, sdc);
    if (n == 0) return RGB(240, 240, 240);
    int best = 0, bestCount = 0;
    for (int i = 0; i < n; i++)
    {
        int cnt = 0;
        for (int j = 0; j < n; j++)
            if (vals[j] == vals[i]) cnt++;
        if (cnt > bestCount) { bestCount = cnt; best = i; }
    }
    return vals[best];
}

CUnit* FindUnitByIDs(DWORD formId, DWORD unitId)
{
    if (!s_lockReady)
        return NULL;
    CUnit* found = NULL;
    EnterCriticalSection(&s_lock);
    for (INT i = 0; i < s_unitCount; i++)
    {
        if (s_units[i]->formId == formId && s_units[i]->unitId == unitId)
        {
            found = s_units[i];
            break;
        }
    }
    LeaveCriticalSection(&s_lock);
    return found;
}

// 窗口过程里由 HWND 反查组件指针。
// 注意：不能用 GWLP_USERDATA 存放，易语言的设计器/运行时会占用该槽位。
CUnit* FindUnitByHwnd(HWND hWnd)
{
    if (hWnd == NULL || !s_lockReady)
        return NULL;
    CUnit* found = NULL;
    EnterCriticalSection(&s_lock);
    for (INT i = 0; i < s_unitCount; i++)
    {
        if (s_units[i]->hWnd == hWnd)
        {
            found = s_units[i];
            break;
        }
    }
    LeaveCriticalSection(&s_lock);
    return found;
}

// ---------------------------------------------------------------------------
// 默认值与属性映射

static void SetDefaults(CUnit* u, INT kind)
{
    ZeroMemory(&u->prop, sizeof(u->prop));
    u->prop.magic    = ELWP_MAGIC;
    u->prop.version  = ELWP_VERSION;
    u->prop.kind     = kind;
    u->prop.enabled  = 1;
    u->prop.fontSize = 14;

    switch (kind)
    {
    case K_WINDOW:
        u->prop.bg     = RGB(255, 255, 255);
        u->prop.fg     = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        CopyText(u->prop.title, sizeof(u->prop.title), "WPF 窗口");
        break;
    case K_PANEL:
        u->prop.bg      = RGB(247, 247, 247);
        u->prop.fg      = RGB(31, 31, 31);
        u->prop.border  = RGB(224, 224, 224);
        u->prop.radius  = 8;
        u->prop.padding = 12;
        break;
    case K_BUTTON:
        u->prop.bg       = RGB(15, 108, 189);
        u->prop.fg       = RGB(255, 255, 255);
        u->prop.border   = RGB(15, 108, 189);
        u->prop.radius   = 6;
        u->prop.fontSize = 14;
        CopyText(u->prop.text, sizeof(u->prop.text), "按钮");
        break;
    }
}

static INT PropIdForIndex(INT kind, INT idx)
{
    // 注意：idx 是“自定义属性”的 0 基索引。固定属性（左边/顶边/宽度/高度/标记/可视/
    // 禁止/鼠标指针）由易语言系统自己处理，不会传给支持库的回调。
    // 与 SDK 的 HtmlView 示例一致：属性表里固定 8 项 + 自定义项，回调收到的 idx 从 0 开始。
    switch (kind)
    {
    case K_WINDOW:
        switch (idx)
        {
        case 0: return P_TITLE;
        case 1: return P_BG;
        case 2: return P_FG;
        case 3: return P_RADIUS;
        case 4: return P_BORDERLESS;
        case 5: return P_BORDER;
        }
        break;
    case K_PANEL:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        }
        break;
    case K_BUTTON:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_BG;
        case 2: return P_FG;
        case 3: return P_RADIUS;
        case 4: return P_ENABLED;
        case 5: return P_FONTSIZE;
        }
        break;
    }
    return 0;
}

static void ApplyToHost(CUnit* u, INT propId, INT intValue, const char* gbkText)
{
    if (u->design || u->bridge == 0)
    {
        InvalidateRect(u->hWnd, NULL, TRUE);
        return;
    }
    BridgeSet(u, propId, intValue, gbkText);
}

// ---------------------------------------------------------------------------
// 属性读写

static BOOL GetPropertyValue(CUnit* u, INT idx, PUNIT_PROPERTY_VALUE v)
{
    if (u == NULL || v == NULL)
        return FALSE;

    INT pid = PropIdForIndex(u->kind, idx);
    switch (pid)
    {
    case P_TITLE:      v->m_szText = u->prop.title; return TRUE;
    case P_TEXT:       v->m_szText = u->prop.text;  return TRUE;
    case P_BG:         v->m_clr = u->prop.bg; return TRUE;
    case P_FG:         v->m_clr = u->prop.fg; return TRUE;
    case P_BORDER:     v->m_clr = u->prop.border; return TRUE;
    case P_RADIUS:     v->m_int = u->prop.radius; return TRUE;
    case P_PADDING:    v->m_int = u->prop.padding; return TRUE;
    case P_FONTSIZE:   v->m_int = u->prop.fontSize; return TRUE;
    case P_ENABLED:    v->m_bool = u->prop.enabled ? TRUE : FALSE; return TRUE;
    case P_BORDERLESS: v->m_bool = u->prop.borderless ? TRUE : FALSE; return TRUE;
    }
    return FALSE;
}

static BOOL SetPropertyValue(CUnit* u, INT idx, PUNIT_PROPERTY_VALUE v)
{
    if (u == NULL || v == NULL)
        return FALSE;

    INT pid = PropIdForIndex(u->kind, idx);
    INT ival = 0;
    const char* text = NULL;

    switch (pid)
    {
    case P_TITLE:
        text = v->m_szText;
        CopyText(u->prop.title, sizeof(u->prop.title), text);
        SetWindowTextA(u->hWnd, u->prop.title);
        break;
    case P_TEXT:
        text = v->m_szText;
        CopyText(u->prop.text, sizeof(u->prop.text), text);
        SetWindowTextA(u->hWnd, u->prop.text);
        break;
    case P_BG:         u->prop.bg = v->m_clr;      ival = (INT)v->m_clr; break;
    case P_FG:         u->prop.fg = v->m_clr;      ival = (INT)v->m_clr; break;
    case P_BORDER:     u->prop.border = v->m_clr;  ival = (INT)v->m_clr; break;
    case P_RADIUS:     u->prop.radius = v->m_int;  ival = v->m_int; break;
    case P_PADDING:    u->prop.padding = v->m_int; ival = v->m_int; break;
    case P_FONTSIZE:   u->prop.fontSize = v->m_int; ival = v->m_int; break;
    case P_ENABLED:    u->prop.enabled = v->m_bool ? 1 : 0; ival = u->prop.enabled; break;
    case P_BORDERLESS: u->prop.borderless = v->m_bool ? 1 : 0; ival = u->prop.borderless; break;
    default:
        return FALSE;
    }

    ApplyToHost(u, pid, ival, text);
    return TRUE;
}

// ---------------------------------------------------------------------------
// 事件

void FireEvent(CUnit* u, INT eventIndex, INT argCount, const INT* args)
{
    if (u == NULL || g_notifySys == NULL)
        return;

    Trace("event unit=%p idx=%d args=%d", (void*)u, eventIndex, argCount);

    EVENT_NOTIFY2 ev(u->formId, u->unitId, eventIndex);
    ev.m_nArgCount = argCount;
    for (INT i = 0; i < argCount && i < MAX_EVENT2_ARG_COUNT; i++)
    {
        ev.m_arg[i].m_inf.m_int = args[i];
        ev.m_arg[i].m_inf.m_dtDataType = SDT_INT;
        ev.m_arg[i].m_dwState = 0;
    }
    ev.m_blHasRetVal = FALSE;
    ev.m_infRetData.m_dtDataType = _SDT_NULL;
    NotifySys(NRS_EVENT_NOTIFY2, (DWORD)&ev, 0);
}

// ---------------------------------------------------------------------------
// 窗口过程

static LRESULT CALLBACK UnitProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    CUnit* u = FindUnitByHwnd(hWnd);

    switch (msg)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hWnd, &ps);
        RECT rc;
        GetClientRect(hWnd, &rc);

        if (u)
        {
            // 先铺父窗口底色，再画圆角矩形（子窗口没有逐像素透明，只能这样模拟）
            HBRUSH corner = CreateSolidBrush(u->parentBg);
            FillRect(dc, &rc, corner);
            DeleteObject(corner);

            INT radius = u->prop.radius > 0 ? u->prop.radius : 0;
            HPEN pen = CreatePen(PS_SOLID, 1, u->prop.border);
            HGDIOBJ oldPen = SelectObject(dc, pen);
            HBRUSH back = CreateSolidBrush(u->prop.bg);
            HGDIOBJ oldBrush = SelectObject(dc, back);
            RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
            SelectObject(dc, oldBrush);
            SelectObject(dc, oldPen);
            DeleteObject(back);
            DeleteObject(pen);

            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, u->prop.fg);

            const char* label = "";
            if (u->kind == K_BUTTON)      label = u->prop.text;
            else if (u->kind == K_WINDOW) label = u->prop.title;

            if (!u->design && u->bridge == 0)
            {
                label = "WPF 初始化失败";
                SetTextColor(dc, RGB(192, 0, 0));
            }

            DrawTextA(dc, label, -1, &rc,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            if (!u->bgSampled)
            {
                COLORREF c = SampleSurroundColor(hWnd);
                u->parentBg = c;
                if (u->bridge)
                    BridgeSetParentBg(u, c);
                if (u->design)
                    InvalidateRect(hWnd, NULL, TRUE);
                u->bgSampled = TRUE;
            }
        }
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_WINDOWPOSCHANGED:
        if (u && u->bridge)
            BridgeSyncGeometry(u);
        break;
    case WM_SHOWWINDOW:
        if (u && u->bridge)
        {
            if (u->suppressShow) break;
            ShowWindow((HWND)(INT_PTR)u->bridge, wParam ? SW_SHOWNOACTIVATE : SW_HIDE);
        }
        break;
    case WM_SIZE:
        if (u)
        {
            if (u->bridge)
                BridgeResize(u);
            if (u->kind == K_WINDOW && !u->design && LOWORD(lParam) > 0)
            {
                INT args[2] = { (INT)LOWORD(lParam), (INT)HIWORD(lParam) };
                FireEvent(u, E_SIZE, 2, args);
            }
        }
        return 0;
    case WU_GET_WND_PTR:
        // 运行时/IDE 通过该消息由 HWND 反查“组件对象”，必须返回易系统创建的 CWnd*（即 HUNIT）
        Trace("wndptr hwnd=%p unit=%p eunit=%p", (void*)hWnd, (void*)u,
              u ? (void*)(UINT_PTR)u->eUnit : NULL);
        return u ? (LRESULT)u->eUnit : 0;
    case WM_APP + 1:
        if (u)
        {
            INT args[1] = { (INT)lParam };
            FireEvent(u, (INT)wParam, 0, args);
        }
        return 0;
    case WM_NCDESTROY:
        if (u)
        {
            UnregisterUnit(u);
            if (u->bridge)
                BridgeDestroy(u);
            if (u->eUnit)
                NotifySys(NAS_DELETE_CWND_OBJECT, (DWORD)u->eUnit, 0);
            delete u;
        }
        break;
    }
    switch (msg)
    {
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN: case WM_RBUTTONUP:
    case WM_NCHITTEST: case WM_MOUSEACTIVATE: case WM_GETDLGCODE:
    case WM_SETFOCUS: case WM_KILLFOCUS: case WM_CREATE: case WM_DESTROY:
    case WM_SETTEXT: case WM_GETTEXT:
        Trace("msg 0x%04X hwnd=%p", msg, (void*)hWnd);
        break;
    default:
        if (msg >= WM_APP && msg <= WM_APP + 200)
            Trace("appmsg 0x%04X hwnd=%p", msg, (void*)hWnd);
        break;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

static BOOL EnsureClass()
{
    if (s_classReady)
        return TRUE;
    WNDCLASSEXA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = UnitProc;
    wc.hInstance     = g_hInst;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = kUnitClass;
    if (RegisterClassExA(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return FALSE;
    s_classReady = TRUE;
    return TRUE;
}

// ---------------------------------------------------------------------------
// 创建（ITF_CREATE_UNIT 的三种实现）

static HUNIT CreateUnitCommon(INT kind, LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                              HWND hParentWnd, UINT uID,
                              INT x, INT y, INT cx, INT cy,
                              DWORD dwWinFormID, DWORD dwUnitID, BOOL blInDesignMode)
{
    if (!EnsureClass())
        return NULL;
    if (hParentWnd == NULL)
    {
        Trace("create: null parent, abort");
        return NULL;
    }
    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;

    Trace("create kind=%d design=%d style=0x%08X parent=%p rect=%d,%d,%d,%d blob=%d",
          kind, blInDesignMode, dwStyle, (void*)hParentWnd, x, y, cx, cy, nAllDataSize);

    CUnit* u = new CUnit;
    if (u == NULL)
        return NULL;
    ZeroMemory(u, sizeof(CUnit));

    SetDefaults(u, kind);
    if (pAllData && nAllDataSize == (INT)sizeof(UnitBlob))
    {
        UnitBlob* b = (UnitBlob*)pAllData;
        if (b->magic == ELWP_MAGIC && b->version == ELWP_VERSION && b->kind == kind)
            memcpy(&u->prop, b, sizeof(UnitBlob));
        else
            Trace("create: blob magic/kind mismatch magic=0x%08X kind=%d", b->magic, b->kind);
    }
    else if (pAllData)
    {
        Trace("create: blob ignored size=%d expect=%d", nAllDataSize, (int)sizeof(UnitBlob));
    }

    u->kind   = kind;
    u->design = blInDesignMode;
    u->formId = dwWinFormID;
    u->unitId = dwUnitID;

    u->hWnd = CreateWindowExA(0, kUnitClass, "",
                              dwStyle | WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                              x, y, cx, cy, hParentWnd,
                              (HMENU)(UINT_PTR)uID, g_hInst, NULL);
    if (u->hWnd == NULL)
    {
        delete u;
        return NULL;
    }

    // 取父窗口底色，用于圆角填角
    u->parentBg = RGB(240, 240, 240);
    {
        HWND parent = GetParent(u->hWnd);
        if (parent)
        {
            HDC pdc = GetDC(parent);
            if (pdc)
            {
                POINT pt = { 0, 0 };
                ClientToScreen(u->hWnd, &pt);
                ScreenToClient(parent, &pt);
                COLORREF c = GetPixel(pdc, pt.x + 2, pt.y + 2);
                if (c != CLR_INVALID)
                    u->parentBg = c;
                ReleaseDC(parent, pdc);
            }
        }
    }

    Trace("create: hwnd=%p", (void*)u->hWnd);

    // 让易系统为这个 HWND 创建一个 CWnd 对象，作为返回给 IDE 的 HUNIT。
    // 直接返回自己的指针会让 IDE 把它当 CWnd* 用，导致选中/属性操作崩溃。
    u->eUnit = (HUNIT)NotifySys(NAS_CREATE_CWND_OBJECT_FROM_HWND,
                                (DWORD)(UINT_PTR)u->hWnd, 0);
    if (u->eUnit == 0)
    {
        if (g_notifySys == NULL)
        {
            // 独立测试环境（没有易运行时）用 HWND 顶替
            u->eUnit = (HUNIT)(UINT_PTR)u->hWnd;
        }
        else
        {
            Trace("create: NAS_CREATE_CWND_OBJECT_FROM_HWND failed");
            DestroyWindow(u->hWnd);
            delete u;
            return NULL;
        }
    }

    RegisterUnit(u);

    if (!blInDesignMode)
    {
        if (BridgeInit())
            u->bridge = BridgeCreate(u);
    }
    InvalidateRect(u->hWnd, NULL, TRUE);

    Trace("create ok hwnd=%p unit=%p eunit=%p bridge=%d",
          (void*)u->hWnd, (void*)u, (void*)(UINT_PTR)u->eUnit, u->bridge);
    return (HUNIT)u->eUnit;
}

static HUNIT WINAPI Create_Window(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                  HWND hParentWnd, UINT uID, HMENU hMenu,
                                  INT x, INT y, INT cx, INT cy,
                                  DWORD dwWinFormID, DWORD dwUnitID,
                                  HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)dwStyle; (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_WINDOW, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Panel(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                 HWND hParentWnd, UINT uID, HMENU hMenu,
                                 INT x, INT y, INT cx, INT cy,
                                 DWORD dwWinFormID, DWORD dwUnitID,
                                 HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)dwStyle; (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_PANEL, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Button(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                  HWND hParentWnd, UINT uID, HMENU hMenu,
                                  INT x, INT y, INT cx, INT cy,
                                  DWORD dwWinFormID, DWORD dwUnitID,
                                  HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)dwStyle; (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_BUTTON, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

// ---------------------------------------------------------------------------
// 其余接口

static BOOL WINAPI NotifyPropertyChanged(HUNIT hUnit, INT nIndex,
                                         PUNIT_PROPERTY_VALUE pValue, LPTSTR* ppszTip)
{
    __try
    {
        if (ppszTip)
            *ppszTip = NULL;
        CUnit* u = FindUnitByHUnit(hUnit);
        Trace("setprop unit=%p idx=%d int=%d ptr=%p", (void*)u, nIndex,
              pValue ? pValue->m_int : 0, pValue ? (void*)pValue->m_szText : NULL);
        if (u == NULL)
        {
            Trace("setprop: unit not found hUnit=%p", (void*)hUnit);
            return FALSE;
        }
        Trace("setprop enter idx=%d kind=%d", nIndex, u->kind);
        SetPropertyValue(u, nIndex, pValue);
        Trace("setprop applied idx=%d", nIndex);
        InvalidateRect(u->hWnd, NULL, TRUE);
        Trace("setprop done idx=%d", nIndex);
        return FALSE;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Trace("SEH setprop idx=%d", nIndex);
        return FALSE;
    }
}

static BOOL WINAPI GetPropertyData(HUNIT hUnit, INT nIndex, PUNIT_PROPERTY_VALUE pValue)
{
    __try
    {
        // 先清零，避免 IDE 忽略返回值时读到未初始化的字符串指针
        if (pValue)
            ZeroMemory(pValue, sizeof(UNIT_PROPERTY_VALUE));
        CUnit* u = FindUnitByHUnit(hUnit);
        if (u == NULL)
        {
            Trace("getprop: unit not found hUnit=%p idx=%d", (void*)hUnit, nIndex);
            return FALSE;
        }
        Trace("getprop unit=%p idx=%d", (void*)hUnit, nIndex);
        BOOL ok = GetPropertyValue(u, nIndex, pValue);
        if (nIndex <= 3 && pValue)
            Trace("getprop idx=%d -> %d ok=%d", nIndex, pValue->m_int, ok);
        return ok;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Trace("SEH getprop idx=%d", nIndex);
        return FALSE;
    }
}

static HGLOBAL WINAPI GetAllPropertyData(HUNIT hUnit)
{
    __try
    {
        CUnit* u = FindUnitByHUnit(hUnit);
        if (u == NULL)
            return NULL;
        Trace("getall unit=%p size=%d", (void*)hUnit, (int)sizeof(UnitBlob));
        HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, sizeof(UnitBlob));
        if (h == NULL)
            return NULL;
        void* p = GlobalLock(h);
        if (p)
        {
            memcpy(p, &u->prop, sizeof(UnitBlob));
            GlobalUnlock(h);
        }
        return h;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Trace("SEH getall");
        return NULL;
    }
}

static BOOL WINAPI PropertyUpdateUI(HUNIT hUnit, INT nIndex)
{
    Trace("updateui unit=%p idx=%d", (void*)hUnit, nIndex);
    return TRUE;
}

static BOOL WINAPI NeedThisKey(HUNIT hUnit, WORD wKey)
{
    (void)hUnit; (void)wKey;
    return FALSE;
}

static INT WINAPI NotifyReceiver(INT nMsg, DWORD dwParam1, DWORD dwParam2)
{
    Trace("notifyrecv msg=%d p1=%p p2=%p", nMsg, (void*)dwParam1, (void*)dwParam2);
    if (nMsg == NU_GET_CREATE_SIZE_IN_DESIGNER)
    {
        if (dwParam1) *(INT*)dwParam1 = 240;
        if (dwParam2) *(INT*)dwParam2 = 80;
        return 1;
    }
    return 0;
}

static PFN_INTERFACE WINAPI MakeInterface(INT nInterfaceNO, PFN_CREATE_UNIT create)
{
    Trace("itf %d", nInterfaceNO);
    switch (nInterfaceNO)
    {
    case ITF_CREATE_UNIT:                 return (PFN_INTERFACE)create;
    case ITF_NOTIFY_PROPERTY_CHANGED:     return (PFN_INTERFACE)NotifyPropertyChanged;
    case ITF_GET_PROPERTY_DATA:           return (PFN_INTERFACE)GetPropertyData;
    case ITF_GET_ALL_PROPERTY_DATA:       return (PFN_INTERFACE)GetAllPropertyData;
    case ITF_PROPERTY_UPDATE_UI:          return (PFN_INTERFACE)PropertyUpdateUI;
    case ITF_IS_NEED_THIS_KEY:            return (PFN_INTERFACE)NeedThisKey;
    case ITF_GET_NOTIFY_RECEIVER:         return (PFN_INTERFACE)NotifyReceiver;
    }
    return NULL;
}

PFN_INTERFACE WINAPI Interface_Window(INT no)
{
    return MakeInterface(no, Create_Window);
}
PFN_INTERFACE WINAPI Interface_Panel(INT no)
{
    return MakeInterface(no, Create_Panel);
}
PFN_INTERFACE WINAPI Interface_Button(INT no)
{
    return MakeInterface(no, Create_Button);
}
