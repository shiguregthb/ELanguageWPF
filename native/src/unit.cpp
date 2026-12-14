// ELanguageWPF 3 - 组件窗口、属性、事件与接口
//
// 设计原则（与旧实现彻底切割）：
//   1. 原生窗口先保证“能用”：设计期自绘占位框，运行期在 WPF 不可用时也能自绘；
//   2. 所有跨线程调用都是异步 PostMessage，绝不在 UI 线程等待 WPF；
//   3. HUNIT 只使用 NAS_CREATE_CWND_OBJECT_FROM_HWND 创建的系统 CWnd*；
//   4. 不修改进程 DPI 感知级别，不占用 GWLP_USERDATA。
#include "elwp.h"
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <vector>
#include <string>
#include <algorithm>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <set>
#include <windowsx.h>
#include <wincrypt.h>
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "advapi32.lib")

static LRESULT CALLBACK UnitProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

BOOL g_utf8Mode = FALSE;

static char* GbkToUtf8Alloc(const char* gbk);
static char* Utf8ToGbkAlloc(const char* utf8);
static const char* CmdTextArg(INT nArgCount, PMDATA_INF pArgInf);
static char* ReadAllFile(const char* path, int* outSize);
static const BYTE* BinDataArg(INT nArgCount, PMDATA_INF pArgInf, int* outLen);
static void ClearVirtualView(CUnit* u);
static LPBYTE MakeBin(const char* data, int len);
void CopyUtf8(char* dst, size_t cap, const char* src);

static BOOL    IsBindContainer(INT kind);
static CUnit*  FindBindParent(CUnit* child, CUnit* box, const RECT& boxOld);
static CUnit*  FindBindParentAt(CUnit* child);
static BOOL    EditTabItems(CUnit* u);
static void    RememberPage(DWORD formId, DWORD unitId, INT page);
static INT     RecallPage(DWORD formId, DWORD unitId);
static INT     LoadPageFromRegistry(DWORD formId, DWORD unitId);

static CUnit*  FindOwnerTab(CUnit* child);
static void    ApplyTabPageChildren(CUnit* tab);
static void    MoveBoundChildren(CUnit* box, const RECT& oldRc, const RECT& newRc);
static void    UncheckRadioSiblings(CUnit* self);

HINSTANCE      g_hInst = NULL;
PFN_NOTIFY_SYS g_notifySys = NULL;
static INT     s_hostChange = 0;   // 内部显隐宿主时抑制子窗口的可视同步

// ---------------------------------------------------------------------------
// 诊断

static int s_trace = -1;

// 某些环境（壳/手工映射）下 DllMain 可能没有正常执行，g_hInst 为空。
// 用本模块内的函数地址反查 HMODULE，保证类注册、日志、Core.dll 路径都正确。
HMODULE SelfModule()
{
    if (g_hInst != NULL)
        return g_hInst;
    HMODULE mod = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                       GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCSTR)&Trace, &mod);
    return mod;
}

void Trace(const char* fmt, ...)
{
    if (s_trace < 0)
    {
        char v[16] = { 0 };
        DWORD n = GetEnvironmentVariableA("ELWP_TRACE", v, sizeof(v));
        s_trace = (n > 0 && v[0] == '1') ? 1 : 0;
    }
    if (!s_trace || SelfModule() == NULL)
        return;

    char buf[768];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
    va_end(ap);

    char path[MAX_PATH] = { 0 };
    GetModuleFileNameA(SelfModule(), path, MAX_PATH);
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
// 与易运行时交互的基础服务

INT WINAPI NotifySys(INT nMsg, DWORD dwParam1, DWORD dwParam2)
{
    if (g_notifySys == NULL)
        return 0;
    return g_notifySys(nMsg, dwParam1, dwParam2);
}

void* SysAlloc(size_t n)
{
    void* p = (void*)(INT_PTR)NotifySys(NRS_MALLOC, (DWORD)n, 0);
    if (p == NULL && g_notifySys == NULL)
        p = malloc(n);
    return p;
}

void SysFree(void* p)
{
    if (p == NULL)
        return;
    if (g_notifySys)
        NotifySys(NRS_MFREE, (DWORD)(INT_PTR)p, 0);
    else
        free(p);
}

void CopyGbk(char* dst, size_t cap, const char* src)
{
    if (dst == NULL || cap == 0)
        return;
    dst[0] = 0;
    if (src == NULL)
        return;

    if (g_utf8Mode)
    {
        char* utf8 = GbkToUtf8Alloc(src);
        if (utf8 != NULL)
        {
            CopyUtf8(dst, cap, utf8);
            free(utf8);
            return;
        }
    }

    size_t n = strlen(src);
    BOOL truncated = FALSE;
    if (n >= cap)
    {
        n = cap - 1;
        truncated = TRUE;
    }

    // 只在确实截断时检查是否切开了 GBK 双字节字符
    if (truncated)
    {
        size_t i = 0;
        while (i < n)
        {
            BYTE b = (BYTE)src[i];
            if (b >= 0x81 && b <= 0xFE)
            {
                if (i + 1 >= n)
                {
                    n = i;
                    break;
                }
                i += 2;
            }
            else
            {
                i++;
            }
        }
    }

    memcpy(dst, src, n);
    dst[n] = 0;
}

// 内部 UTF-8 文本拷贝（不转换编码），截断时不会切到多字节序列中间。
void CopyUtf8(char* dst, size_t cap, const char* src)
{
    if (dst == NULL || cap == 0)
        return;
    dst[0] = 0;
    if (src == NULL)
        return;
    size_t n = strlen(src);
    if (n >= cap)
    {
        n = cap - 1;
        while (n > 0 && (((unsigned char)src[n]) & 0xC0) == 0x80)
            n--;
    }
    memcpy(dst, src, n);
    dst[n] = 0;
}

// API 输入：UTF-8 模式按原字节保存，GBK 模式按 GBK 保存。
void CopyApiText(char* dst, size_t cap, const char* src)
{
    if (g_utf8Mode)
        CopyUtf8(dst, cap, src);
    else
        CopyGbk(dst, cap, src);
}

static void SetWindowTextMode(HWND hwnd, const char* text)
{
    if (hwnd == NULL)
        return;
    WCHAR w[1024];
    w[0] = 0;
    if (text != NULL && text[0] != 0)
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, text, -1, w, 1024);
    SetWindowTextW(hwnd, w);
}

static void GetWindowTextMode(HWND hwnd, char* out, int cap)
{
    if (out == NULL || cap <= 0)
        return;
    out[0] = 0;
    if (hwnd == NULL)
        return;
    WCHAR w[2048];
    w[0] = 0;
    GetWindowTextW(hwnd, w, 2048);
    WideCharToMultiByte(g_utf8Mode ? CP_UTF8 : 936, 0, w, -1, out, cap, NULL, NULL);
}

static BOOL FileExistsMode(const char* path)
{
    if (path == NULL || path[0] == 0)
        return FALSE;
    if (g_utf8Mode)
    {
        WCHAR w[MAX_PATH];
        w[0] = 0;
        MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH);
        DWORD a = GetFileAttributesW(w);
        return a != INVALID_FILE_ATTRIBUTES;
    }
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES;
}

char* CloneGbkText(const char* text)
{
    if (text == NULL || text[0] == 0)
        return NULL;
    size_t n = strlen(text);
    char* p = (char*)SysAlloc(n + 1);
    if (p)
        memcpy(p, text, n + 1);
    return p;
}

// ---------------------------------------------------------------------------
// 注册表

#define ELWP_MAX_UNITS 1024
static CUnit*           s_units[ELWP_MAX_UNITS];
static INT              s_count = 0;
static CRITICAL_SECTION s_lock;
static INIT_ONCE        s_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK InitLock(PINIT_ONCE, PVOID, PVOID*)
{
    InitializeCriticalSection(&s_lock);
    return TRUE;
}

static void Lock()
{
    InitOnceExecuteOnce(&s_once, InitLock, NULL, NULL);
    EnterCriticalSection(&s_lock);
}

static void Unlock()
{
    LeaveCriticalSection(&s_lock);
}

void RegisterUnit(CUnit* u)
{
    if (u == NULL)
        return;
    Lock();
    if (s_count < ELWP_MAX_UNITS)
        s_units[s_count++] = u;
    Unlock();
}

void UnregisterUnit(CUnit* u)
{
    if (u == NULL)
        return;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        if (s_units[i] == u)
        {
            s_units[i] = s_units[--s_count];
            break;
        }
    }
    Unlock();
}

CUnit* UnitByHandle(HUNIT h)
{
    if (h == 0)
        return NULL;
    CUnit* found = NULL;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        if (s_units[i]->eunit == h)
        {
            found = s_units[i];
            break;
        }
    }
    Unlock();
    return found;
}

CUnit* UnitByIds(DWORD formId, DWORD unitId)
{
    CUnit* found = NULL;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        if (s_units[i]->formId == formId && s_units[i]->unitId == unitId)
        {
            found = s_units[i];
            break;
        }
    }
    Unlock();
    return found;
}

CUnit* UnitByHwnd(HWND hwnd)
{
    if (hwnd == NULL)
        return NULL;
    CUnit* found = NULL;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        if (s_units[i]->hwnd == hwnd)
        {
            found = s_units[i];
            break;
        }
    }
    Unlock();
    return found;
}

HWND HwndByBridge(INT bridgeId)
{
    if (bridgeId == 0)
        return NULL;
    HWND h = NULL;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        if (s_units[i]->bridgeId == bridgeId)
        {
            h = s_units[i]->hwnd;
            break;
        }
    }
    Unlock();
    return h;
}

// 取当前组件快照，供数据绑定等“遍历所有组件”的场景使用；返回数量。
INT SnapshotUnits(CUnit** out, INT max)
{
    if (out == NULL || max <= 0)
        return 0;
    INT n = 0;
    Lock();
    for (INT i = 0; i < s_count && n < max; i++)
        out[n++] = s_units[i];
    Unlock();
    return n;
}

static CUnit* UnitFromArg(PMDATA_INF pArgInf)
{
    if (pArgInf == NULL)
        return NULL;
    return UnitByIds(pArgInf[0].m_unit.m_dwFormID, pArgInf[0].m_unit.m_dwUnitID);
}

// 右键菜单：把设计期「目标组件ID」解析成运行期句柄，发给托管侧挂 ContextMenu。
static void SyncContextMenuTarget(CUnit* menu)
{
    if (menu == NULL || menu->kind != K_MENU || menu->prop.menuMode == 0)
        return;
    CUnit* target = UnitByIds(menu->prop.ctxTargetFormId, menu->prop.ctxTargetUnitId);
    if (menu->bridgeId)
        BridgeSet(menu, P_CONTEXT_TARGET, target ? (INT)(INT_PTR)target->hwnd : 0, "");
}

static void NotifyContextMenusForTarget(CUnit* target)
{
    if (target == NULL || target->kind == K_MENU)
        return;
    CUnit* units[ELWP_MAX_UNITS];
    INT n = SnapshotUnits(units, ELWP_MAX_UNITS);
    for (INT i = 0; i < n; i++)
    {
        CUnit* menu = units[i];
        if (menu == NULL || menu->kind != K_MENU || menu->prop.menuMode == 0)
            continue;
        if (menu->prop.ctxTargetFormId == target->formId &&
            menu->prop.ctxTargetUnitId == target->unitId &&
            menu->bridgeId)
            BridgeSet(menu, P_CONTEXT_TARGET, (INT)(INT_PTR)target->hwnd, "");
    }
}

static BOOL IsLayoutKind(INT kind)
{
    return kind >= K_GRID && kind <= K_CANVAS;
}

static BOOL IsEditKind(INT kind)
{
    return kind == K_EDIT || kind == K_PASSWORD || kind == K_RICHTEXT || kind == K_NUMBER;
}

static BOOL IsCheckKind(INT kind)
{
    return kind == K_CHECK || kind == K_RADIO || kind == K_TOGGLE;
}

// ---------------------------------------------------------------------------
// 默认值 / 属性映射

static void ClampText(char* p, size_t cap)
{
    if (p == NULL || cap == 0)
        return;
    p[cap - 1] = 0;
}

static void ClampProps(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->prop.radius < 0)        u->prop.radius = 0;
    if (u->prop.radius > 64)       u->prop.radius = 64;
    if (u->prop.webRadius < 0)     u->prop.webRadius = 0;
    if (u->prop.webRadius > 128)   u->prop.webRadius = 128;
    if (u->prop.padding < 0)       u->prop.padding = 0;
    if (u->prop.padding > 64)      u->prop.padding = 64;
    if (u->prop.fontSize < 6)      u->prop.fontSize = 6;
    if (u->prop.fontSize > 72)     u->prop.fontSize = 72;
    if (u->prop.menuFontSize < 6)  u->prop.menuFontSize = 6;
    if (u->prop.menuFontSize > 72) u->prop.menuFontSize = 72;
    if (u->prop.menuRadius < 0)    u->prop.menuRadius = 0;
    if (u->prop.menuRadius > 64)   u->prop.menuRadius = 64;
    if (u->prop.effect < 0)        u->prop.effect = 0;
    if (u->prop.effect > 3)        u->prop.effect = 3;
    if (u->prop.effectAlpha < 0)   u->prop.effectAlpha = 0;
    if (u->prop.effectAlpha > 255) u->prop.effectAlpha = 255;
    if (u->prop.effectBlur < 0)    u->prop.effectBlur = 0;
    if (u->prop.effectBlur > 100)  u->prop.effectBlur = 100;
    if (u->prop.effectDepth < 0)   u->prop.effectDepth = 0;
    if (u->prop.effectDepth > 64)  u->prop.effectDepth = 64;
    if (u->prop.effectDir < 0)     u->prop.effectDir = 0;
    if (u->prop.effectDir > 360)   u->prop.effectDir = 360;
    if (u->prop.effectOpacity < 0) u->prop.effectOpacity = 0;
    if (u->prop.effectOpacity > 100) u->prop.effectOpacity = 100;
    u->prop.labelFrost = u->prop.labelFrost ? 1 : 0;
    if (u->prop.labelFrostBlur < 0) u->prop.labelFrostBlur = 0;
    if (u->prop.labelFrostBlur > 100) u->prop.labelFrostBlur = 100;
    u->prop.labelTransparent = u->prop.labelTransparent ? 1 : 0;
    u->prop.enabled = u->prop.enabled ? 1 : 0;
    u->prop.borderless = u->prop.borderless ? 1 : 0;
    u->prop.animate = u->prop.animate ? 1 : 0;
    u->prop.hideHost = u->prop.hideHost ? 1 : 0;
    u->prop.imageMode = (u->prop.imageMode < 0) ? 0 : (u->prop.imageMode > 2 ? 2 : u->prop.imageMode);
    u->prop.movable = u->prop.movable ? 1 : 0;
    u->prop.btnMin = u->prop.btnMin ? 1 : 0;
    u->prop.btnMax = u->prop.btnMax ? 1 : 0;
    u->prop.btnClose = u->prop.btnClose ? 1 : 0;
    u->prop.dpiScale = u->prop.dpiScale ? 1 : 0;
    u->prop.menuOrient = u->prop.menuOrient & 0x3F;
    u->prop.menuImageMode = (u->prop.menuImageMode < 0) ? 0 : (u->prop.menuImageMode > 2 ? 2 : u->prop.menuImageMode);
    if (u->prop.menuOpacity < 0) u->prop.menuOpacity = 0;
    if (u->prop.menuOpacity > 100) u->prop.menuOpacity = 100;
    u->prop.menuBlur = u->prop.menuBlur ? 1 : 0;
    u->prop.menuMode = u->prop.menuMode ? 1 : 0;
    u->prop.fontBold = u->prop.fontBold ? 1 : 0;
    u->prop.fontItalic = u->prop.fontItalic ? 1 : 0;
    u->prop.fontUnderline = u->prop.fontUnderline ? 1 : 0;
    if (u->prop.textAlign < 0) u->prop.textAlign = 0;
    if (u->prop.textAlign > 2) u->prop.textAlign = 2;
    if (u->prop.textValign < 0) u->prop.textValign = 0;
    if (u->prop.textValign > 2) u->prop.textValign = 2;
    ClampText(u->prop.fontName, sizeof(u->prop.fontName));

    // v6：布局组件与布局附加属性
    if (u->prop.gridGapX < 0)   u->prop.gridGapX = 0;
    if (u->prop.gridGapX > 200) u->prop.gridGapX = 200;
    if (u->prop.gridGapY < 0)   u->prop.gridGapY = 0;
    if (u->prop.gridGapY > 200) u->prop.gridGapY = 200;
    u->prop.stackOrient = u->prop.stackOrient ? 1 : 0;
    if (u->prop.stackSpacing < 0)   u->prop.stackSpacing = 0;
    if (u->prop.stackSpacing > 200) u->prop.stackSpacing = 200;
    u->prop.stackStretch = u->prop.stackStretch ? 1 : 0;
    u->prop.wrapOrient = u->prop.wrapOrient ? 1 : 0;
    if (u->prop.wrapGapX < 0)   u->prop.wrapGapX = 0;
    if (u->prop.wrapGapX > 200) u->prop.wrapGapX = 200;
    if (u->prop.wrapGapY < 0)   u->prop.wrapGapY = 0;
    if (u->prop.wrapGapY > 200) u->prop.wrapGapY = 200;
    if (u->prop.dockEdge < 0) u->prop.dockEdge = 0;
    if (u->prop.dockEdge > 4) u->prop.dockEdge = 4;
    if (u->prop.gridRow < -1)  u->prop.gridRow = -1;
    if (u->prop.gridRow > 255) u->prop.gridRow = 255;
    if (u->prop.gridCol < -1)  u->prop.gridCol = -1;
    if (u->prop.gridCol > 255) u->prop.gridCol = 255;
    if (u->prop.gridRowSpan < 1)  u->prop.gridRowSpan = 1;
    if (u->prop.gridRowSpan > 64) u->prop.gridRowSpan = 64;
    if (u->prop.gridColSpan < 1)  u->prop.gridColSpan = 1;
    if (u->prop.gridColSpan > 64) u->prop.gridColSpan = 64;
    ClampText(u->prop.gridCols, sizeof(u->prop.gridCols));
    ClampText(u->prop.gridRows, sizeof(u->prop.gridRows));

    if (u->prop.tabIndex < 0)  u->prop.tabIndex = 0;
    if (u->prop.tabIndex > 63) u->prop.tabIndex = 63;
    u->prop.expanded = u->prop.expanded ? 1 : 0;
    ClampText(u->prop.tabItems, sizeof(u->prop.tabItems));
    if (u->prop.pageIndex < 0)  u->prop.pageIndex = 0;
    if (u->prop.pageIndex > 63) u->prop.pageIndex = 63;
    if (u->prop.tabHeaderPos < 0) u->prop.tabHeaderPos = 0;
    if (u->prop.tabHeaderPos > 3) u->prop.tabHeaderPos = 3;
    u->prop.tabTextVert = u->prop.tabTextVert ? 1 : 0;
    u->prop.tabHideHeader = u->prop.tabHideHeader ? 1 : 0;
    u->prop.tabDefaultColors = u->prop.tabDefaultColors ? 1 : 0;
    if (u->prop.tabHeaderW < 0) u->prop.tabHeaderW = 0;
    if (u->prop.tabHeaderW > 2000) u->prop.tabHeaderW = 2000;
    if (u->prop.tabHeaderH < 0) u->prop.tabHeaderH = 0;
    if (u->prop.tabHeaderH > 2000) u->prop.tabHeaderH = 2000;
    ClampText(u->prop.tabImageFile, sizeof(u->prop.tabImageFile));

    ClampText(u->prop.tag, sizeof(u->prop.tag));
    ClampText(u->prop.title, sizeof(u->prop.title));
    ClampText(u->prop.text, sizeof(u->prop.text));
    ClampText(u->prop.menuItems, sizeof(u->prop.menuItems));
    ClampText(u->prop.imageFile, sizeof(u->prop.imageFile));
    ClampText(u->prop.menuImage, sizeof(u->prop.menuImage));

    // v12：编辑框
    ClampText(u->prop.editHint, sizeof(u->prop.editHint));
    u->prop.editMultiline = u->prop.editMultiline ? 1 : 0;
    u->prop.editReadOnly = u->prop.editReadOnly ? 1 : 0;
    if (u->prop.editMaxLength < 0) u->prop.editMaxLength = 0;
    if (u->prop.editMaxLength > 65535) u->prop.editMaxLength = 65535;
    ClampText(u->prop.passwordChar, sizeof(u->prop.passwordChar));
    u->prop.checkedState = u->prop.checkedState ? 1 : 0;
    ClampText(u->prop.radioGroup, sizeof(u->prop.radioGroup));
    ClampText(u->prop.comboItems, sizeof(u->prop.comboItems));
    if (u->prop.selectedIndex < 0) u->prop.selectedIndex = 0;
    if (u->prop.selectedIndex > 255) u->prop.selectedIndex = 255;
    u->prop.comboEditable = u->prop.comboEditable ? 1 : 0;
    if (u->prop.numberDecimals < 0) u->prop.numberDecimals = 0;
    if (u->prop.numberDecimals > 6) u->prop.numberDecimals = 6;
    if (u->prop.numberStep <= 0) u->prop.numberStep = 1;
    if (u->prop.numberMax < u->prop.numberMin)
    {
        DOUBLE t = u->prop.numberMin;
        u->prop.numberMin = u->prop.numberMax;
        u->prop.numberMax = t;
    }
    if (u->prop.numberValue < u->prop.numberMin) u->prop.numberValue = u->prop.numberMin;
    if (u->prop.numberValue > u->prop.numberMax) u->prop.numberValue = u->prop.numberMax;
    if (u->prop.sliderMax < u->prop.sliderMin)
    {
        DOUBLE t = u->prop.sliderMin;
        u->prop.sliderMin = u->prop.sliderMax;
        u->prop.sliderMax = t;
    }
    if (u->prop.sliderStep <= 0) u->prop.sliderStep = 1;
    if (u->prop.sliderValue < u->prop.sliderMin) u->prop.sliderValue = u->prop.sliderMin;
    if (u->prop.sliderValue > u->prop.sliderMax) u->prop.sliderValue = u->prop.sliderMax;
    u->prop.sliderOrient = u->prop.sliderOrient ? 1 : 0;
    u->prop.sliderShowValue = u->prop.sliderShowValue ? 1 : 0;
    if (u->prop.progressMax < u->prop.progressMin)
    {
        DOUBLE t = u->prop.progressMin;
        u->prop.progressMin = u->prop.progressMax;
        u->prop.progressMax = t;
    }
    if (u->prop.progressValue < u->prop.progressMin) u->prop.progressValue = u->prop.progressMin;
    if (u->prop.progressValue > u->prop.progressMax) u->prop.progressValue = u->prop.progressMax;
    u->prop.progressOrient = u->prop.progressOrient ? 1 : 0;
    u->prop.progressShowText = u->prop.progressShowText ? 1 : 0;
    u->prop.progressIndeterminate = u->prop.progressIndeterminate ? 1 : 0;
    u->prop.progressSystemStyle = u->prop.progressSystemStyle ? 1 : 0;
    u->prop.progressImageMode = u->prop.progressImageMode ? 1 : 0;
    ClampText(u->prop.imageSource, sizeof(u->prop.imageSource));
    ClampText(u->prop.imageAnim, sizeof(u->prop.imageAnim));
    ClampText(u->prop.linkUrl, sizeof(u->prop.linkUrl));
    if (u->prop.tipAutoHide < 0) u->prop.tipAutoHide = 0;
    u->prop.tipVisible = u->prop.tipVisible ? 1 : 0;
    if (u->prop.sepThickness < 1) u->prop.sepThickness = 1;
    if (u->prop.sepThickness > 64) u->prop.sepThickness = 64;
    u->prop.sepOrient = u->prop.sepOrient ? 1 : 0;
    ClampText(u->prop.dateText, sizeof(u->prop.dateText));
    ClampText(u->prop.dateFormat, sizeof(u->prop.dateFormat));
    ClampText(u->prop.dateMin, sizeof(u->prop.dateMin));
    ClampText(u->prop.dateMax, sizeof(u->prop.dateMax));
    u->prop.dateShowWeek = u->prop.dateShowWeek ? 1 : 0;
    u->prop.dateEditable = u->prop.dateEditable ? 1 : 0;
    ClampText(u->prop.calDate, sizeof(u->prop.calDate));
    ClampText(u->prop.calMin, sizeof(u->prop.calMin));
    ClampText(u->prop.calMax, sizeof(u->prop.calMax));
    u->prop.calShowWeek = u->prop.calShowWeek ? 1 : 0;
    u->prop.calShowToday = u->prop.calShowToday ? 1 : 0;
    if (u->prop.calMode < 0) u->prop.calMode = 0;
    if (u->prop.calMode > 2) u->prop.calMode = 2;
    u->prop.colorAlpha = u->prop.colorAlpha < 0 ? 0 : (u->prop.colorAlpha > 255 ? 255 : u->prop.colorAlpha);
    u->prop.colorShowAlpha = u->prop.colorShowAlpha ? 1 : 0;
    u->prop.colorPanelMode = u->prop.colorPanelMode ? 1 : 0;
    u->prop.solidRegion = u->prop.solidRegion ? 1 : 0;
    if (u->prop.solidRadius < -1) u->prop.solidRadius = -1;
    if (u->prop.solidRadius > 64) u->prop.solidRadius = 64;
    ClampText(u->prop.iconFile, sizeof(u->prop.iconFile));
    // 等待动画
    if (u->prop.spinStyle < 0) u->prop.spinStyle = 0;
    if (u->prop.spinStyle > 2) u->prop.spinStyle = 2;
    if (u->prop.spinWidth < 1) u->prop.spinWidth = 1;
    if (u->prop.spinWidth > 64) u->prop.spinWidth = 64;
    if (u->prop.spinRadius < 0) u->prop.spinRadius = 0;
    if (u->prop.spinRadius > 512) u->prop.spinRadius = 512;
    if (u->prop.spinSpeed < 30) u->prop.spinSpeed = 30;
    if (u->prop.spinSpeed > 3600) u->prop.spinSpeed = 3600;
    if (u->prop.spinAuto < 0) u->prop.spinAuto = 0;
    if (u->prop.spinAuto > 1) u->prop.spinAuto = 1;
    if (u->prop.spinPlaying < 0) u->prop.spinPlaying = 0;
    if (u->prop.spinPlaying > 1) u->prop.spinPlaying = 1;
    if (u->prop.listSelected < -1) u->prop.listSelected = -1;
    if (u->prop.listMulti < 0) u->prop.listMulti = 0;
    if (u->prop.listMulti > 1) u->prop.listMulti = 1;
    if (u->prop.listScroll < 0) u->prop.listScroll = 0;
    if (u->prop.listScroll > 1) u->prop.listScroll = 1;
    ClampText(u->prop.statusRight, sizeof(u->prop.statusRight));
    if (u->prop.notifyType < 0) u->prop.notifyType = 0;
    if (u->prop.notifyType > 3) u->prop.notifyType = 3;
    u->prop.notifyClosable = u->prop.notifyClosable ? 1 : 0;
    if (u->prop.notifyAutoClose < 0) u->prop.notifyAutoClose = 0;
    ClampText(u->prop.notifyIcon, sizeof(u->prop.notifyIcon));
    u->prop.trayVisible = u->prop.trayVisible ? 1 : 0;
    ClampText(u->prop.trayIcon, sizeof(u->prop.trayIcon));
    ClampText(u->prop.trayTip, sizeof(u->prop.trayTip));
    ClampText(u->prop.trayMenu, sizeof(u->prop.trayMenu));
    u->prop.toolShowText = u->prop.toolShowText ? 1 : 0;
    u->prop.toolOrient = u->prop.toolOrient ? 1 : 0;
    if (u->prop.toolIconSize < 8) u->prop.toolIconSize = 8;
    if (u->prop.toolIconSize > 64) u->prop.toolIconSize = 64;
    if (u->prop.toolSpacing < 0) u->prop.toolSpacing = 0;
    if (u->prop.toolSpacing > 64) u->prop.toolSpacing = 64;
    if (u->prop.shapeType < 0) u->prop.shapeType = 0;
    if (u->prop.shapeType > 3) u->prop.shapeType = 3;
    if (u->prop.shapeStrokeWidth < 0) u->prop.shapeStrokeWidth = 0;
    if (u->prop.shapeStrokeWidth > 64) u->prop.shapeStrokeWidth = 64;
    if (u->prop.shapeOpacity < 0) u->prop.shapeOpacity = 0;
    if (u->prop.shapeOpacity > 100) u->prop.shapeOpacity = 100;
    if (u->prop.shapeLineDir < 0) u->prop.shapeLineDir = 0;
    if (u->prop.shapeLineDir > 2) u->prop.shapeLineDir = 2;
    ClampText(u->prop.shapePath, sizeof(u->prop.shapePath));
    ClampText(u->prop.mediaFile, sizeof(u->prop.mediaFile));
    u->prop.mediaAutoplay = u->prop.mediaAutoplay ? 1 : 0;
    u->prop.mediaLoop = u->prop.mediaLoop ? 1 : 0;
    u->prop.mediaMute = u->prop.mediaMute ? 1 : 0;
    u->prop.mediaControls = u->prop.mediaControls ? 1 : 0;
    u->prop.mediaFrameMode = u->prop.mediaFrameMode ? 1 : 0;
    u->prop.mediaTransparent = u->prop.mediaTransparent ? 1 : 0;
    if (u->prop.mediaVolume < 0) u->prop.mediaVolume = 0;
    if (u->prop.mediaVolume > 100) u->prop.mediaVolume = 100;
    if (u->prop.mediaStretch < 0) u->prop.mediaStretch = 0;
    if (u->prop.mediaStretch > 3) u->prop.mediaStretch = 3;
    if (u->prop.mediaTime < 0) u->prop.mediaTime = 0;
    if (u->prop.mediaFrame < 0) u->prop.mediaFrame = 0;
    if (u->prop.mediaDuration < 0) u->prop.mediaDuration = 0;
    if (u->prop.mediaFrames < 0) u->prop.mediaFrames = 0;
    u->prop.webDevTools = u->prop.webDevTools ? 1 : 0;
    u->prop.webCapture = u->prop.webCapture ? 1 : 0;
    u->prop.webIntercept = u->prop.webIntercept ? 1 : 0;
    ClampText(u->prop.webUrl, sizeof(u->prop.webUrl));
    ClampText(u->prop.webUserData, sizeof(u->prop.webUserData));
    ClampText(u->prop.webFilter, sizeof(u->prop.webFilter));
    ClampText(u->prop.webRedirect, sizeof(u->prop.webRedirect));
    ClampText(u->prop.webInject, sizeof(u->prop.webInject));
    u->prop.winTransparent = u->prop.winTransparent ? 1 : 0;
    u->prop.solidTopLine = u->prop.solidTopLine ? 1 : 0;
    u->prop.packetEnabled = u->prop.packetEnabled ? 1 : 0;
    if (u->prop.packetPort < 0) u->prop.packetPort = 0;
    if (u->prop.packetPort > 65535) u->prop.packetPort = 65535;
    u->prop.proxyEnabled = u->prop.proxyEnabled ? 1 : 0;
    if (u->prop.proxyListen < 1) u->prop.proxyListen = 1;
    if (u->prop.proxyListen > 65535) u->prop.proxyListen = 65535;
    if (u->prop.proxyTargetPort < 1) u->prop.proxyTargetPort = 1;
    if (u->prop.proxyTargetPort > 65535) u->prop.proxyTargetPort = 65535;
    ClampText(u->prop.proxyHost, sizeof(u->prop.proxyHost));
    u->prop.webWsCapture = u->prop.webWsCapture ? 1 : 0;
    ClampText(u->prop.webWsRules, sizeof(u->prop.webWsRules));
    u->prop.drawReadonly = u->prop.drawReadonly ? 1 : 0;
    if (u->prop.drawWidth < 1) u->prop.drawWidth = 1;
    if (u->prop.drawWidth > 64) u->prop.drawWidth = 64;
    if (u->prop.drawMode < 0) u->prop.drawMode = 0;
    if (u->prop.drawMode > 2) u->prop.drawMode = 2;
    if (u->prop.chartType < 0) u->prop.chartType = 0;
    if (u->prop.chartType > 2) u->prop.chartType = 2;
    u->prop.chartLegend = u->prop.chartLegend ? 1 : 0;
    u->prop.chartValues = u->prop.chartValues ? 1 : 0;
    u->prop.chartGrid = u->prop.chartGrid ? 1 : 0;
    ClampText(u->prop.chartData, sizeof(u->prop.chartData));
    ClampText(u->prop.chartTitle, sizeof(u->prop.chartTitle));
    if (u->prop.animProp < 0) u->prop.animProp = 0;
    if (u->prop.animProp > 7) u->prop.animProp = 7;
    if (u->prop.animDuration < 1) u->prop.animDuration = 300;
    if (u->prop.animDelay < 0) u->prop.animDelay = 0;
    if (u->prop.animEasing < 0) u->prop.animEasing = 0;
    if (u->prop.animEasing > 4) u->prop.animEasing = 4;
    u->prop.animLoop = u->prop.animLoop ? 1 : 0;
    u->prop.animAutoReverse = u->prop.animAutoReverse ? 1 : 0;
    u->prop.animAutoStart = u->prop.animAutoStart ? 1 : 0;
    if (u->prop.transOriginX < 0) u->prop.transOriginX = 0;
    if (u->prop.transOriginX > 1) u->prop.transOriginX = 1;
    if (u->prop.transOriginY < 0) u->prop.transOriginY = 0;
    if (u->prop.transOriginY > 1) u->prop.transOriginY = 1;
    u->prop.transAutoApply = u->prop.transAutoApply ? 1 : 0;
    if (u->prop.flashEngine < 0) u->prop.flashEngine = 0;
    if (u->prop.flashEngine > 2) u->prop.flashEngine = 2;
    u->prop.flashAutoplay = u->prop.flashAutoplay ? 1 : 0;
    u->prop.flashLoop = u->prop.flashLoop ? 1 : 0;
    if (u->prop.flashScale < 0) u->prop.flashScale = 0;
    if (u->prop.flashScale > 3) u->prop.flashScale = 3;
    u->prop.flashControls = u->prop.flashControls ? 1 : 0;
    u->prop.flashMute = u->prop.flashMute ? 1 : 0;
    u->prop.flashFullscreen = u->prop.flashFullscreen ? 1 : 0;
    ClampText(u->prop.flashUrl, sizeof(u->prop.flashUrl));
    ClampText(u->prop.flashRuffleDir, sizeof(u->prop.flashRuffleDir));
    ClampText(u->prop.flashVars, sizeof(u->prop.flashVars));
    ClampText(u->prop.flashRedirect, sizeof(u->prop.flashRedirect));
    u->prop.flashMenu = u->prop.flashMenu ? 1 : 0;
    ClampText(u->prop.flashMovieData, sizeof(u->prop.flashMovieData));
    ClampText(u->prop.flashSwRemote, sizeof(u->prop.flashSwRemote));
    ClampText(u->prop.flashBase, sizeof(u->prop.flashBase));
    ClampText(u->prop.flashSAlign, sizeof(u->prop.flashSAlign));
    if (u->prop.flashScriptAccess < 0) u->prop.flashScriptAccess = 0;
    if (u->prop.flashScriptAccess > 2) u->prop.flashScriptAccess = 2;
    if (u->prop.flashWMode < 0) u->prop.flashWMode = 0;
    if (u->prop.flashWMode > 2) u->prop.flashWMode = 2;
    if (u->prop.flashAlignMode < 0) u->prop.flashAlignMode = 0;
    if (u->prop.flashAlignMode > 3) u->prop.flashAlignMode = 3;
    if (u->prop.flashQuality < 0) u->prop.flashQuality = 0;
    if (u->prop.flashQuality > 3) u->prop.flashQuality = 3;
    if (u->prop.flashTabOrder < 0) u->prop.flashTabOrder = 0;
    u->prop.flashEmbedMovie = u->prop.flashEmbedMovie ? 1 : 0;
    u->prop.flashDeviceFont = u->prop.flashDeviceFont ? 1 : 0;
    u->prop.flashPlaying = u->prop.flashPlaying ? 1 : 0;
    ClampText(u->prop.listItems, sizeof(u->prop.listItems));
    ClampText(u->prop.viewColumns, sizeof(u->prop.viewColumns));
    if (u->prop.viewMode < 0) u->prop.viewMode = 0;
    if (u->prop.viewMode > 1) u->prop.viewMode = 1;
    ClampText(u->prop.colorPresets, sizeof(u->prop.colorPresets));
    if (u->prop.imageMode < 0) u->prop.imageMode = 0;
    if (u->prop.imageMode > 3) u->prop.imageMode = 3;
    // 数据绑定
    u->prop.bindAutoColumns = u->prop.bindAutoColumns ? 1 : 0;
    u->prop.bindAutoRefresh = u->prop.bindAutoRefresh ? 1 : 0;
}

static void SetDefaults(CUnit* u, INT kind)
{
    ZeroMemory(&u->prop, sizeof(u->prop));
    u->prop.magic = ELWP_MAGIC;
    u->prop.version = ELWP_BLOB_VERSION;
    u->prop.kind = kind;
    u->prop.enabled = 1;
    u->prop.fontSize = 14;
    u->prop.effect = EF_NONE;
    u->prop.effectColor = RGB(0, 0, 0);
    u->prop.effectAlpha = 102;
    u->prop.effectBlur = 24;
    u->prop.effectDepth = 6;
    u->prop.effectDir = 315;
    u->prop.effectOpacity = 100;
    u->prop.animate = 1;
    u->prop.menuFontSize = 14;
    u->prop.menuBg = RGB(255, 255, 255);
    u->prop.menuFg = RGB(64, 64, 64);
    u->prop.menuRadius = 8;
    u->prop.imageMode = 0;
    u->prop.movable = 1;
    u->prop.btnMin = 1;
    u->prop.btnMax = 1;
    u->prop.btnClose = 1;
    u->prop.dpiScale = 1;
    u->prop.menuOrient = 0;
    u->prop.menuImageMode = 0;
    u->prop.menuOpacity = 100;
    u->prop.menuBlur = 0;
    u->prop.labelFrost = 0;
    u->prop.solidRadius = -1;   // 跟随窗口圆角
    u->prop.labelFrostBlur = 10;
    u->prop.labelTransparent = 0;
    u->prop.fontBold = 0;
    u->prop.fontItalic = 0;
    u->prop.fontUnderline = 0;
    u->prop.textAlign = 1;
    u->prop.textValign = 1;
    CopyGbk(u->prop.fontName, sizeof(u->prop.fontName), "Microsoft YaHei");
    // v6：布局默认值
    CopyGbk(u->prop.gridCols, sizeof(u->prop.gridCols), "1*,1*");
    u->prop.gridRows[0] = 0;
    u->prop.gridGapX = 8;
    u->prop.gridGapY = 8;
    u->prop.stackOrient = 0;
    u->prop.stackSpacing = 8;
    u->prop.stackStretch = 1;
    u->prop.wrapOrient = 1;
    u->prop.wrapGapX = 8;
    u->prop.wrapGapY = 8;
    u->prop.dockEdge = 0;
    u->prop.gridRow = -1;
    u->prop.gridCol = -1;
    u->prop.gridRowSpan = 1;
    u->prop.gridColSpan = 1;
    u->prop.pageIndex = 0;
    CopyGbk(u->prop.menuItems, sizeof(u->prop.menuItems),
            "文件\n  新建\n  打开\n编辑\n  复制\n  粘贴\n帮助\n  关于");
    u->prop.packetEnabled = 1;
    u->prop.packetPort = 0;
    u->prop.proxyEnabled = 0;
    u->prop.proxyListen = 8080;
    CopyGbk(u->prop.proxyHost, sizeof(u->prop.proxyHost), "127.0.0.1");
    u->prop.proxyTargetPort = 80;
    u->prop.webWsCapture = 0;
    u->prop.webWsRules[0] = 0;

    switch (kind)
    {
    case K_WINDOW:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        u->prop.padding = 12;   // 磨砂边宽（仅边框 / 实体区域模式的边框厚度）
        u->prop.hideHost = 1;
        u->prop.winTransparent = 1;
        u->prop.solidTopLine = 1;
        u->prop.effect = EF_SHADOW;
        CopyGbk(u->prop.title, sizeof(u->prop.title), "WPF 窗口");
        break;
    case K_PANEL:
        u->prop.bg = RGB(247, 247, 247);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        u->prop.padding = 12;
        break;
    case K_BUTTON:
        u->prop.bg = RGB(15, 108, 189);
        u->prop.fg = RGB(255, 255, 255);
        u->prop.border = RGB(15, 108, 189);
        u->prop.radius = 6;
        CopyGbk(u->prop.text, sizeof(u->prop.text), "按钮");
        break;
    case K_MENU:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(64, 64, 64);
        u->prop.radius = 8;
        u->prop.menuMode = 0;
        u->prop.ctxTargetFormId = 0;
        u->prop.ctxTargetUnitId = 0;
        break;
    case K_GRID:
    case K_STACK:
    case K_DOCK:
    case K_WRAP:
        u->prop.bg = RGB(247, 247, 247);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        u->prop.padding = 12;
        break;
    case K_CANVAS:
    case K_BORDER:
    case K_SCROLL:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        u->prop.padding = 0;
        break;
    case K_GROUP:
        u->prop.bg = RGB(247, 247, 247);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        u->prop.padding = 12;
        CopyGbk(u->prop.title, sizeof(u->prop.title), "分组框");
        break;
    case K_TABS:
        u->prop.bg = RGB(247, 247, 247);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        u->prop.padding = 0;
        u->prop.tabIndex = 0;
        u->prop.tabHeaderPos = 0;
        u->prop.tabTextVert = 0;
        u->prop.tabHideHeader = 0;
        u->prop.tabHeaderBg = RGB(255, 255, 255);
        u->prop.tabHeaderSel = RGB(255, 255, 255);
        u->prop.tabHeaderFg = RGB(64, 64, 64);
        u->prop.tabPageBg = RGB(255, 255, 255);
        u->prop.tabDefaultColors = 1;
    u->prop.tabHeaderW = 0;
    u->prop.tabHeaderH = 0;
    u->prop.tabHeaderNav = 1;
        CopyGbk(u->prop.tabItems, sizeof(u->prop.tabItems), "标签1\n标签2\n标签3");
        break;
    case K_EXPAND:
        u->prop.bg = RGB(247, 247, 247);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        u->prop.padding = 8;
        u->prop.expanded = 1;
        CopyGbk(u->prop.title, sizeof(u->prop.title), "展开面板");
        break;
    case K_SPLIT:
        u->prop.bg = RGB(224, 224, 224);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 3;
        u->prop.padding = 0;
        break;
    case K_LABEL:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.labelTransparent = 1;
        u->prop.labelBorderless = 1;
        u->prop.labelBorderWidth = 1;
        u->prop.labelFrost = 0;
        u->prop.labelFrostBlur = 10;
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 0;
        u->prop.padding = 0;
        u->prop.fontSize = 14;
        CopyGbk(u->prop.text, sizeof(u->prop.text), "标签");
        break;
    case K_EDIT:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 6;
        u->prop.padding = 6;
        u->prop.fontSize = 14;
        u->prop.textAlign = 0;     // 编辑框默认左对齐
        u->prop.textValign = 1;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.editMultiline = 0;
        u->prop.editReadOnly = 0;
        u->prop.editMaxLength = 0;
        break;
    case K_PASSWORD:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 6;
        u->prop.padding = 6;
        u->prop.fontSize = 14;
        u->prop.textAlign = 0;
        u->prop.textValign = 1;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.editMultiline = 0;
        u->prop.editReadOnly = 0;
        u->prop.editMaxLength = 0;
        CopyGbk(u->prop.passwordChar, sizeof(u->prop.passwordChar), "●");
        break;
    case K_RICHTEXT:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 6;
        u->prop.padding = 6;
        u->prop.fontSize = 14;
        u->prop.textAlign = 0;
        u->prop.textValign = 0;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.editMultiline = 1;
        u->prop.editReadOnly = 0;
        u->prop.editMaxLength = 0;
        break;
    case K_CHECK:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 4;
        u->prop.padding = 2;
        u->prop.fontSize = 14;
        u->prop.textAlign = 0;
        u->prop.labelTransparent = 1;
        u->prop.labelBorderless = 1;
        u->prop.labelBorderWidth = 1;
        u->prop.checkedState = 0;
        CopyGbk(u->prop.text, sizeof(u->prop.text), "复选框");
        break;
    case K_RADIO:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 4;
        u->prop.padding = 2;
        u->prop.fontSize = 14;
        u->prop.textAlign = 0;
        u->prop.labelTransparent = 1;
        u->prop.labelBorderless = 1;
        u->prop.labelBorderWidth = 1;
        u->prop.checkedState = 0;
        CopyGbk(u->prop.text, sizeof(u->prop.text), "单选按钮");
        break;
    case K_TOGGLE:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 6;
        u->prop.padding = 6;
        u->prop.fontSize = 14;
        u->prop.textAlign = 1;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.checkedState = 0;
        u->prop.checkedBg = RGB(30, 111, 184);
        u->prop.checkedFg = RGB(255, 255, 255);
        CopyGbk(u->prop.text, sizeof(u->prop.text), "切换按钮");
        break;
    case K_COMBO:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 6;
        u->prop.padding = 4;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.selectedIndex = 0;
        u->prop.comboEditable = 0;
        CopyGbk(u->prop.text, sizeof(u->prop.text), "");
        CopyGbk(u->prop.comboItems, sizeof(u->prop.comboItems), "选项1\n选项2\n选项3");
        break;
    case K_NUMBER:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 6;
        u->prop.padding = 4;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.numberValue = 0;
        u->prop.numberMin = 0;
        u->prop.numberMax = 100;
        u->prop.numberStep = 1;
        u->prop.numberDecimals = 0;
        break;
    case K_SLIDER:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 6;
        u->prop.padding = 4;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.sliderMin = 0;
        u->prop.sliderMax = 100;
        u->prop.sliderValue = 30;
        u->prop.sliderStep = 1;
        u->prop.sliderOrient = 0;
        u->prop.sliderShowValue = 0;
        break;
    case K_PROGRESS:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(30, 111, 184);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 6;
        u->prop.padding = 4;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.progressMin = 0;
        u->prop.progressMax = 100;
        u->prop.progressValue = 40;
        u->prop.progressOrient = 0;
        u->prop.progressShowText = 0;
        u->prop.progressIndeterminate = 0;
        u->prop.progressSystemStyle = 1;
        u->prop.progressImageMode = 0;
        break;
    case K_LOADING:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(30, 111, 184);
        u->prop.border = RGB(255, 255, 255);
        u->prop.radius = 0;
        u->prop.padding = 0;
        u->prop.fontSize = 14;
        u->prop.labelTransparent = 1;
        u->prop.labelBorderless = 1;
        u->prop.labelBorderWidth = 0;
        u->prop.spinStyle = 0;
        u->prop.spinWidth = 3;
        u->prop.spinRadius = 0;
        u->prop.spinSpeed = 360;
        u->prop.spinAuto = 1;
        u->prop.spinPlaying = 1;
        break;
    case K_LISTBOX:
    case K_TREE:
        u->prop.bg = RGB(255, 255, 255);        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 6;
        u->prop.padding = 4;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.listMulti = 0;
        u->prop.listScroll = 1;
        u->prop.listSelected = 0;
        CopyGbk(u->prop.listItems, sizeof(u->prop.listItems), "项目一\n项目二\n项目三");
        break;
    case K_PAGER:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.fontSize = 14;
        u->prop.pagerMode = 0;
        u->prop.pagerPage = 0;
        u->prop.pagerSize = 20;
        u->prop.pagerTotal = 0;
        u->prop.pagerPages = 0;
        u->prop.bindAutoRefresh = 1;
        break;
    case K_LISTVIEW:
    case K_TABLE:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 6;
        u->prop.padding = 4;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.listMulti = 0;
        u->prop.listScroll = 1;
        u->prop.listSelected = 0;
        u->prop.viewMode = 1;
        u->prop.tableAltBg = RGB(247, 247, 247);
        u->prop.tableEditable = 0;
        u->prop.tableRowNo = 0;
        u->prop.bindAutoColumns = 1;
        u->prop.bindAutoRefresh = 1;
        CopyGbk(u->prop.listItems, sizeof(u->prop.listItems), "名称\t说明\n项目一\t示例\n项目二\t示例");
        CopyGbk(u->prop.viewColumns, sizeof(u->prop.viewColumns), "名称:160,说明:260");
        break;
    case K_IMAGE:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 6;
        u->prop.padding = 0;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.imageMode = 1;
        CopyGbk(u->prop.imageSource, sizeof(u->prop.imageSource), "");
        CopyGbk(u->prop.imageAnim, sizeof(u->prop.imageAnim), "");
        break;
    case K_LINK:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(30, 111, 184);
        u->prop.border = RGB(176, 176, 176);
        u->prop.radius = 0;
        u->prop.padding = 2;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 1;
        u->prop.labelBorderWidth = 0;
        u->prop.fontUnderline = 1;
        u->prop.textAlign = 0;
        u->prop.linkVisited = RGB(128, 64, 160);
        u->prop.linkHover = RGB(20, 80, 150);
        CopyGbk(u->prop.text, sizeof(u->prop.text), "超链接");
        CopyGbk(u->prop.linkUrl, sizeof(u->prop.linkUrl), "https://");
        break;
    case K_TIP:
        u->prop.bg = RGB(255, 251, 224);
        u->prop.fg = RGB(60, 50, 20);
        u->prop.border = RGB(210, 190, 120);
        u->prop.radius = 6;
        u->prop.padding = 8;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.tipAutoHide = 2000;
        u->prop.tipVisible = 0;
        CopyGbk(u->prop.text, sizeof(u->prop.text), "提示");
        break;
    case K_SEPARATOR:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.border = RGB(255, 255, 255);
        u->prop.labelBorderless = 1;
        u->prop.labelBorderWidth = 0;
        u->prop.sepOrient = 0;
        u->prop.sepThickness = 1;
        u->prop.sepColor = RGB(196, 196, 196);
        break;
    case K_DATE:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 6;
        u->prop.padding = 6;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.dateShowWeek = 0;
        u->prop.dateEditable = 1;
        CopyGbk(u->prop.dateText, sizeof(u->prop.dateText), "2026-12-09");
        CopyGbk(u->prop.dateFormat, sizeof(u->prop.dateFormat), "yyyy-MM-dd");
        CopyGbk(u->prop.dateMin, sizeof(u->prop.dateMin), "1900-01-01");
        CopyGbk(u->prop.dateMax, sizeof(u->prop.dateMax), "2100-12-31");
        break;
    case K_CALENDAR:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 6;
        u->prop.padding = 6;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.calShowWeek = 0;
        u->prop.calShowToday = 1;
        u->prop.calMode = 0;
        CopyGbk(u->prop.calDate, sizeof(u->prop.calDate), "2026-12-09");
        CopyGbk(u->prop.calMin, sizeof(u->prop.calMin), "1900-01-01");
        CopyGbk(u->prop.calMax, sizeof(u->prop.calMax), "2100-12-31");
        break;
    case K_COLORPICKER:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(208, 208, 208);
        u->prop.radius = 6;
        u->prop.padding = 6;
        u->prop.fontSize = 14;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.colorValue = RGB(58, 110, 165);
        u->prop.colorAlpha = 255;
        u->prop.colorShowAlpha = 0;
        u->prop.colorPanelMode = 0;
        CopyGbk(u->prop.colorPresets, sizeof(u->prop.colorPresets),
                "#F44336\n#E91E63\n#9C27B0\n#3F51B5\n#2196F3\n#00BCD4\n#009688\n#4CAF50\n"
                "#FFC107\n#FF9800\n#FF5722\n#795548\n#607D8B\n#000000\n#FFFFFF\n#3A6EA5");
        break;
    case K_POPUP:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 8;
        u->prop.padding = 8;
        break;
    case K_STATUS:
        u->prop.bg = RGB(247, 247, 247);
        u->prop.fg = RGB(64, 64, 64);
        u->prop.border = RGB(214, 214, 214);
        u->prop.radius = 0;
        u->prop.padding = 8;
        u->prop.fontSize = 13;
        u->prop.textAlign = 0;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        CopyGbk(u->prop.text, sizeof(u->prop.text), "就绪");
        CopyGbk(u->prop.statusRight, sizeof(u->prop.statusRight), "");
        break;
    case K_NOTIFY:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(214, 214, 214);
        u->prop.radius = 6;
        u->prop.padding = 10;
        u->prop.fontSize = 13;
        u->prop.textAlign = 0;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.notifyType = 0;
        u->prop.notifyClosable = 1;
        u->prop.notifyAutoClose = 0;
        CopyGbk(u->prop.title, sizeof(u->prop.title), "通知");
        CopyGbk(u->prop.text, sizeof(u->prop.text), "这是一条通知");
        CopyGbk(u->prop.notifyIcon, sizeof(u->prop.notifyIcon), "");
        break;
    case K_TRAY:
        u->prop.trayVisible = 1;
        CopyGbk(u->prop.trayIcon, sizeof(u->prop.trayIcon), "");
        CopyGbk(u->prop.trayTip, sizeof(u->prop.trayTip), "托盘图标");
        CopyGbk(u->prop.trayMenu, sizeof(u->prop.trayMenu), "显示\n退出");
        break;
    case K_TOOLBAR:
        u->prop.bg = RGB(247, 247, 247);
        u->prop.fg = RGB(31, 31, 31);
        u->prop.border = RGB(224, 224, 224);
        u->prop.radius = 4;
        u->prop.padding = 4;
        u->prop.fontSize = 13;
        u->prop.labelBorderless = 0;
        u->prop.labelBorderWidth = 1;
        u->prop.toolIconSize = 16;
        u->prop.toolShowText = 1;
        u->prop.toolOrient = 0;
        u->prop.toolSpacing = 4;
        CopyGbk(u->prop.text, sizeof(u->prop.text), "新建\n打开\n-\n设置");
        break;
    case K_SHAPE:
        u->prop.shapeType = 0;
        u->prop.shapeFill = RGB(58, 110, 165);
        u->prop.bg = u->prop.shapeFill;
        u->prop.shapeStroke = RGB(31, 31, 31);
        u->prop.border = u->prop.shapeStroke;
        u->prop.shapeStrokeWidth = 1;
        u->prop.shapeOpacity = 100;
        u->prop.shapeLineDir = 0;
        u->prop.radius = 0;
        u->prop.padding = 0;
        CopyGbk(u->prop.shapePath, sizeof(u->prop.shapePath),
                "M 0,0 L 100,0 L 100,100 L 0,100 Z");
        break;
    case K_MEDIA:
        u->prop.mediaAutoplay = 1;
        u->prop.mediaLoop = 0;
        u->prop.mediaMute = 0;
        u->prop.mediaVolume = 80;
        u->prop.mediaControls = 1;
        u->prop.mediaFrameMode = 0;
        u->prop.mediaStretch = 0;
        u->prop.mediaTransparent = 0;
        u->prop.bg = RGB(0, 0, 0);
        CopyGbk(u->prop.mediaFile, sizeof(u->prop.mediaFile), "");
        break;
    case K_WEB:
        u->prop.webDevTools = 1;
        u->prop.webCapture = 0;
        u->prop.webIntercept = 0;
        u->prop.webRadius = 0;
        CopyGbk(u->prop.webUrl, sizeof(u->prop.webUrl), "");
        CopyGbk(u->prop.webFilter, sizeof(u->prop.webFilter), "*");
        CopyGbk(u->prop.webRedirect, sizeof(u->prop.webRedirect), "");
        CopyGbk(u->prop.webUserData, sizeof(u->prop.webUserData), "");
        CopyGbk(u->prop.webInject, sizeof(u->prop.webInject), "");
        u->prop.bg = RGB(255, 255, 255);
        break;
    case K_DRAW:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.border = RGB(210, 210, 210);
        u->prop.radius = 0;
        u->prop.drawPen = RGB(30, 30, 30);
        u->prop.drawWidth = 3;
        u->prop.drawMode = 0;
        u->prop.drawReadonly = 0;
        u->prop.fg = RGB(120, 120, 120);
        break;
    case K_CHART:
        u->prop.bg = RGB(255, 255, 255);
        u->prop.fg = RGB(70, 70, 70);
        u->prop.border = RGB(220, 220, 220);
        u->prop.radius = 0;
        u->prop.fontSize = 12;
        u->prop.chartType = 0;
        u->prop.chartLegend = 1;
        u->prop.chartValues = 0;
        u->prop.chartGrid = 1;
        u->prop.chartColor1 = RGB(58, 110, 165);
        u->prop.chartColor2 = RGB(230, 126, 34);
        u->prop.chartColor3 = RGB(39, 174, 96);
        CopyGbk(u->prop.chartTitle, sizeof(u->prop.chartTitle), "");
        CopyGbk(u->prop.chartData, sizeof(u->prop.chartData),
                "一月,120\n二月,200\n三月,150\n四月,260");
        break;
    case K_ANIM:
        u->prop.animTarget = 0;
        u->prop.animProp = 0;
        u->prop.animFrom = 0.0;
        u->prop.animTo = 1.0;
        u->prop.animDuration = 300;
        u->prop.animDelay = 0;
        u->prop.animEasing = 3;
        u->prop.animLoop = 0;
        u->prop.animAutoReverse = 0;
        u->prop.animAutoStart = 0;
        u->prop.bg = RGB(245, 245, 245);
        u->prop.border = RGB(200, 200, 200);
        u->prop.fg = RGB(100, 100, 100);
        u->prop.fontSize = 12;
        break;
    case K_TRANS:
        u->prop.transTarget = 0;
        u->prop.transRotate = 0.0;
        u->prop.transScaleX = 1.0;
        u->prop.transScaleY = 1.0;
        u->prop.transTranslateX = 0.0;
        u->prop.transTranslateY = 0.0;
        u->prop.transSkewX = 0.0;
        u->prop.transSkewY = 0.0;
        u->prop.transOriginX = 0.5;
        u->prop.transOriginY = 0.5;
        u->prop.transAutoApply = 1;
        u->prop.bg = RGB(245, 245, 245);
        u->prop.border = RGB(200, 200, 200);
        u->prop.fg = RGB(100, 100, 100);
        u->prop.fontSize = 12;
        break;
    case K_FLASH:
    case K_FLASH_PLAYER:
        u->prop.bg = RGB(0, 0, 0);
        u->prop.border = RGB(60, 60, 60);
        u->prop.fg = RGB(240, 240, 240);
        u->prop.radius = 0;
        u->prop.fontSize = 12;
        u->prop.flashEngine = 0;
        u->prop.flashAutoplay = 1;
        u->prop.flashLoop = 0;
        u->prop.flashScale = 0;
        u->prop.flashControls = 0;
        u->prop.flashMute = 0;
        u->prop.flashFullscreen = 1;
        CopyGbk(u->prop.flashUrl, sizeof(u->prop.flashUrl), "");
        CopyGbk(u->prop.flashRuffleDir, sizeof(u->prop.flashRuffleDir), "");
        CopyGbk(u->prop.flashVars, sizeof(u->prop.flashVars), "");
        CopyGbk(u->prop.flashRedirect, sizeof(u->prop.flashRedirect), "");
        u->prop.flashMenu = 1;
        CopyGbk(u->prop.flashMovieData, sizeof(u->prop.flashMovieData), "");
        u->prop.flashScriptAccess = 0;
        CopyGbk(u->prop.flashSwRemote, sizeof(u->prop.flashSwRemote), "");
        u->prop.flashEmbedMovie = 0;
        u->prop.flashDeviceFont = 0;
        CopyGbk(u->prop.flashBase, sizeof(u->prop.flashBase), "");
        CopyGbk(u->prop.flashSAlign, sizeof(u->prop.flashSAlign), "");
        u->prop.flashWMode = 0;
        u->prop.flashAlignMode = 0;
        u->prop.flashQuality = 2;
        u->prop.flashCurrentFrame = -1;
        u->prop.flashPlaying = 1;
        u->prop.flashTabOrder = 0;
        u->prop.flashBgColor = (COLORREF)-1;
        break;
    }
    ClampProps(u);
}

static INT PropIdForIndex(INT kind, INT idx)
{
    // 回调收到的是“自定义属性”的 0 基索引，固定 8 项由系统处理。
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
        case 6: return P_HIDE_HOST;
        case 7: return P_EFFECT;
        case 8: return P_EFFECT_COLOR;
        case 9: return P_EFFECT_BLUR;
        case 10: return P_EFFECT_DEPTH;
        case 11: return P_EFFECT_DIR;
        case 12: return P_EFFECT_OPACITY;
        case 13: return P_ANIMATE;
        case 14: return P_IMAGE;
        case 15: return P_IMAGE_MODE;
        case 16: return P_MOVABLE;
        case 17: return P_BTN_MIN;
        case 18: return P_BTN_MAX;
        case 19: return P_BTN_CLOSE;
        case 20: return P_DPI_SCALE;
        case 21: return P_MENU_OPACITY;
        case 22: return P_MENU_BLUR;
        case 23: return P_PADDING;
        case 24: return P_FONTSIZE;
        case 25: return P_FONT_NAME;
        case 26: return P_FONT_BOLD;
        case 27: return P_FONT_ITALIC;
        case 28: return P_FONT_UNDERLINE;
        case 29: return P_SOLID_REGION;
        case 30: return P_SOLID_RADIUS;
        case 31: return P_SOLID_TOPLINE;
        case 32: return P_ICON;
        case 33: return P_WIN_TRANSPARENT;
        }
        break;
    case K_PANEL:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        case 4: return P_IMAGE;
        case 5: return P_IMAGE_MODE;
        case 6: return P_MENU_OPACITY;
        case 7: return P_MENU_BLUR;
        case 8: return P_DPI_SCALE;
        case 9: return P_GRID_ROW;
        case 10: return P_GRID_COL;
        case 11: return P_GRID_ROWSPAN;
        case 12: return P_GRID_COLSPAN;
        case 13: return P_DOCK_EDGE;
        case 14: return P_PAGE;
        case 15: return P_FROST_BLUR;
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
        case 6: return P_EFFECT;
        case 7: return P_EFFECT_COLOR;
        case 8: return P_EFFECT_BLUR;
        case 9: return P_EFFECT_DEPTH;
        case 10: return P_EFFECT_DIR;
        case 11: return P_EFFECT_OPACITY;
        case 12: return P_ANIMATE;
        case 13: return P_IMAGE;
        case 14: return P_IMAGE_MODE;
        case 15: return P_MENU_OPACITY;
        case 16: return P_MENU_BLUR;
        case 17: return P_DPI_SCALE;
        case 18: return P_FONT_NAME;
        case 19: return P_FONT_BOLD;
        case 20: return P_FONT_ITALIC;
        case 21: return P_FONT_UNDERLINE;
        case 22: return P_TEXT_ALIGN;
        case 23: return P_TEXT_VALIGN;
        case 24: return P_GRID_ROW;
        case 25: return P_GRID_COL;
        case 26: return P_GRID_ROWSPAN;
        case 27: return P_GRID_COLSPAN;
        case 28: return P_DOCK_EDGE;
        case 29: return P_PAGE;
        case 30: return P_FROST_BLUR;
        }
        break;
    case K_MENU:
        switch (idx)
        {
        case 0: return P_MENU_ITEMS;
        case 1: return P_MENU_FONT;
        case 2: return P_MENU_BG;
        case 3: return P_MENU_FG;
        case 4: return P_MENU_RADIUS;
        case 5: return P_MENU_ORIENT;
        case 6: return P_MENU_IMAGE;
        case 7: return P_MENU_IMAGE_MODE;
        case 8: return P_MENU_OPACITY;
        case 9: return P_MENU_BLUR;
        case 10: return P_MENU_IN_TITLE;
        case 11: return P_DPI_SCALE;
        case 12: return P_MENU_ALIGN;
        case 13: return P_FONT_NAME;
        case 14: return P_FONT_BOLD;
        case 15: return P_FONT_ITALIC;
        case 16: return P_FONT_UNDERLINE;
        case 17: return P_GRID_ROW;
        case 18: return P_GRID_COL;
        case 19: return P_GRID_ROWSPAN;
        case 20: return P_GRID_COLSPAN;
        case 21: return P_DOCK_EDGE;
        case 22: return P_PAGE;
        case 23: return P_FROST_BLUR;
        case 24: return P_MENU_MODE;
        case 25: return P_CONTEXT_TARGET;
        case 26: return P_CONTEXT_TARGET_ID;
        }
        break;
    case K_GRID:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        case 4: return P_MENU_OPACITY;
        case 5: return P_DPI_SCALE;
        case 6: return P_GRID_COLS;
        case 7: return P_GRID_ROWS;
        case 8: return P_GRID_GAP_X;
        case 9: return P_GRID_GAP_Y;
        case 10: return P_GRID_ROW;
        case 11: return P_GRID_COL;
        case 12: return P_GRID_ROWSPAN;
        case 13: return P_GRID_COLSPAN;
        case 14: return P_DOCK_EDGE;
        case 15: return P_PAGE;
        case 16: return P_LABEL_FROST;
        case 17: return P_FROST_BLUR;
        }
        break;
    case K_STACK:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        case 4: return P_MENU_OPACITY;
        case 5: return P_DPI_SCALE;
        case 6: return P_STACK_ORIENT;
        case 7: return P_STACK_SPACING;
        case 8: return P_STACK_STRETCH;
        case 9: return P_GRID_ROW;
        case 10: return P_GRID_COL;
        case 11: return P_GRID_ROWSPAN;
        case 12: return P_GRID_COLSPAN;
        case 13: return P_DOCK_EDGE;
        case 14: return P_PAGE;
        case 15: return P_LABEL_FROST;
        case 16: return P_FROST_BLUR;
        }
        break;
    case K_DOCK:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        case 4: return P_MENU_OPACITY;
        case 5: return P_DPI_SCALE;
        case 6: return P_GRID_ROW;
        case 7: return P_GRID_COL;
        case 8: return P_GRID_ROWSPAN;
        case 9: return P_GRID_COLSPAN;
        case 10: return P_DOCK_EDGE;
        case 11: return P_PAGE;
        case 12: return P_LABEL_FROST;
        case 13: return P_FROST_BLUR;
        }
        break;
    case K_WRAP:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        case 4: return P_MENU_OPACITY;
        case 5: return P_DPI_SCALE;
        case 6: return P_WRAP_ORIENT;
        case 7: return P_WRAP_GAP_X;
        case 8: return P_WRAP_GAP_Y;
        case 9: return P_GRID_ROW;
        case 10: return P_GRID_COL;
        case 11: return P_GRID_ROWSPAN;
        case 12: return P_GRID_COLSPAN;
        case 13: return P_DOCK_EDGE;
        case 14: return P_PAGE;
        case 15: return P_LABEL_FROST;
        case 16: return P_FROST_BLUR;
        }
        break;
    case K_CANVAS:
    case K_BORDER:
    case K_SCROLL:
    case K_SPLIT:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        case 4: return P_MENU_OPACITY;
        case 5: return P_DPI_SCALE;
        case 6: return P_GRID_ROW;
        case 7: return P_GRID_COL;
        case 8: return P_GRID_ROWSPAN;
        case 9: return P_GRID_COLSPAN;
        case 10: return P_DOCK_EDGE;
        case 11: return P_PAGE;
        case 12: return P_LABEL_FROST;
        case 13: return P_FROST_BLUR;
        }
        break;
    case K_LABEL:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_FONT_NAME;
        case 2: return P_FONTSIZE;
        case 3: return P_FONT_BOLD;
        case 4: return P_FONT_ITALIC;
        case 5: return P_FONT_UNDERLINE;
        case 6: return P_TEXT_ALIGN;
        case 7: return P_TEXT_VALIGN;
        case 8: return P_BG;
        case 9: return P_BORDER;
        case 10: return P_RADIUS;
        case 11: return P_PADDING;
        case 12: return P_MENU_OPACITY;
        case 13: return P_DPI_SCALE;
        case 14: return P_TRANSPARENT_BG;
        case 15: return P_LABEL_BORDERLESS;
        case 16: return P_BORDER_WIDTH;
        case 17: return P_IMAGE;
        case 18: return P_IMAGE_MODE;
        case 19: return P_LABEL_FROST;
        case 20: return P_FROST_BLUR;
        case 21: return P_EFFECT;
        case 22: return P_EFFECT_COLOR;
        case 23: return P_EFFECT_BLUR;
        case 24: return P_EFFECT_DEPTH;
        case 25: return P_EFFECT_DIR;
        case 26: return P_EFFECT_OPACITY;
        case 27: return P_GRID_ROW;
        case 28: return P_GRID_COL;
        case 29: return P_GRID_ROWSPAN;
        case 30: return P_GRID_COLSPAN;
        case 31: return P_DOCK_EDGE;
        case 32: return P_PAGE;
        }
        break;
    case K_EDIT:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_EDIT_HINT;
        case 2: return P_FONT_NAME;
        case 3: return P_FONTSIZE;
        case 4: return P_FONT_BOLD;
        case 5: return P_FONT_ITALIC;
        case 6: return P_FONT_UNDERLINE;
        case 7: return P_TEXT_ALIGN;
        case 8: return P_TEXT_VALIGN;
        case 9: return P_EDIT_MULTILINE;
        case 10: return P_EDIT_READONLY;
        case 11: return P_EDIT_MAXLEN;
        case 12: return P_BG;
        case 13: return P_BORDER;
        case 14: return P_RADIUS;
        case 15: return P_PADDING;
        case 16: return P_MENU_OPACITY;
        case 17: return P_DPI_SCALE;
        case 18: return P_LABEL_BORDERLESS;
        case 19: return P_BORDER_WIDTH;
        case 20: return P_EFFECT;
        case 21: return P_EFFECT_COLOR;
        case 22: return P_EFFECT_BLUR;
        case 23: return P_EFFECT_DEPTH;
        case 24: return P_EFFECT_DIR;
        case 25: return P_EFFECT_OPACITY;
        case 26: return P_GRID_ROW;
        case 27: return P_GRID_COL;
        case 28: return P_GRID_ROWSPAN;
        case 29: return P_GRID_COLSPAN;
        case 30: return P_DOCK_EDGE;
        case 31: return P_PAGE;
        case 32: return P_TRANSPARENT_BG;
        case 33: return P_LABEL_FROST;
        case 34: return P_FROST_BLUR;
        }
        break;
    case K_PASSWORD:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_EDIT_HINT;
        case 2: return P_FONT_NAME;
        case 3: return P_FONTSIZE;
        case 4: return P_FONT_BOLD;
        case 5: return P_FONT_ITALIC;
        case 6: return P_PWD_CHAR;
        case 7: return P_EDIT_READONLY;
        case 8: return P_EDIT_MAXLEN;
        case 9: return P_BG;
        case 10: return P_BORDER;
        case 11: return P_RADIUS;
        case 12: return P_PADDING;
        case 13: return P_MENU_OPACITY;
        case 14: return P_DPI_SCALE;
        case 15: return P_LABEL_BORDERLESS;
        case 16: return P_BORDER_WIDTH;
        case 17: return P_EFFECT;
        case 18: return P_EFFECT_COLOR;
        case 19: return P_EFFECT_BLUR;
        case 20: return P_EFFECT_DEPTH;
        case 21: return P_EFFECT_DIR;
        case 22: return P_EFFECT_OPACITY;
        case 23: return P_GRID_ROW;
        case 24: return P_GRID_COL;
        case 25: return P_GRID_ROWSPAN;
        case 26: return P_GRID_COLSPAN;
        case 27: return P_DOCK_EDGE;
        case 28: return P_PAGE;
        case 29: return P_TRANSPARENT_BG;
        case 30: return P_LABEL_FROST;
        case 31: return P_FROST_BLUR;
        }
        break;
    case K_RICHTEXT:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_EDIT_HINT;
        case 2: return P_FONT_NAME;
        case 3: return P_FONTSIZE;
        case 4: return P_FONT_BOLD;
        case 5: return P_FONT_ITALIC;
        case 6: return P_FONT_UNDERLINE;
        case 7: return P_TEXT_ALIGN;
        case 8: return P_TEXT_VALIGN;
        case 9: return P_EDIT_READONLY;
        case 10: return P_BG;
        case 11: return P_BORDER;
        case 12: return P_RADIUS;
        case 13: return P_PADDING;
        case 14: return P_MENU_OPACITY;
        case 15: return P_DPI_SCALE;
        case 16: return P_LABEL_BORDERLESS;
        case 17: return P_BORDER_WIDTH;
        case 18: return P_EFFECT;
        case 19: return P_EFFECT_COLOR;
        case 20: return P_EFFECT_BLUR;
        case 21: return P_EFFECT_DEPTH;
        case 22: return P_EFFECT_DIR;
        case 23: return P_EFFECT_OPACITY;
        case 24: return P_GRID_ROW;
        case 25: return P_GRID_COL;
        case 26: return P_GRID_ROWSPAN;
        case 27: return P_GRID_COLSPAN;
        case 28: return P_DOCK_EDGE;
        case 29: return P_PAGE;
        case 30: return P_TRANSPARENT_BG;
        case 31: return P_LABEL_FROST;
        case 32: return P_FROST_BLUR;
        }
        break;
    case K_CHECK:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_CHECKED;
        case 2: return P_FONT_NAME;
        case 3: return P_FONTSIZE;
        case 4: return P_FONT_BOLD;
        case 5: return P_FONT_ITALIC;
        case 6: return P_FONT_UNDERLINE;
        case 7: return P_TEXT_ALIGN;
        case 8: return P_FG;
        case 9: return P_ENABLED;
        case 10: return P_BG;
        case 11: return P_BORDER;
        case 12: return P_RADIUS;
        case 13: return P_PADDING;
        case 14: return P_MENU_OPACITY;
        case 15: return P_DPI_SCALE;
        case 16: return P_LABEL_BORDERLESS;
        case 17: return P_BORDER_WIDTH;
        case 18: return P_EFFECT;
        case 19: return P_EFFECT_COLOR;
        case 20: return P_EFFECT_BLUR;
        case 21: return P_EFFECT_DEPTH;
        case 22: return P_EFFECT_DIR;
        case 23: return P_EFFECT_OPACITY;
        case 24: return P_GRID_ROW;
        case 25: return P_GRID_COL;
        case 26: return P_GRID_ROWSPAN;
        case 27: return P_GRID_COLSPAN;
        case 28: return P_DOCK_EDGE;
        case 29: return P_PAGE;
        case 30: return P_TRANSPARENT_BG;
        case 31: return P_LABEL_FROST;
        case 32: return P_FROST_BLUR;
        }
        break;
    case K_RADIO:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_CHECKED;
        case 2: return P_RADIO_GROUP;
        case 3: return P_FONT_NAME;
        case 4: return P_FONTSIZE;
        case 5: return P_FONT_BOLD;
        case 6: return P_FONT_ITALIC;
        case 7: return P_FONT_UNDERLINE;
        case 8: return P_TEXT_ALIGN;
        case 9: return P_FG;
        case 10: return P_ENABLED;
        case 11: return P_BG;
        case 12: return P_BORDER;
        case 13: return P_RADIUS;
        case 14: return P_PADDING;
        case 15: return P_MENU_OPACITY;
        case 16: return P_DPI_SCALE;
        case 17: return P_LABEL_BORDERLESS;
        case 18: return P_BORDER_WIDTH;
        case 19: return P_EFFECT;
        case 20: return P_EFFECT_COLOR;
        case 21: return P_EFFECT_BLUR;
        case 22: return P_EFFECT_DEPTH;
        case 23: return P_EFFECT_DIR;
        case 24: return P_EFFECT_OPACITY;
        case 25: return P_GRID_ROW;
        case 26: return P_GRID_COL;
        case 27: return P_GRID_ROWSPAN;
        case 28: return P_GRID_COLSPAN;
        case 29: return P_DOCK_EDGE;
        case 30: return P_PAGE;
        case 31: return P_TRANSPARENT_BG;
        case 32: return P_LABEL_FROST;
        case 33: return P_FROST_BLUR;
        }
        break;
    case K_TOGGLE:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_CHECKED;
        case 2: return P_FONT_NAME;
        case 3: return P_FONTSIZE;
        case 4: return P_FONT_BOLD;
        case 5: return P_FONT_ITALIC;
        case 6: return P_FONT_UNDERLINE;
        case 7: return P_TEXT_ALIGN;
        case 8: return P_FG;
        case 9: return P_CHECKED_FG;
        case 10: return P_BG;
        case 11: return P_BORDER;
        case 12: return P_RADIUS;
        case 13: return P_PADDING;
        case 14: return P_MENU_OPACITY;
        case 15: return P_DPI_SCALE;
        case 16: return P_CHECKED_BG;
        case 17: return P_LABEL_BORDERLESS;
        case 18: return P_BORDER_WIDTH;
        case 19: return P_EFFECT;
        case 20: return P_EFFECT_COLOR;
        case 21: return P_EFFECT_BLUR;
        case 22: return P_EFFECT_DEPTH;
        case 23: return P_EFFECT_DIR;
        case 24: return P_EFFECT_OPACITY;
        case 25: return P_GRID_ROW;
        case 26: return P_GRID_COL;
        case 27: return P_GRID_ROWSPAN;
        case 28: return P_GRID_COLSPAN;
        case 29: return P_DOCK_EDGE;
        case 30: return P_PAGE;
        case 31: return P_TRANSPARENT_BG;
        case 32: return P_LABEL_FROST;
        case 33: return P_FROST_BLUR;
        }
        break;
    case K_COMBO:
        switch (idx)
        {
        case 0: return P_COMBO_ITEMS;
        case 1: return P_SEL_INDEX;
        case 2: return P_EDITABLE;
        case 3: return P_TEXT;
        case 4: return P_FONT_NAME;
        case 5: return P_FONTSIZE;
        case 6: return P_FONT_BOLD;
        case 7: return P_FONT_ITALIC;
        case 8: return P_FONT_UNDERLINE;
        case 9: return P_TEXT_ALIGN;
        case 10: return P_FG;
        case 11: return P_BG;
        case 12: return P_BORDER;
        case 13: return P_RADIUS;
        case 14: return P_PADDING;
        case 15: return P_MENU_OPACITY;
        case 16: return P_DPI_SCALE;
        case 17: return P_LABEL_BORDERLESS;
        case 18: return P_BORDER_WIDTH;
        case 19: return P_EFFECT;
        case 20: return P_EFFECT_COLOR;
        case 21: return P_EFFECT_BLUR;
        case 22: return P_EFFECT_DEPTH;
        case 23: return P_EFFECT_DIR;
        case 24: return P_EFFECT_OPACITY;
        case 25: return P_GRID_ROW;
        case 26: return P_GRID_COL;
        case 27: return P_GRID_ROWSPAN;
        case 28: return P_GRID_COLSPAN;
        case 29: return P_DOCK_EDGE;
        case 30: return P_PAGE;
        case 31: return P_TRANSPARENT_BG;
        case 32: return P_LABEL_FROST;
        case 33: return P_FROST_BLUR;
        }
        break;
    case K_NUMBER:
        switch (idx)
        {
        case 0: return P_NUMBER_VALUE;
        case 1: return P_NUMBER_MIN;
        case 2: return P_NUMBER_MAX;
        case 3: return P_NUMBER_STEP;
        case 4: return P_NUMBER_DECIMALS;
        case 5: return P_FONT_NAME;
        case 6: return P_FONTSIZE;
        case 7: return P_FONT_BOLD;
        case 8: return P_FONT_ITALIC;
        case 9: return P_FONT_UNDERLINE;
        case 10: return P_TEXT_ALIGN;
        case 11: return P_FG;
        case 12: return P_BG;
        case 13: return P_BORDER;
        case 14: return P_RADIUS;
        case 15: return P_PADDING;
        case 16: return P_MENU_OPACITY;
        case 17: return P_DPI_SCALE;
        case 18: return P_LABEL_BORDERLESS;
        case 19: return P_BORDER_WIDTH;
        case 20: return P_EFFECT;
        case 21: return P_EFFECT_COLOR;
        case 22: return P_EFFECT_BLUR;
        case 23: return P_EFFECT_DEPTH;
        case 24: return P_EFFECT_DIR;
        case 25: return P_EFFECT_OPACITY;
        case 26: return P_GRID_ROW;
        case 27: return P_GRID_COL;
        case 28: return P_GRID_ROWSPAN;
        case 29: return P_GRID_COLSPAN;
        case 30: return P_DOCK_EDGE;
        case 31: return P_PAGE;
        case 32: return P_TRANSPARENT_BG;
        case 33: return P_LABEL_FROST;
        case 34: return P_FROST_BLUR;
        }
        break;
    case K_SLIDER:
        switch (idx)
        {
        case 0: return P_SLIDER_MIN;
        case 1: return P_SLIDER_MAX;
        case 2: return P_SLIDER_VALUE;
        case 3: return P_SLIDER_STEP;
        case 4: return P_SLIDER_ORIENT;
        case 5: return P_SLIDER_SHOWVALUE;
        case 6: return P_FONT_NAME;
        case 7: return P_FONTSIZE;
        case 8: return P_FONT_BOLD;
        case 9: return P_FONT_ITALIC;
        case 10: return P_FONT_UNDERLINE;
        case 11: return P_TEXT_ALIGN;
        case 12: return P_FG;
        case 13: return P_BG;
        case 14: return P_BORDER;
        case 15: return P_RADIUS;
        case 16: return P_PADDING;
        case 17: return P_MENU_OPACITY;
        case 18: return P_DPI_SCALE;
        case 19: return P_LABEL_BORDERLESS;
        case 20: return P_BORDER_WIDTH;
        case 21: return P_EFFECT;
        case 22: return P_EFFECT_COLOR;
        case 23: return P_EFFECT_BLUR;
        case 24: return P_EFFECT_DEPTH;
        case 25: return P_EFFECT_DIR;
        case 26: return P_EFFECT_OPACITY;
        case 27: return P_GRID_ROW;
        case 28: return P_GRID_COL;
        case 29: return P_GRID_ROWSPAN;
        case 30: return P_GRID_COLSPAN;
        case 31: return P_DOCK_EDGE;
        case 32: return P_PAGE;
        case 33: return P_TRANSPARENT_BG;
        case 34: return P_LABEL_FROST;
        case 35: return P_FROST_BLUR;
        }
        break;
    case K_PROGRESS:
        switch (idx)
        {
        case 0: return P_PROGRESS_MIN;
        case 1: return P_PROGRESS_MAX;
        case 2: return P_PROGRESS_VALUE;
        case 3: return P_PROGRESS_ORIENT;
        case 4: return P_PROGRESS_SHOWTEXT;
        case 5: return P_PROGRESS_INDETERMINATE;
        case 6: return P_PROGRESS_SYSTEMSTYLE;
        case 7: return P_PROGRESS_BGIMAGE;
        case 8: return P_PROGRESS_FILLIMAGE;
        case 9: return P_PROGRESS_THUMBIMAGE;
        case 10: return P_PROGRESS_IMAGEMODE;
        case 11: return P_FONT_NAME;
        case 12: return P_FONTSIZE;
        case 13: return P_FONT_BOLD;
        case 14: return P_FONT_ITALIC;
        case 15: return P_FONT_UNDERLINE;
        case 16: return P_TEXT_ALIGN;
        case 17: return P_FG;
        case 18: return P_BG;
        case 19: return P_BORDER;
        case 20: return P_RADIUS;
        case 21: return P_PADDING;
        case 22: return P_MENU_OPACITY;
        case 23: return P_DPI_SCALE;
        case 24: return P_LABEL_BORDERLESS;
        case 25: return P_BORDER_WIDTH;
        case 26: return P_EFFECT;
        case 27: return P_EFFECT_COLOR;
        case 28: return P_EFFECT_BLUR;
        case 29: return P_EFFECT_DEPTH;
        case 30: return P_EFFECT_DIR;
        case 31: return P_EFFECT_OPACITY;
        case 32: return P_GRID_ROW;
        case 33: return P_GRID_COL;
        case 34: return P_GRID_ROWSPAN;
        case 35: return P_GRID_COLSPAN;
        case 36: return P_DOCK_EDGE;
        case 37: return P_PAGE;
        case 38: return P_TRANSPARENT_BG;
        case 39: return P_LABEL_FROST;
        case 40: return P_FROST_BLUR;
        }
        break;
    case K_IMAGE:
        switch (idx)
        {
        case 0: return P_IMAGE_SOURCE;
        case 1: return P_IMAGE_MODE;
        case 2: return P_BG;
        case 3: return P_BORDER;
        case 4: return P_RADIUS;
        case 5: return P_PADDING;
        case 6: return P_MENU_OPACITY;
        case 7: return P_DPI_SCALE;
        case 8: return P_LABEL_BORDERLESS;
        case 9: return P_BORDER_WIDTH;
        case 10: return P_EFFECT;
        case 11: return P_EFFECT_COLOR;
        case 12: return P_EFFECT_BLUR;
        case 13: return P_EFFECT_DEPTH;
        case 14: return P_EFFECT_DIR;
        case 15: return P_EFFECT_OPACITY;
        case 16: return P_GRID_ROW;
        case 17: return P_GRID_COL;
        case 18: return P_GRID_ROWSPAN;
        case 19: return P_GRID_COLSPAN;
        case 20: return P_DOCK_EDGE;
        case 21: return P_PAGE;
        case 22: return P_TRANSPARENT_BG;
        case 23: return P_LABEL_FROST;
        case 24: return P_FROST_BLUR;
        case 25: return P_IMAGE_ANIM;
        }
        break;
    case K_LINK:
        switch (idx)
        {
        case 0: return P_LINK_TEXT;
        case 1: return P_LINK_URL;
        case 2: return P_FONT_NAME;
        case 3: return P_FONTSIZE;
        case 4: return P_FONT_BOLD;
        case 5: return P_FONT_ITALIC;
        case 6: return P_FONT_UNDERLINE;
        case 7: return P_TEXT_ALIGN;
        case 8: return P_FG;
        case 9: return P_LINK_VISITED;
        case 10: return P_LINK_HOVER;
        case 11: return P_BG;
        case 12: return P_BORDER;
        case 13: return P_RADIUS;
        case 14: return P_PADDING;
        case 15: return P_MENU_OPACITY;
        case 16: return P_DPI_SCALE;
        case 17: return P_LABEL_BORDERLESS;
        case 18: return P_BORDER_WIDTH;
        case 19: return P_EFFECT;
        case 20: return P_EFFECT_COLOR;
        case 21: return P_EFFECT_BLUR;
        case 22: return P_EFFECT_DEPTH;
        case 23: return P_EFFECT_DIR;
        case 24: return P_EFFECT_OPACITY;
        case 25: return P_GRID_ROW;
        case 26: return P_GRID_COL;
        case 27: return P_GRID_ROWSPAN;
        case 28: return P_GRID_COLSPAN;
        case 29: return P_DOCK_EDGE;
        case 30: return P_PAGE;
        case 31: return P_TRANSPARENT_BG;
        case 32: return P_LABEL_FROST;
        case 33: return P_FROST_BLUR;
        }
        break;
    case K_TIP:
        switch (idx)
        {
        case 0: return P_TIP_TEXT;
        case 1: return P_TIP_AUTOHIDE;
        case 2: return P_FONT_NAME;
        case 3: return P_FONTSIZE;
        case 4: return P_FONT_BOLD;
        case 5: return P_FONT_ITALIC;
        case 6: return P_FONT_UNDERLINE;
        case 7: return P_TEXT_ALIGN;
        case 8: return P_FG;
        case 9: return P_BG;
        case 10: return P_BORDER;
        case 11: return P_RADIUS;
        case 12: return P_PADDING;
        case 13: return P_MENU_OPACITY;
        case 14: return P_DPI_SCALE;
        case 15: return P_LABEL_BORDERLESS;
        case 16: return P_BORDER_WIDTH;
        case 17: return P_EFFECT;
        case 18: return P_EFFECT_COLOR;
        case 19: return P_EFFECT_BLUR;
        case 20: return P_EFFECT_DEPTH;
        case 21: return P_EFFECT_DIR;
        case 22: return P_EFFECT_OPACITY;
        case 23: return P_GRID_ROW;
        case 24: return P_GRID_COL;
        case 25: return P_GRID_ROWSPAN;
        case 26: return P_GRID_COLSPAN;
        case 27: return P_DOCK_EDGE;
        case 28: return P_PAGE;
        case 29: return P_TRANSPARENT_BG;
        case 30: return P_LABEL_FROST;
        case 31: return P_FROST_BLUR;
        }
        break;
    case K_SEPARATOR:
        switch (idx)
        {
        case 0: return P_SEP_ORIENT;
        case 1: return P_SEP_THICKNESS;
        case 2: return P_SEP_COLOR;
        case 3: return P_BG;
        case 4: return P_BORDER;
        case 5: return P_RADIUS;
        case 6: return P_PADDING;
        case 7: return P_MENU_OPACITY;
        case 8: return P_DPI_SCALE;
        case 9: return P_GRID_ROW;
        case 10: return P_GRID_COL;
        case 11: return P_GRID_ROWSPAN;
        case 12: return P_GRID_COLSPAN;
        case 13: return P_DOCK_EDGE;
        case 14: return P_PAGE;
        }
        break;
    case K_DATE:
        switch (idx)
        {
        case 0: return P_DATE_TEXT;
        case 1: return P_DATE_FORMAT;
        case 2: return P_DATE_MIN;
        case 3: return P_DATE_MAX;
        case 4: return P_DATE_SHOWWEEK;
        case 5: return P_DATE_EDITABLE;
        case 6: return P_BG;
        case 7: return P_BORDER;
        case 8: return P_RADIUS;
        case 9: return P_PADDING;
        case 10: return P_MENU_OPACITY;
        case 11: return P_DPI_SCALE;
        case 12: return P_GRID_ROW;
        case 13: return P_GRID_COL;
        case 14: return P_GRID_ROWSPAN;
        case 15: return P_GRID_COLSPAN;
        case 16: return P_DOCK_EDGE;
        case 17: return P_PAGE;
        case 18: return P_LABEL_FROST;
        case 19: return P_FROST_BLUR;
        }
        break;
    case K_CALENDAR:
        switch (idx)
        {
        case 0: return P_CAL_DATE;
        case 1: return P_CAL_MIN;
        case 2: return P_CAL_MAX;
        case 3: return P_CAL_SHOWWEEK;
        case 4: return P_CAL_SHOWTODAY;
        case 5: return P_CAL_MODE;
        case 6: return P_BG;
        case 7: return P_BORDER;
        case 8: return P_RADIUS;
        case 9: return P_PADDING;
        case 10: return P_MENU_OPACITY;
        case 11: return P_DPI_SCALE;
        case 12: return P_GRID_ROW;
        case 13: return P_GRID_COL;
        case 14: return P_GRID_ROWSPAN;
        case 15: return P_GRID_COLSPAN;
        case 16: return P_DOCK_EDGE;
        case 17: return P_PAGE;
        case 18: return P_LABEL_FROST;
        case 19: return P_FROST_BLUR;
        }
        break;
    case K_COLORPICKER:
        switch (idx)
        {
        case 0: return P_COLOR_VALUE;
        case 1: return P_COLOR_ALPHA;
        case 2: return P_COLOR_SHOWALPHA;
        case 3: return P_COLOR_PRESETS;
        case 4: return P_FONTSIZE;
        case 5: return P_BG;
        case 6: return P_BORDER;
        case 7: return P_RADIUS;
        case 8: return P_PADDING;
        case 9: return P_MENU_OPACITY;
        case 10: return P_DPI_SCALE;
        case 11: return P_GRID_ROW;
        case 12: return P_GRID_COL;
        case 13: return P_GRID_ROWSPAN;
        case 14: return P_GRID_COLSPAN;
        case 15: return P_DOCK_EDGE;
        case 16: return P_PAGE;
        case 17: return P_LABEL_FROST;
        case 18: return P_FROST_BLUR;
        case 19: return P_COLOR_PANEL;
        }
        break;
    case K_LOADING:
        switch (idx)
        {
        case 0: return P_SPIN_STYLE;
        case 1: return P_SPIN_WIDTH;
        case 2: return P_SPIN_RADIUS;
        case 3: return P_SPIN_SPEED;
        case 4: return P_SPIN_AUTO;
        case 5: return P_FG;
        case 6: return P_BG;
        case 7: return P_BORDER;
        case 8: return P_RADIUS;
        case 9: return P_PADDING;
        case 10: return P_MENU_OPACITY;
        case 11: return P_DPI_SCALE;
        case 12: return P_GRID_ROW;
        case 13: return P_GRID_COL;
        case 14: return P_GRID_ROWSPAN;
        case 15: return P_GRID_COLSPAN;
        case 16: return P_DOCK_EDGE;
        case 17: return P_PAGE;
        case 18: return P_TRANSPARENT_BG;
        case 19: return P_LABEL_FROST;
        case 20: return P_FROST_BLUR;
        }
        break;
    case K_LISTBOX:
    case K_TREE:
        switch (idx)
        {
        case 0: return P_LIST_ITEMS;
        case 1: return P_LIST_SELECTED;
        case 2: return P_LIST_MULTI;
        case 3: return P_LIST_SCROLL;
        case 4: return P_FONT_NAME;
        case 5: return P_FONTSIZE;
        case 6: return P_FONT_BOLD;
        case 7: return P_FONT_ITALIC;
        case 8: return P_FONT_UNDERLINE;
        case 9: return P_TEXT_ALIGN;
        case 10: return P_FG;
        case 11: return P_BG;
        case 12: return P_BORDER;
        case 13: return P_RADIUS;
        case 14: return P_PADDING;
        case 15: return P_MENU_OPACITY;
        case 16: return P_DPI_SCALE;
        case 17: return P_LABEL_BORDERLESS;
        case 18: return P_BORDER_WIDTH;
        case 19: return P_EFFECT;
        case 20: return P_EFFECT_COLOR;
        case 21: return P_EFFECT_BLUR;
        case 22: return P_EFFECT_DEPTH;
        case 23: return P_EFFECT_DIR;
        case 24: return P_EFFECT_OPACITY;
        case 25: return P_GRID_ROW;
        case 26: return P_GRID_COL;
        case 27: return P_GRID_ROWSPAN;
        case 28: return P_GRID_COLSPAN;
        case 29: return P_DOCK_EDGE;
        case 30: return P_PAGE;
        case 31: return P_TRANSPARENT_BG;
        case 32: return P_LABEL_FROST;
        case 33: return P_FROST_BLUR;
        }
        break;
    case K_LISTVIEW:
    case K_TABLE:
        switch (idx)        {
        case 0: return P_LIST_ITEMS;
        case 1: return P_VIEW_COLUMNS;
        case 2: return P_LIST_SELECTED;
        case 3: return P_LIST_MULTI;
        case 4: return P_LIST_SCROLL;
        case 5: return P_VIEW_MODE;
        case 6: return P_FONT_NAME;
        case 7: return P_FONTSIZE;
        case 8: return P_FONT_BOLD;
        case 9: return P_FONT_ITALIC;
        case 10: return P_FONT_UNDERLINE;
        case 11: return P_FG;
        case 12: return P_BG;
        case 13: return P_BORDER;
        case 14: return P_RADIUS;
        case 15: return P_PADDING;
        case 16: return P_MENU_OPACITY;
        case 17: return P_DPI_SCALE;
        case 18: return P_LABEL_BORDERLESS;
        case 19: return P_BORDER_WIDTH;
        case 20: return P_EFFECT;
        case 21: return P_EFFECT_COLOR;
        case 22: return P_EFFECT_BLUR;
        case 23: return P_EFFECT_DEPTH;
        case 24: return P_EFFECT_DIR;
        case 25: return P_EFFECT_OPACITY;
        case 26: return P_GRID_ROW;
        case 27: return P_GRID_COL;
        case 28: return P_GRID_ROWSPAN;
        case 29: return P_GRID_COLSPAN;
        case 30: return P_DOCK_EDGE;
        case 31: return P_PAGE;
        case 32: return P_TRANSPARENT_BG;
        case 33: return P_LABEL_FROST;
        case 34: return P_FROST_BLUR;
        case 35: return P_TABLE_ALT_BG;
        case 36: return P_TABLE_EDITABLE;
        case 37: return P_TABLE_ROWNO;
        case 38: return P_BIND_SOURCE;
        case 39: return P_BIND_SOURCE_ID;
        case 40: return P_BIND_AUTO_COLUMNS;
        case 41: return P_BIND_AUTO_REFRESH;
        case 42: return P_BIND_PAGER;
        case 43: return P_BIND_PAGER_ID;
        }
        break;
    case K_PAGER:
        switch (idx)
        {
        case 0: return P_PAGER_MODE;
        case 1: return P_PAGER_PAGE;
        case 2: return P_PAGER_SIZE;
        case 3: return P_PAGER_TOTAL;
        case 4: return P_PAGER_PAGES;
        case 5: return P_FONT_NAME;
        case 6: return P_FONTSIZE;
        case 7: return P_FG;
        case 8: return P_BG;
        case 9: return P_BIND_SOURCE;
        case 10: return P_BIND_SOURCE_ID;
        case 11: return P_BIND_AUTO_REFRESH;
        }
        break;
    case K_DATASET:
        switch (idx)
        {
        case 0: return P_LIST_ITEMS;
        case 1: return P_VIEW_COLUMNS;
        }
        break;
    case K_STATUS:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_STATUS_RIGHT;
        case 2: return P_FONT_NAME;
        case 3: return P_FONTSIZE;
        case 4: return P_FONT_BOLD;
        case 5: return P_FONT_ITALIC;
        case 6: return P_FONT_UNDERLINE;
        case 7: return P_TEXT_ALIGN;
        case 8: return P_FG;
        case 9: return P_BG;
        case 10: return P_BORDER;
        case 11: return P_RADIUS;
        case 12: return P_PADDING;
        case 13: return P_MENU_OPACITY;
        case 14: return P_DPI_SCALE;
        case 15: return P_LABEL_BORDERLESS;
        case 16: return P_BORDER_WIDTH;
        case 17: return P_TRANSPARENT_BG;
        case 18: return P_LABEL_FROST;
        case 19: return P_FROST_BLUR;
        case 20: return P_GRID_ROW;
        case 21: return P_GRID_COL;
        case 22: return P_GRID_ROWSPAN;
        case 23: return P_GRID_COLSPAN;
        case 24: return P_DOCK_EDGE;
        case 25: return P_PAGE;
        }
        break;
    case K_NOTIFY:
        switch (idx)
        {
        case 0: return P_TITLE;
        case 1: return P_TEXT;
        case 2: return P_NOTIFY_TYPE;
        case 3: return P_NOTIFY_ICON;
        case 4: return P_NOTIFY_CLOSABLE;
        case 5: return P_NOTIFY_AUTOCLOSE;
        case 6: return P_FONT_NAME;
        case 7: return P_FONTSIZE;
        case 8: return P_FONT_BOLD;
        case 9: return P_FONT_ITALIC;
        case 10: return P_FONT_UNDERLINE;
        case 11: return P_TEXT_ALIGN;
        case 12: return P_FG;
        case 13: return P_BG;
        case 14: return P_BORDER;
        case 15: return P_RADIUS;
        case 16: return P_PADDING;
        case 17: return P_MENU_OPACITY;
        case 18: return P_DPI_SCALE;
        case 19: return P_LABEL_BORDERLESS;
        case 20: return P_BORDER_WIDTH;
        case 21: return P_TRANSPARENT_BG;
        case 22: return P_LABEL_FROST;
        case 23: return P_FROST_BLUR;
        case 24: return P_GRID_ROW;
        case 25: return P_GRID_COL;
        case 26: return P_GRID_ROWSPAN;
        case 27: return P_GRID_COLSPAN;
        case 28: return P_DOCK_EDGE;
        case 29: return P_PAGE;
        }
        break;
    case K_TRAY:
        switch (idx)
        {
        case 0: return P_TRAY_ICON;
        case 1: return P_TRAY_TIP;
        case 2: return P_TRAY_MENU;
        case 3: return P_TRAY_VISIBLE;
        }
        break;
    case K_TOOLBAR:
        switch (idx)
        {
        case 0: return P_TEXT;
        case 1: return P_TOOL_ICON_SIZE;
        case 2: return P_TOOL_SHOWTEXT;
        case 3: return P_TOOL_ORIENT;
        case 4: return P_TOOL_SPACING;
        case 5: return P_FONT_NAME;
        case 6: return P_FONTSIZE;
        case 7: return P_FONT_BOLD;
        case 8: return P_FONT_ITALIC;
        case 9: return P_FONT_UNDERLINE;
        case 10: return P_TEXT_ALIGN;
        case 11: return P_FG;
        case 12: return P_BG;
        case 13: return P_BORDER;
        case 14: return P_RADIUS;
        case 15: return P_PADDING;
        case 16: return P_MENU_OPACITY;
        case 17: return P_DPI_SCALE;
        case 18: return P_LABEL_BORDERLESS;
        case 19: return P_BORDER_WIDTH;
        case 20: return P_TRANSPARENT_BG;
        case 21: return P_LABEL_FROST;
        case 22: return P_FROST_BLUR;
        case 23: return P_GRID_ROW;
        case 24: return P_GRID_COL;
        case 25: return P_GRID_ROWSPAN;
        case 26: return P_GRID_COLSPAN;
        case 27: return P_DOCK_EDGE;
        case 28: return P_PAGE;
        }
        break;
    case K_SHAPE:
        switch (idx)
        {
        case 0: return P_SHAPE_TYPE;
        case 1: return P_SHAPE_FILL;
        case 2: return P_SHAPE_STROKE;
        case 3: return P_SHAPE_STROKE_W;
        case 4: return P_RADIUS;
        case 5: return P_SHAPE_PATH;
        case 6: return P_SHAPE_OPACITY;
        case 7: return P_SHAPE_LINE_DIR;
        case 8: return P_GRID_ROW;
        case 9: return P_GRID_COL;
        case 10: return P_GRID_ROWSPAN;
        case 11: return P_GRID_COLSPAN;
        case 12: return P_DOCK_EDGE;
        case 13: return P_PAGE;
        }
        break;
    case K_MEDIA:
        switch (idx)
        {
        case 0: return P_MEDIA_FILE;
        case 1: return P_MEDIA_AUTOPLAY;
        case 2: return P_MEDIA_LOOP;
        case 3: return P_MEDIA_MUTE;
        case 4: return P_MEDIA_VOLUME;
        case 5: return P_MEDIA_CONTROLS;
        case 6: return P_MEDIA_FRAMEMODE;
        case 7: return P_MEDIA_STRETCH;
        case 8: return P_MEDIA_TIME;
        case 9: return P_MEDIA_FRAME;
        case 10: return P_MEDIA_DURATION;
        case 11: return P_MEDIA_FRAMES;
        case 12: return P_MEDIA_TRANSPARENT;
        case 13: return P_GRID_ROW;
        case 14: return P_GRID_COL;
        case 15: return P_GRID_ROWSPAN;
        case 16: return P_GRID_COLSPAN;
        case 17: return P_DOCK_EDGE;
        case 18: return P_PAGE;
        }
        break;
    case K_WEB:
        switch (idx)
        {
        case 0: return P_WEB_URL;
        case 1: return P_WEB_DEVTOOLS;
        case 2: return P_WEB_USERDATA;
        case 3: return P_WEB_CAPTURE;
        case 4: return P_WEB_FILTER;
        case 5: return P_WEB_REDIRECT;
        case 6: return P_WEB_INTERCEPT;
        case 7: return P_WEB_INJECT;
        case 8: return P_WEB_RADIUS;
        case 9: return P_WEB_WS_CAPTURE;
        case 10: return P_WEB_WS_RULES;
        case 11: return P_GRID_ROW;
        case 12: return P_GRID_COL;
        case 13: return P_GRID_ROWSPAN;
        case 14: return P_GRID_COLSPAN;
        case 15: return P_DOCK_EDGE;
        case 16: return P_PAGE;
        }
        break;
    case K_DRAW:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_DRAW_PEN;
        case 4: return P_DRAW_WIDTH;
        case 5: return P_DRAW_MODE;
        case 6: return P_DRAW_READONLY;
        case 7: return P_DPI_SCALE;
        case 8: return P_GRID_ROW;
        case 9: return P_GRID_COL;
        case 10: return P_GRID_ROWSPAN;
        case 11: return P_GRID_COLSPAN;
        case 12: return P_DOCK_EDGE;
        case 13: return P_PAGE;
        }
        break;
    case K_CHART:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_CHART_TYPE;
        case 4: return P_CHART_DATA;
        case 5: return P_CHART_TITLE;
        case 6: return P_CHART_LEGEND;
        case 7: return P_CHART_VALUES;
        case 8: return P_CHART_GRID;
        case 9: return P_CHART_COLOR1;
        case 10: return P_CHART_COLOR2;
        case 11: return P_CHART_COLOR3;
        case 12: return P_FONTSIZE;
        case 13: return P_FG;
        case 14: return P_DPI_SCALE;
        case 15: return P_GRID_ROW;
        case 16: return P_GRID_COL;
        case 17: return P_GRID_ROWSPAN;
        case 18: return P_GRID_COLSPAN;
        case 19: return P_DOCK_EDGE;
        case 20: return P_PAGE;
        }
        break;
    case K_ANIM:
        switch (idx)
        {
        case 0: return P_ANIM_TARGET;
        case 1: return P_ANIM_PROP;
        case 2: return P_ANIM_FROM;
        case 3: return P_ANIM_TO;
        case 4: return P_ANIM_DURATION;
        case 5: return P_ANIM_DELAY;
        case 6: return P_ANIM_EASING;
        case 7: return P_ANIM_LOOP;
        case 8: return P_ANIM_AUTOREVERSE;
        case 9: return P_ANIM_AUTOSTART;
        }
        break;
    case K_TRANS:
        switch (idx)
        {
        case 0: return P_TRANS_TARGET;
        case 1: return P_TRANS_ROTATE;
        case 2: return P_TRANS_SCALEX;
        case 3: return P_TRANS_SCALEY;
        case 4: return P_TRANS_TRANSLATEX;
        case 5: return P_TRANS_TRANSLATEY;
        case 6: return P_TRANS_SKEWX;
        case 7: return P_TRANS_SKEWY;
        case 8: return P_TRANS_ORIGINX;
        case 9: return P_TRANS_ORIGINY;
        case 10: return P_TRANS_AUTOAPPLY;
        }
        break;
    case K_RECV:
    case K_SEND:
        switch (idx)
        {
        case 0: return P_PACKET_ENABLED;
        case 1: return P_PACKET_PORT;
        case 2: return P_GRID_ROW;
        case 3: return P_GRID_COL;
        case 4: return P_GRID_ROWSPAN;
        case 5: return P_GRID_COLSPAN;
        case 6: return P_DOCK_EDGE;
        case 7: return P_PAGE;
        }
        break;
    case K_PROXY:
        switch (idx)
        {
        case 0: return P_PROXY_ENABLED;
        case 1: return P_PROXY_LISTEN;
        case 2: return P_PROXY_HOST;
        case 3: return P_PROXY_TARGET_PORT;
        case 4: return P_GRID_ROW;
        case 5: return P_GRID_COL;
        case 6: return P_GRID_ROWSPAN;
        case 7: return P_GRID_COLSPAN;
        case 8: return P_DOCK_EDGE;
        case 9: return P_PAGE;
        }
        break;
    case K_FLASH:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_FLASH_URL;
        case 4: return P_FLASH_ENGINE;
        case 5: return P_FLASH_AUTOPLAY;
        case 6: return P_FLASH_LOOP;
        case 7: return P_FLASH_SCALE;
        case 8: return P_FLASH_CONTROLS;
        case 9: return P_FLASH_MUTE;
        case 10: return P_FLASH_FULLSCREEN;
        case 11: return P_FLASH_RUFFLE_DIR;
        case 12: return P_FLASH_VARS;
        case 13: return P_FLASH_REDIRECT;
        case 14: return P_FLASH_MENU;
        case 15: return P_DPI_SCALE;
        case 16: return P_GRID_ROW;
        case 17: return P_GRID_COL;
        case 18: return P_GRID_ROWSPAN;
        case 19: return P_GRID_COLSPAN;
        case 20: return P_DOCK_EDGE;
        case 21: return P_PAGE;
        }
        break;
    case K_FLASH_PLAYER:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_FLASH_URL;
        case 4: return P_FLASH_AUTOPLAY;
        case 5: return P_FLASH_LOOP;
        case 6: return P_FLASH_SCALE;
        case 7: return P_FLASH_MUTE;
        case 8: return P_FLASH_FULLSCREEN;
        case 9: return P_FLASH_VARS;
        case 10: return P_FLASH_MENU;
        case 11: return P_FLASH_MOVIE_DATA;
        case 12: return P_FLASH_SCRIPT_ACCESS;
        case 13: return P_FLASH_SW_REMOTE;
        case 14: return P_FLASH_EMBED_MOVIE;
        case 15: return P_FLASH_DEVICE_FONT;
        case 16: return P_FLASH_BASE;
        case 17: return P_FLASH_SALIGN;
        case 18: return P_FLASH_WMODE;
        case 19: return P_FLASH_ALIGN_MODE;
        case 20: return P_FLASH_QUALITY;
        case 21: return P_FLASH_CURRENT_FRAME;
        case 22: return P_FLASH_PLAYING;
        case 23: return P_FLASH_TAB_ORDER;
        case 24: return P_FLASH_BGCOLOR;
        case 25: return P_DPI_SCALE;
        case 26: return P_GRID_ROW;
        case 27: return P_GRID_COL;
        case 28: return P_GRID_ROWSPAN;
        case 29: return P_GRID_COLSPAN;
        case 30: return P_DOCK_EDGE;
        case 31: return P_PAGE;
        }
        break;
    case K_POPUP:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        case 4: return P_MENU_OPACITY;
        case 5: return P_DPI_SCALE;
        case 6: return P_GRID_ROW;
        case 7: return P_GRID_COL;
        case 8: return P_GRID_ROWSPAN;
        case 9: return P_GRID_COLSPAN;
        case 10: return P_DOCK_EDGE;
        case 11: return P_PAGE;
        case 12: return P_EFFECT;
        case 13: return P_EFFECT_COLOR;
        case 14: return P_EFFECT_BLUR;
        case 15: return P_EFFECT_DEPTH;
        case 16: return P_EFFECT_DIR;
        case 17: return P_EFFECT_OPACITY;
        case 18: return P_LABEL_FROST;
        case 19: return P_FROST_BLUR;
        }
        break;
    case K_GROUP:
        switch (idx)
        {
        case 0: return P_TITLE;
        case 1: return P_FONTSIZE;
        case 2: return P_FG;
        case 3: return P_BG;
        case 4: return P_BORDER;
        case 5: return P_RADIUS;
        case 6: return P_PADDING;
        case 7: return P_MENU_OPACITY;
        case 8: return P_DPI_SCALE;
        case 9: return P_GRID_ROW;
        case 10: return P_GRID_COL;
        case 11: return P_GRID_ROWSPAN;
        case 12: return P_GRID_COLSPAN;
        case 13: return P_DOCK_EDGE;
        case 14: return P_PAGE;
        case 15: return P_EFFECT;
        case 16: return P_EFFECT_COLOR;
        case 17: return P_EFFECT_BLUR;
        case 18: return P_EFFECT_DEPTH;
        case 19: return P_EFFECT_DIR;
        case 20: return P_EFFECT_OPACITY;
        case 21: return P_LABEL_FROST;
        case 22: return P_FROST_BLUR;
        }
        break;
    case K_TABS:
        switch (idx)
        {
        case 0: return P_BG;
        case 1: return P_BORDER;
        case 2: return P_RADIUS;
        case 3: return P_PADDING;
        case 4: return P_MENU_OPACITY;
        case 5: return P_DPI_SCALE;
        case 6: return P_TAB_INDEX;
        case 7: return P_TAB_ITEMS;
        case 8: return P_TAB_HEADER_POS;
        case 9: return P_TAB_TEXT_VERT;
        case 10: return P_TAB_HIDE_HEAD;
        case 11: return P_TAB_HEADER_BG;
        case 12: return P_TAB_HEADER_SEL;
        case 13: return P_TAB_HEADER_FG;
        case 14: return P_TAB_HEADER_IMG;
        case 15: return P_TAB_PAGE_BG;
        case 16: return P_TAB_DEF_COLORS;
        case 17: return P_TAB_HEADER_W;
        case 18: return P_TAB_HEADER_H;
        case 19: return P_TAB_MANAGE;
        case 20: return P_TAB_NAV;
        case 21: return P_EFFECT;
        case 22: return P_EFFECT_COLOR;
        case 23: return P_EFFECT_BLUR;
        case 24: return P_EFFECT_DEPTH;
        case 25: return P_EFFECT_DIR;
        case 26: return P_EFFECT_OPACITY;
        case 27: return P_GRID_ROW;
        case 28: return P_GRID_COL;
        case 29: return P_GRID_ROWSPAN;
        case 30: return P_GRID_COLSPAN;
        case 31: return P_DOCK_EDGE;
        case 32: return P_PAGE;
        case 33: return P_LABEL_FROST;
        case 34: return P_FROST_BLUR;
        }
        break;
    case K_EXPAND:
        switch (idx)
        {
        case 0: return P_TITLE;
        case 1: return P_FONTSIZE;
        case 2: return P_FG;
        case 3: return P_BG;
        case 4: return P_BORDER;
        case 5: return P_RADIUS;
        case 6: return P_PADDING;
        case 7: return P_MENU_OPACITY;
        case 8: return P_DPI_SCALE;
        case 9: return P_EXPANDED;
        case 10: return P_GRID_ROW;
        case 11: return P_GRID_COL;
        case 12: return P_GRID_ROWSPAN;
        case 13: return P_GRID_COLSPAN;
        case 14: return P_DOCK_EDGE;
        case 15: return P_PAGE;
        case 16: return P_EFFECT;
        case 17: return P_EFFECT_COLOR;
        case 18: return P_EFFECT_BLUR;
        case 19: return P_EFFECT_DEPTH;
        case 20: return P_EFFECT_DIR;
        case 21: return P_EFFECT_OPACITY;
        case 22: return P_LABEL_FROST;
        case 23: return P_FROST_BLUR;
        }
        break;
    }
    return 0;
}

static BOOL GetPropValue(CUnit* u, INT idx, PUNIT_PROPERTY_VALUE v)
{
    if (u == NULL || v == NULL)
        return FALSE;

    switch (PropIdForIndex(u->kind, idx))
    {
    case P_TITLE:          v->m_szText = u->prop.title; return TRUE;
    case P_TEXT:           v->m_szText = u->prop.text; return TRUE;
    case P_MENU_ITEMS:     v->m_szText = u->prop.menuItems; return TRUE;
    case P_BG:             v->m_clr = u->prop.bg; return TRUE;
    case P_FG:             v->m_clr = u->prop.fg; return TRUE;
    case P_BORDER:         v->m_clr = u->prop.border; return TRUE;
    case P_EFFECT_COLOR:   v->m_clr = u->prop.effectColor; return TRUE;
    case P_MENU_BG:        v->m_clr = u->prop.menuBg; return TRUE;
    case P_MENU_FG:        v->m_clr = u->prop.menuFg; return TRUE;
    case P_RADIUS:         v->m_int = u->prop.radius; return TRUE;
    case P_PADDING:        v->m_int = u->prop.padding; return TRUE;
    case P_FONTSIZE:       v->m_int = u->prop.fontSize; return TRUE;
    case P_ENABLED:        v->m_bool = u->prop.enabled ? TRUE : FALSE; return TRUE;
    case P_BORDERLESS:     v->m_bool = u->prop.borderless ? TRUE : FALSE; return TRUE;
    case P_HIDE_HOST:      v->m_bool = u->prop.hideHost ? TRUE : FALSE; return TRUE;
    case P_ANIMATE:        v->m_bool = u->prop.animate ? TRUE : FALSE; return TRUE;
    case P_EFFECT:         v->m_int = u->prop.effect; return TRUE;
    case P_EFFECT_BLUR:    v->m_int = u->prop.effectBlur; return TRUE;
    case P_EFFECT_DEPTH:   v->m_int = u->prop.effectDepth; return TRUE;
    case P_EFFECT_DIR:     v->m_int = u->prop.effectDir; return TRUE;
    case P_EFFECT_OPACITY: v->m_int = u->prop.effectOpacity; return TRUE;
    case P_MENU_FONT:      v->m_int = u->prop.menuFontSize; return TRUE;
    case P_MENU_RADIUS:    v->m_int = u->prop.menuRadius; return TRUE;
    case P_IMAGE:          v->m_szText = u->prop.imageFile; return TRUE;
    case P_IMAGE_MODE:     v->m_int = u->prop.imageMode; return TRUE;
    case P_MOVABLE:        v->m_bool = u->prop.movable ? TRUE : FALSE; return TRUE;
    case P_BTN_MIN:        v->m_bool = u->prop.btnMin ? TRUE : FALSE; return TRUE;
    case P_BTN_MAX:        v->m_bool = u->prop.btnMax ? TRUE : FALSE; return TRUE;
    case P_BTN_CLOSE:      v->m_bool = u->prop.btnClose ? TRUE : FALSE; return TRUE;
    case P_DPI_SCALE:      v->m_bool = u->prop.dpiScale ? TRUE : FALSE; return TRUE;
    case P_MENU_ORIENT:    v->m_int = u->prop.menuOrient; return TRUE;
    case P_MENU_IMAGE:     v->m_szText = u->prop.menuImage; return TRUE;
    case P_MENU_IMAGE_MODE:v->m_int = u->prop.menuImageMode; return TRUE;
    case P_MENU_OPACITY:   v->m_int = u->prop.menuOpacity; return TRUE;
    case P_MENU_BLUR:      v->m_bool = u->prop.menuBlur ? TRUE : FALSE; return TRUE;
    case P_MENU_IN_TITLE:  v->m_bool = (u->prop.menuOrient & 2) ? TRUE : FALSE; return TRUE;
    case P_SOLID_REGION:   v->m_bool = u->prop.solidRegion ? TRUE : FALSE; return TRUE;
    case P_SOLID_RADIUS:   v->m_int = u->prop.solidRadius; return TRUE;
    case P_SOLID_TOPLINE:  v->m_bool = u->prop.solidTopLine ? TRUE : FALSE; return TRUE;
    case P_PACKET_ENABLED: v->m_bool = u->prop.packetEnabled ? TRUE : FALSE; return TRUE;
    case P_PACKET_PORT:    v->m_int = u->prop.packetPort; return TRUE;
    case P_PROXY_ENABLED:  v->m_bool = u->prop.proxyEnabled ? TRUE : FALSE; return TRUE;
    case P_PROXY_LISTEN:   v->m_int = u->prop.proxyListen; return TRUE;
    case P_PROXY_HOST:     v->m_szText = u->prop.proxyHost; return TRUE;
    case P_PROXY_TARGET_PORT: v->m_int = u->prop.proxyTargetPort; return TRUE;
    case P_WEB_WS_CAPTURE: v->m_bool = u->prop.webWsCapture ? TRUE : FALSE; return TRUE;
    case P_WEB_WS_RULES:   v->m_szText = u->prop.webWsRules; return TRUE;
    case P_ICON:           v->m_szText = u->prop.iconFile; return TRUE;
    case P_SPIN_STYLE:     v->m_int = u->prop.spinStyle; return TRUE;
    case P_SPIN_WIDTH:     v->m_int = u->prop.spinWidth; return TRUE;
    case P_SPIN_RADIUS:    v->m_int = u->prop.spinRadius; return TRUE;
    case P_SPIN_SPEED:     v->m_int = u->prop.spinSpeed; return TRUE;
    case P_SPIN_AUTO:      v->m_int = u->prop.spinAuto; return TRUE;
    case P_SPIN_PLAYING:   v->m_int = u->prop.spinPlaying; return TRUE;
    case P_STATUS_RIGHT:   v->m_szText = u->prop.statusRight; return TRUE;
    case P_NOTIFY_TYPE:    v->m_int = u->prop.notifyType; return TRUE;
    case P_NOTIFY_ICON:    v->m_szText = u->prop.notifyIcon; return TRUE;
    case P_NOTIFY_CLOSABLE:v->m_bool = u->prop.notifyClosable ? TRUE : FALSE; return TRUE;
    case P_NOTIFY_AUTOCLOSE: v->m_int = u->prop.notifyAutoClose; return TRUE;
    case P_TRAY_ICON:      v->m_szText = u->prop.trayIcon; return TRUE;
    case P_TRAY_TIP:       v->m_szText = u->prop.trayTip; return TRUE;
    case P_TRAY_MENU:      v->m_szText = u->prop.trayMenu; return TRUE;
    case P_TRAY_VISIBLE:   v->m_bool = u->prop.trayVisible ? TRUE : FALSE; return TRUE;
    case P_TOOL_ICON_SIZE: v->m_int = u->prop.toolIconSize; return TRUE;
    case P_TOOL_SHOWTEXT:  v->m_bool = u->prop.toolShowText ? TRUE : FALSE; return TRUE;
    case P_TOOL_ORIENT:    v->m_int = u->prop.toolOrient; return TRUE;
    case P_TOOL_SPACING:   v->m_int = u->prop.toolSpacing; return TRUE;
    case P_SHAPE_TYPE:     v->m_int = u->prop.shapeType; return TRUE;
    case P_SHAPE_FILL:     v->m_clr = u->prop.shapeFill; return TRUE;
    case P_SHAPE_STROKE:   v->m_clr = u->prop.shapeStroke; return TRUE;
    case P_SHAPE_STROKE_W: v->m_int = u->prop.shapeStrokeWidth; return TRUE;
    case P_SHAPE_PATH:     v->m_szText = u->prop.shapePath; return TRUE;
    case P_SHAPE_LINE_DIR: v->m_int = u->prop.shapeLineDir; return TRUE;
    case P_SHAPE_OPACITY:  v->m_int = u->prop.shapeOpacity; return TRUE;
    case P_MEDIA_FILE:        v->m_szText = u->prop.mediaFile; return TRUE;
    case P_MEDIA_AUTOPLAY:    v->m_bool = u->prop.mediaAutoplay ? TRUE : FALSE; return TRUE;
    case P_MEDIA_LOOP:        v->m_bool = u->prop.mediaLoop ? TRUE : FALSE; return TRUE;
    case P_MEDIA_MUTE:        v->m_bool = u->prop.mediaMute ? TRUE : FALSE; return TRUE;
    case P_MEDIA_VOLUME:      v->m_int = u->prop.mediaVolume; return TRUE;
    case P_MEDIA_CONTROLS:    v->m_bool = u->prop.mediaControls ? TRUE : FALSE; return TRUE;
    case P_MEDIA_FRAMEMODE:   v->m_bool = u->prop.mediaFrameMode ? TRUE : FALSE; return TRUE;
    case P_MEDIA_STRETCH:     v->m_int = u->prop.mediaStretch; return TRUE;
    case P_MEDIA_TIME:        v->m_int = u->prop.mediaTime; return TRUE;
    case P_MEDIA_FRAME:       v->m_int = u->prop.mediaFrame; return TRUE;
    case P_MEDIA_DURATION:    v->m_int = u->prop.mediaDuration; return TRUE;
    case P_MEDIA_FRAMES:      v->m_int = u->prop.mediaFrames; return TRUE;
    case P_MEDIA_TRANSPARENT: v->m_bool = u->prop.mediaTransparent ? TRUE : FALSE; return TRUE;
    case P_WEB_URL:        v->m_szText = u->prop.webUrl; return TRUE;
    case P_WEB_DEVTOOLS:   v->m_bool = u->prop.webDevTools ? TRUE : FALSE; return TRUE;
    case P_WEB_USERDATA:   v->m_szText = u->prop.webUserData; return TRUE;
    case P_WEB_CAPTURE:    v->m_bool = u->prop.webCapture ? TRUE : FALSE; return TRUE;
    case P_WEB_FILTER:     v->m_szText = u->prop.webFilter; return TRUE;
    case P_WEB_REDIRECT:   v->m_szText = u->prop.webRedirect; return TRUE;
    case P_WEB_INTERCEPT:  v->m_bool = u->prop.webIntercept ? TRUE : FALSE; return TRUE;
    case P_WEB_INJECT:     v->m_szText = u->prop.webInject; return TRUE;
    case P_WEB_RADIUS:     v->m_int = u->prop.webRadius; return TRUE;
    case P_DRAW_PEN:       v->m_clr = (COLORREF)u->prop.drawPen; return TRUE;
    case P_DRAW_WIDTH:     v->m_int = u->prop.drawWidth; return TRUE;
    case P_DRAW_MODE:      v->m_int = u->prop.drawMode; return TRUE;
    case P_DRAW_READONLY:  v->m_bool = u->prop.drawReadonly ? TRUE : FALSE; return TRUE;
    case P_CHART_TYPE:     v->m_int = u->prop.chartType; return TRUE;
    case P_CHART_DATA:     v->m_szText = u->prop.chartData; return TRUE;
    case P_CHART_TITLE:    v->m_szText = u->prop.chartTitle; return TRUE;
    case P_CHART_LEGEND:   v->m_bool = u->prop.chartLegend ? TRUE : FALSE; return TRUE;
    case P_CHART_VALUES:   v->m_bool = u->prop.chartValues ? TRUE : FALSE; return TRUE;
    case P_CHART_GRID:     v->m_bool = u->prop.chartGrid ? TRUE : FALSE; return TRUE;
    case P_CHART_COLOR1:   v->m_clr = u->prop.chartColor1; return TRUE;
    case P_CHART_COLOR2:   v->m_clr = u->prop.chartColor2; return TRUE;
    case P_CHART_COLOR3:   v->m_clr = u->prop.chartColor3; return TRUE;
    case P_ANIM_TARGET:    v->m_int = u->prop.animTarget; return TRUE;
    case P_ANIM_PROP:      v->m_int = u->prop.animProp; return TRUE;
    case P_ANIM_FROM:      v->m_double = u->prop.animFrom; return TRUE;
    case P_ANIM_TO:        v->m_double = u->prop.animTo; return TRUE;
    case P_ANIM_DURATION:  v->m_int = u->prop.animDuration; return TRUE;
    case P_ANIM_DELAY:     v->m_int = u->prop.animDelay; return TRUE;
    case P_ANIM_EASING:    v->m_int = u->prop.animEasing; return TRUE;
    case P_ANIM_LOOP:      v->m_bool = u->prop.animLoop ? TRUE : FALSE; return TRUE;
    case P_ANIM_AUTOREVERSE: v->m_bool = u->prop.animAutoReverse ? TRUE : FALSE; return TRUE;
    case P_ANIM_AUTOSTART: v->m_bool = u->prop.animAutoStart ? TRUE : FALSE; return TRUE;
    case P_TRANS_TARGET:   v->m_int = u->prop.transTarget; return TRUE;
    case P_TRANS_ROTATE:   v->m_double = u->prop.transRotate; return TRUE;
    case P_TRANS_SCALEX:   v->m_double = u->prop.transScaleX; return TRUE;
    case P_TRANS_SCALEY:   v->m_double = u->prop.transScaleY; return TRUE;
    case P_TRANS_TRANSLATEX: v->m_double = u->prop.transTranslateX; return TRUE;
    case P_TRANS_TRANSLATEY: v->m_double = u->prop.transTranslateY; return TRUE;
    case P_TRANS_SKEWX:    v->m_double = u->prop.transSkewX; return TRUE;
    case P_TRANS_SKEWY:    v->m_double = u->prop.transSkewY; return TRUE;
    case P_TRANS_ORIGINX:  v->m_double = u->prop.transOriginX; return TRUE;
    case P_TRANS_ORIGINY:  v->m_double = u->prop.transOriginY; return TRUE;
    case P_TRANS_AUTOAPPLY:v->m_bool = u->prop.transAutoApply ? TRUE : FALSE; return TRUE;
    case P_FLASH_URL:      v->m_szText = u->prop.flashUrl; return TRUE;
    case P_FLASH_ENGINE:   v->m_int = u->prop.flashEngine; return TRUE;
    case P_FLASH_AUTOPLAY: v->m_bool = u->prop.flashAutoplay ? TRUE : FALSE; return TRUE;
    case P_FLASH_LOOP:     v->m_bool = u->prop.flashLoop ? TRUE : FALSE; return TRUE;
    case P_FLASH_SCALE:    v->m_int = u->prop.flashScale; return TRUE;
    case P_FLASH_CONTROLS: v->m_bool = u->prop.flashControls ? TRUE : FALSE; return TRUE;
    case P_FLASH_MUTE:     v->m_bool = u->prop.flashMute ? TRUE : FALSE; return TRUE;
    case P_FLASH_FULLSCREEN: v->m_bool = u->prop.flashFullscreen ? TRUE : FALSE; return TRUE;
    case P_FLASH_RUFFLE_DIR: v->m_szText = u->prop.flashRuffleDir; return TRUE;
    case P_FLASH_VARS:     v->m_szText = u->prop.flashVars; return TRUE;
    case P_FLASH_REDIRECT: v->m_szText = u->prop.flashRedirect; return TRUE;
    case P_FLASH_MENU:     v->m_bool = u->prop.flashMenu ? TRUE : FALSE; return TRUE;
    case P_FLASH_MOVIE_DATA: v->m_szText = u->prop.flashMovieData; return TRUE;
    case P_FLASH_SCRIPT_ACCESS: v->m_int = u->prop.flashScriptAccess; return TRUE;
    case P_FLASH_SW_REMOTE: v->m_szText = u->prop.flashSwRemote; return TRUE;
    case P_FLASH_EMBED_MOVIE: v->m_bool = u->prop.flashEmbedMovie ? TRUE : FALSE; return TRUE;
    case P_FLASH_DEVICE_FONT: v->m_bool = u->prop.flashDeviceFont ? TRUE : FALSE; return TRUE;
    case P_FLASH_BASE:     v->m_szText = u->prop.flashBase; return TRUE;
    case P_FLASH_SALIGN:   v->m_szText = u->prop.flashSAlign; return TRUE;
    case P_FLASH_WMODE:    v->m_int = u->prop.flashWMode; return TRUE;
    case P_FLASH_ALIGN_MODE: v->m_int = u->prop.flashAlignMode; return TRUE;
    case P_FLASH_QUALITY:  v->m_int = u->prop.flashQuality; return TRUE;
    case P_FLASH_CURRENT_FRAME: v->m_int = u->prop.flashCurrentFrame; return TRUE;
    case P_FLASH_PLAYING:  v->m_bool = u->prop.flashPlaying ? TRUE : FALSE; return TRUE;
    case P_FLASH_TAB_ORDER: v->m_int = u->prop.flashTabOrder; return TRUE;
    case P_FLASH_BGCOLOR:  v->m_clr = u->prop.flashBgColor; return TRUE;
    case P_WIN_TRANSPARENT:v->m_bool = u->prop.winTransparent ? TRUE : FALSE; return TRUE;
    case P_LIST_ITEMS:     v->m_szText = u->prop.listItems; return TRUE;
    case P_LIST_SELECTED:  v->m_int = u->prop.listSelected; return TRUE;
    case P_LIST_MULTI:     v->m_int = u->prop.listMulti; return TRUE;
    case P_LIST_SCROLL:    v->m_int = u->prop.listScroll; return TRUE;
    case P_VIEW_COLUMNS:   v->m_szText = u->prop.viewColumns; return TRUE;
    case P_VIEW_MODE:      v->m_int = u->prop.viewMode; return TRUE;
    case P_TABLE_ALT_BG:   v->m_clr = u->prop.tableAltBg; return TRUE;
    case P_TABLE_EDITABLE: v->m_int = u->prop.tableEditable; return TRUE;
    case P_TABLE_ROWNO:    v->m_int = u->prop.tableRowNo; return TRUE;
    case P_PAGER_MODE:     v->m_int = u->prop.pagerMode; return TRUE;
    case P_PAGER_PAGE:     v->m_int = u->prop.pagerPage; return TRUE;
    case P_PAGER_SIZE:     v->m_int = u->prop.pagerSize; return TRUE;
    case P_PAGER_TOTAL:    v->m_int = u->prop.pagerTotal; return TRUE;
    case P_PAGER_PAGES:    v->m_int = u->prop.pagerPages; return TRUE;
    case P_BIND_SOURCE:    v->m_int = BindingSourceHwnd(u); return TRUE;
    case P_BIND_SOURCE_ID: v->m_int = (INT)u->prop.bindUnitId; return TRUE;
    case P_BIND_AUTO_COLUMNS: v->m_bool = u->prop.bindAutoColumns ? TRUE : FALSE; return TRUE;
    case P_BIND_AUTO_REFRESH: v->m_bool = u->prop.bindAutoRefresh ? TRUE : FALSE; return TRUE;
    case P_BIND_PAGER:     v->m_int = BindingPagerHwnd(u); return TRUE;
    case P_BIND_PAGER_ID:  v->m_int = (INT)u->prop.bindPagerUnitId; return TRUE;
    case P_MENU_ALIGN:     v->m_int = (u->prop.menuOrient >> 4) & 3; return TRUE;
    case P_MENU_MODE:      v->m_int = u->prop.menuMode; return TRUE;
    case P_CONTEXT_TARGET:
    {
        CUnit* target = UnitByIds(u->prop.ctxTargetFormId, u->prop.ctxTargetUnitId);
        v->m_int = target ? (INT)(INT_PTR)target->hwnd : 0;
        return TRUE;
    }
    case P_CONTEXT_TARGET_ID: v->m_int = (INT)u->prop.ctxTargetUnitId; return TRUE;
    case P_FONT_NAME:      v->m_szText = u->prop.fontName; return TRUE;
    case P_FONT_BOLD:      v->m_bool = u->prop.fontBold ? TRUE : FALSE; return TRUE;
    case P_FONT_ITALIC:    v->m_bool = u->prop.fontItalic ? TRUE : FALSE; return TRUE;
    case P_FONT_UNDERLINE: v->m_bool = u->prop.fontUnderline ? TRUE : FALSE; return TRUE;
    case P_TEXT_ALIGN:     v->m_int = u->prop.textAlign; return TRUE;
    case P_TEXT_VALIGN:    v->m_int = u->prop.textValign; return TRUE;
    case P_GRID_COLS:      v->m_szText = u->prop.gridCols; return TRUE;
    case P_GRID_ROWS:      v->m_szText = u->prop.gridRows; return TRUE;
    case P_GRID_GAP_X:     v->m_int = u->prop.gridGapX; return TRUE;
    case P_GRID_GAP_Y:     v->m_int = u->prop.gridGapY; return TRUE;
    case P_STACK_ORIENT:   v->m_int = u->prop.stackOrient; return TRUE;
    case P_STACK_SPACING:  v->m_int = u->prop.stackSpacing; return TRUE;
    case P_STACK_STRETCH:  v->m_bool = u->prop.stackStretch ? TRUE : FALSE; return TRUE;
    case P_WRAP_ORIENT:    v->m_int = u->prop.wrapOrient; return TRUE;
    case P_WRAP_GAP_X:     v->m_int = u->prop.wrapGapX; return TRUE;
    case P_WRAP_GAP_Y:     v->m_int = u->prop.wrapGapY; return TRUE;
    case P_DOCK_EDGE:      v->m_int = u->prop.dockEdge; return TRUE;
    case P_TAB_INDEX:      v->m_int = u->prop.tabIndex; return TRUE;
    case P_TAB_ITEMS:      v->m_szText = u->prop.tabItems; return TRUE;
    case P_PAGE:           v->m_int = u->prop.pageIndex; return TRUE;
    case P_TAB_HEADER_POS: v->m_int = u->prop.tabHeaderPos; return TRUE;
    case P_TAB_TEXT_VERT:  v->m_int = u->prop.tabTextVert; return TRUE;
    case P_TAB_HIDE_HEAD:  v->m_bool = u->prop.tabHideHeader ? TRUE : FALSE; return TRUE;
    case P_TAB_HEADER_BG:  v->m_clr = u->prop.tabHeaderBg; return TRUE;
    case P_TAB_HEADER_SEL: v->m_clr = u->prop.tabHeaderSel; return TRUE;
    case P_TAB_HEADER_FG:  v->m_clr = u->prop.tabHeaderFg; return TRUE;
    case P_TAB_HEADER_IMG: v->m_szText = u->prop.tabImageFile; return TRUE;
    case P_TAB_PAGE_BG:    v->m_clr = u->prop.tabPageBg; return TRUE;
    case P_TAB_DEF_COLORS: v->m_bool = u->prop.tabDefaultColors ? TRUE : FALSE; return TRUE;
    case P_TAB_HEADER_W:   v->m_int = u->prop.tabHeaderW; return TRUE;
    case P_TAB_HEADER_H:   v->m_int = u->prop.tabHeaderH; return TRUE;
    case P_TAB_MANAGE:     v->m_bool = FALSE; return TRUE;
    case P_TAB_NAV:        v->m_bool = u->prop.tabHeaderNav ? TRUE : FALSE; return TRUE;
    case P_TRANSPARENT_BG: v->m_bool = u->prop.labelTransparent ? TRUE : FALSE; return TRUE;
    case P_LABEL_BORDERLESS: v->m_bool = u->prop.labelBorderless ? TRUE : FALSE; return TRUE;
    case P_BORDER_WIDTH:   v->m_int = u->prop.labelBorderWidth; return TRUE;
    case P_LABEL_FROST:    v->m_bool = u->prop.labelFrost ? TRUE : FALSE; return TRUE;
    case P_FROST_BLUR:     v->m_int = u->prop.labelFrostBlur; return TRUE;
    case P_EXPANDED:       v->m_bool = u->prop.expanded ? TRUE : FALSE; return TRUE;
    case P_GRID_ROW:       v->m_int = u->prop.gridRow; return TRUE;
    case P_GRID_COL:       v->m_int = u->prop.gridCol; return TRUE;
    case P_GRID_ROWSPAN:   v->m_int = u->prop.gridRowSpan; return TRUE;
    case P_GRID_COLSPAN:   v->m_int = u->prop.gridColSpan; return TRUE;
    case P_EDIT_HINT:      v->m_szText = u->prop.editHint; return TRUE;
    case P_EDIT_MULTILINE: v->m_bool = u->prop.editMultiline ? TRUE : FALSE; return TRUE;
    case P_EDIT_READONLY:  v->m_bool = u->prop.editReadOnly ? TRUE : FALSE; return TRUE;
    case P_EDIT_MAXLEN:    v->m_int = u->prop.editMaxLength; return TRUE;
    case P_PWD_CHAR:       v->m_szText = u->prop.passwordChar; return TRUE;
    case P_CHECKED:        v->m_bool = u->prop.checkedState ? TRUE : FALSE; return TRUE;
    case P_CHECKED_BG:     v->m_clr = u->prop.checkedBg; return TRUE;
    case P_CHECKED_FG:     v->m_clr = u->prop.checkedFg; return TRUE;
    case P_SEL_INDEX:      v->m_int = u->prop.selectedIndex; return TRUE;
    case P_COMBO_ITEMS:    v->m_szText = u->prop.comboItems; return TRUE;
    case P_EDITABLE:       v->m_bool = u->prop.comboEditable ? TRUE : FALSE; return TRUE;
    case P_NUMBER_VALUE:   v->m_double = u->prop.numberValue; return TRUE;
    case P_NUMBER_MIN:     v->m_double = u->prop.numberMin; return TRUE;
    case P_NUMBER_MAX:     v->m_double = u->prop.numberMax; return TRUE;
    case P_NUMBER_STEP:    v->m_double = u->prop.numberStep; return TRUE;
    case P_NUMBER_DECIMALS:v->m_int = u->prop.numberDecimals; return TRUE;
    case P_SLIDER_MIN:     v->m_double = u->prop.sliderMin; return TRUE;
    case P_SLIDER_MAX:     v->m_double = u->prop.sliderMax; return TRUE;
    case P_SLIDER_VALUE:   v->m_double = u->prop.sliderValue; return TRUE;
    case P_SLIDER_STEP:    v->m_double = u->prop.sliderStep; return TRUE;
    case P_SLIDER_ORIENT:  v->m_int = u->prop.sliderOrient; return TRUE;
    case P_SLIDER_SHOWVALUE:v->m_bool = u->prop.sliderShowValue ? TRUE : FALSE; return TRUE;
    case P_PROGRESS_MIN:   v->m_double = u->prop.progressMin; return TRUE;
    case P_PROGRESS_MAX:   v->m_double = u->prop.progressMax; return TRUE;
    case P_PROGRESS_VALUE: v->m_double = u->prop.progressValue; return TRUE;
    case P_PROGRESS_ORIENT:v->m_int = u->prop.progressOrient; return TRUE;
    case P_PROGRESS_SHOWTEXT:v->m_bool = u->prop.progressShowText ? TRUE : FALSE; return TRUE;
    case P_PROGRESS_INDETERMINATE:v->m_bool = u->prop.progressIndeterminate ? TRUE : FALSE; return TRUE;
    case P_PROGRESS_SYSTEMSTYLE:v->m_bool = u->prop.progressSystemStyle ? TRUE : FALSE; return TRUE;
    case P_PROGRESS_BGIMAGE:v->m_szText = u->prop.progressBgImage; return TRUE;
    case P_PROGRESS_FILLIMAGE:v->m_szText = u->prop.progressFillImage; return TRUE;
    case P_PROGRESS_THUMBIMAGE:v->m_szText = u->prop.progressThumbImage; return TRUE;
    case P_PROGRESS_IMAGEMODE:v->m_int = u->prop.progressImageMode; return TRUE;
    case P_IMAGE_SOURCE:   v->m_szText = u->prop.imageSource; return TRUE;
    case P_IMAGE_ANIM:     v->m_szText = u->prop.imageAnim; return TRUE;
    case P_LINK_TEXT:      v->m_szText = u->prop.text; return TRUE;
    case P_LINK_URL:       v->m_szText = u->prop.linkUrl; return TRUE;
    case P_LINK_VISITED:   v->m_clr = u->prop.linkVisited; return TRUE;
    case P_LINK_HOVER:     v->m_clr = u->prop.linkHover; return TRUE;
    case P_TIP_TEXT:       v->m_szText = u->prop.text; return TRUE;
    case P_TIP_AUTOHIDE:   v->m_int = u->prop.tipAutoHide; return TRUE;
    case P_TIP_VISIBLE:    v->m_bool = u->prop.tipVisible ? TRUE : FALSE; return TRUE;
    case P_SEP_ORIENT:     v->m_int = u->prop.sepOrient; return TRUE;
    case P_SEP_THICKNESS:  v->m_int = u->prop.sepThickness; return TRUE;
    case P_SEP_COLOR:      v->m_clr = u->prop.sepColor; return TRUE;
    case P_DATE_TEXT:      v->m_szText = u->prop.dateText; return TRUE;
    case P_DATE_FORMAT:    v->m_szText = u->prop.dateFormat; return TRUE;
    case P_DATE_MIN:       v->m_szText = u->prop.dateMin; return TRUE;
    case P_DATE_MAX:       v->m_szText = u->prop.dateMax; return TRUE;
    case P_DATE_SHOWWEEK:  v->m_bool = u->prop.dateShowWeek ? TRUE : FALSE; return TRUE;
    case P_DATE_EDITABLE:  v->m_bool = u->prop.dateEditable ? TRUE : FALSE; return TRUE;
    case P_CAL_DATE:       v->m_szText = u->prop.calDate; return TRUE;
    case P_CAL_MIN:        v->m_szText = u->prop.calMin; return TRUE;
    case P_CAL_MAX:        v->m_szText = u->prop.calMax; return TRUE;
    case P_CAL_SHOWWEEK:   v->m_bool = u->prop.calShowWeek ? TRUE : FALSE; return TRUE;
    case P_CAL_SHOWTODAY:  v->m_bool = u->prop.calShowToday ? TRUE : FALSE; return TRUE;
    case P_CAL_MODE:       v->m_int = u->prop.calMode; return TRUE;
    case P_COLOR_VALUE:    v->m_clr = u->prop.colorValue; return TRUE;
    case P_COLOR_ALPHA:    v->m_int = u->prop.colorAlpha; return TRUE;
    case P_COLOR_SHOWALPHA:v->m_bool = u->prop.colorShowAlpha ? TRUE : FALSE; return TRUE;
    case P_COLOR_PRESETS:  v->m_szText = u->prop.colorPresets; return TRUE;
    case P_COLOR_PANEL:    v->m_bool = u->prop.colorPanelMode ? TRUE : FALSE; return TRUE;
    case P_RADIO_GROUP:    v->m_szText = u->prop.radioGroup; return TRUE;
    }
    return FALSE;
}

static void ApplyHostVisibility(CUnit* u);

// ---------------------------------------------------------------------------
// B02 编辑框：WPF 不可用时用标准 EDIT 子窗口，保留输入法/光标/选区等原生行为。

static void DestroyEditChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->editHwnd != NULL)
    {
        DestroyWindow(u->editHwnd);
        u->editHwnd = NULL;
    }
    if (u->editHintWnd != NULL)
    {
        DestroyWindow(u->editHintWnd);
        u->editHintWnd = NULL;
    }
    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    if (u->editBrush != NULL) { DeleteObject(u->editBrush); u->editBrush = NULL; }
}

static void ApplyEditVisibility(CUnit* u)
{
    if (u == NULL || u->editHwnd == NULL)
        return;
    BOOL show = (!u->design && !u->bridgeReady) ? TRUE : FALSE;
    ShowWindow(u->editHwnd, show ? SW_SHOW : SW_HIDE);
    if (u->editHintWnd != NULL)
    {
        BOOL hint = show && u->prop.text[0] == 0 && u->prop.editHint[0] != 0;
        ShowWindow(u->editHintWnd, hint ? SW_SHOW : SW_HIDE);
    }
}

static void PositionEditChild(CUnit* u)
{
    if (u == NULL || u->editHwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    INT border = u->prop.labelBorderless ? 0 : u->prop.labelBorderWidth;
    if (border < 0) border = 0;
    if (border > 8) border = 8;
    INT w = rc.right - border * 2;
    INT h = rc.bottom - border * 2;
    if (w < 0) w = 0;
    if (h < 0) h = 0;
    SetWindowPos(u->editHwnd, NULL, border, border, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    INT pad = u->prop.padding;
    if (pad < 0) pad = 0;
    if (pad > 40) pad = 40;
    SendMessageA(u->editHwnd, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                 MAKELPARAM(pad, pad));
    if (u->editHintWnd != NULL)
    {
        INT hw = w - pad * 2;
        if (hw < 0) hw = 0;
        SetWindowPos(u->editHintWnd, NULL, border + pad, border, hw, h,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

static void UpdateEditChild(CUnit* u);
static void UpdateEditHint(CUnit* u);

// 透明背景时原生 EDIT 用父窗口底色伪装透明；WPF 侧是真透明。
static COLORREF EditBackColor(CUnit* u)
{
    return (u != NULL && u->prop.labelTransparent) ? u->parentBg : (u ? u->prop.bg : RGB(255, 255, 255));
}

static void GetEditText(CUnit* u, char* out, int cap)
{
    if (out == NULL || cap <= 0)
        return;
    out[0] = 0;
    if (u == NULL || u->editHwnd == NULL)
        return;
    WCHAR w[256];
    w[0] = 0;
    GetWindowTextW(u->editHwnd, w, 256);
    WideCharToMultiByte(g_utf8Mode ? CP_UTF8 : 936, 0, w, -1, out, cap, NULL, NULL);
}

static void SetEditText(CUnit* u, const char* gbk)
{
    if (u == NULL || u->editHwnd == NULL)
        return;
    WCHAR w[256];
    w[0] = 0;
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, gbk ? gbk : "", -1, w, 256);
    u->suppressEditEvent = TRUE;
    SendMessageW(u->editHwnd, WM_SETTEXT, 0, (LPARAM)w);
    u->suppressEditEvent = FALSE;
}

// 原生 EDIT 的 EM_SETCUEBANNER 在部分系统上不显示，改用可穿透鼠标的 STATIC 覆盖提示文字。
static void UpdateEditHint(CUnit* u)
{
    if (u == NULL || u->editHintWnd == NULL)
        return;
    WCHAR hint[128];
    hint[0] = 0;
    if (u->prop.editHint[0] != 0)
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.editHint, -1, hint, 128);
    SetWindowTextW(u->editHintWnd, hint);

    char cur[256];
    cur[0] = 0;
    GetEditText(u, cur, sizeof(cur));
    BOOL show = (cur[0] == 0 && u->prop.editHint[0] != 0 &&
                 GetFocus() != u->editHwnd) ? TRUE : FALSE;
    ShowWindow(u->editHintWnd, show ? SW_SHOW : SW_HIDE);
    if (show)
        SetWindowPos(u->editHintWnd, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

static WNDPROC s_editOldProc = NULL;

static void ApplyPasswordChar(CUnit* u)
{
    if (u == NULL || u->editHwnd == NULL)
        return;
    WCHAR w[8];
    w[0] = 0;
    if (u->prop.passwordChar[0] != 0)
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.passwordChar, -1, w, 8);
    if (w[0] == 0)
        w[0] = 0x25CF;   // ●
    // 标准 EDIT 在部分系统上对非 ASCII 掩码字符显示为乱码，原生回退统一用 *
    if (w[0] < 0x20 || w[0] > 0x7E)
        w[0] = '*';
    SendMessageW(u->editHwnd, EM_SETPASSWORDCHAR, (WPARAM)w[0], 0);
    InvalidateRect(u->editHwnd, NULL, TRUE);
}

// 标准 EDIT 子窗口过程：把回车转成「按下回车」事件（多行需 Ctrl+回车）。
static LRESULT CALLBACK EditChildProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    CUnit* u = (CUnit*)(INT_PTR)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    if (u != NULL && u->kind != K_RICHTEXT)
    {
        BOOL ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (msg == WM_KEYDOWN && wp == VK_RETURN &&
            (!u->prop.editMultiline || ctrl))
        {
            FireEvent(u, 1, 0, NULL, NULL);
            if (!u->prop.editMultiline)
                return 0;
        }
        if (msg == WM_CHAR && wp == VK_RETURN && !u->prop.editMultiline)
            return 0;
        if (msg == WM_SETFOCUS && u->editHintWnd != NULL)
            ShowWindow(u->editHintWnd, SW_HIDE);
        if (msg == WM_KILLFOCUS)
            UpdateEditHint(u);
    }
    return CallWindowProcA(s_editOldProc, hwnd, msg, wp, lp);
}

static void EnsureEditChild(CUnit* u)
{
    if (u == NULL || u->design || u->editHwnd != NULL)
        return;

    DWORD style = WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL;
    BOOL password = (u->kind == K_PASSWORD) ? TRUE : FALSE;
    if (!password && u->prop.editMultiline)
        style |= ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN;
    if (!password && u->prop.textAlign == 1)      style |= ES_CENTER;
    else if (!password && u->prop.textAlign == 2) style |= ES_RIGHT;
    if (password)
        style |= ES_PASSWORD;
    if (u->prop.editReadOnly)
        style |= ES_READONLY;

    u->editHwnd = CreateWindowExW(0, L"EDIT", L"", style, 0, 0, 10, 10,
                                  u->hwnd, (HMENU)(UINT_PTR)1, SelfModule(), NULL);
    if (u->editHwnd == NULL)
    {
        Trace("edit child create failed %lu", GetLastError());
        return;
    }
    u->suppressEditEvent = TRUE;
    {
        WCHAR wtext[256];
        wtext[0] = 0;
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.text, -1, wtext, 256);
        SendMessageW(u->editHwnd, WM_SETTEXT, 0, (LPARAM)wtext);
    }
    u->suppressEditEvent = FALSE;
    SetWindowLongPtrA(u->editHwnd, GWLP_USERDATA, (LONG_PTR)u);
    WNDPROC old = (WNDPROC)SetWindowLongPtrA(u->editHwnd, GWLP_WNDPROC,
                                             (LONG_PTR)EditChildProc);
    if (old != NULL)
        s_editOldProc = old;

    DWORD hintStyle = WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX;
    if (!u->prop.editMultiline)
        hintStyle |= SS_CENTERIMAGE;
    u->editHintWnd = CreateWindowExW(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE,
                                     L"STATIC", L"", hintStyle, 0, 0, 10, 10,
                                     u->hwnd, (HMENU)(UINT_PTR)2, SelfModule(), NULL);

    ApplyEditVisibility(u);
    PositionEditChild(u);
    UpdateEditChild(u);
}

static void UpdateEditChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->editHwnd == NULL)
    {
        EnsureEditChild(u);
        return;
    }

    DWORD style = (DWORD)GetWindowLongPtrA(u->editHwnd, GWL_STYLE);
    BOOL password = (u->kind == K_PASSWORD) ? TRUE : FALSE;
    if (password)
    {
        if (style & ES_MULTILINE)
        {
            DestroyEditChild(u);
            EnsureEditChild(u);
            return;
        }
    }
    else
    {
        BOOL curMulti  = (style & ES_MULTILINE) ? TRUE : FALSE;
        BOOL curCenter = (style & ES_CENTER) ? TRUE : FALSE;
        BOOL curRight  = (style & ES_RIGHT) ? TRUE : FALSE;
        BOOL wantMulti  = u->prop.editMultiline ? TRUE : FALSE;
        BOOL wantCenter = u->prop.textAlign == 1 ? TRUE : FALSE;
        BOOL wantRight  = u->prop.textAlign == 2 ? TRUE : FALSE;
        if (curMulti != wantMulti || curCenter != wantCenter || curRight != wantRight)
        {
            DestroyEditChild(u);
            EnsureEditChild(u);
            return;
        }
    }

    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    LOGFONTA lf;
    ZeroMemory(&lf, sizeof(lf));
    INT px = u->prop.fontSize;
    if (px < 6) px = 6;
    if (px > 72) px = 72;
    lf.lfHeight = -px;
    lf.lfWeight = u->prop.fontBold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = u->prop.fontItalic ? TRUE : FALSE;
    lf.lfUnderline = u->prop.fontUnderline ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lstrcpyA(lf.lfFaceName, u->prop.fontName[0] ? u->prop.fontName : "Microsoft YaHei");
    u->editFont = CreateFontIndirectA(&lf);
    if (u->editFont != NULL)
    {
        SendMessageA(u->editHwnd, WM_SETFONT, (WPARAM)u->editFont, TRUE);
        if (u->editHintWnd != NULL)
            SendMessageA(u->editHintWnd, WM_SETFONT, (WPARAM)u->editFont, TRUE);
    }

    if (u->editBrush != NULL) { DeleteObject(u->editBrush); u->editBrush = NULL; }
    u->editBrush = CreateSolidBrush(EditBackColor(u));

    SendMessageA(u->editHwnd, EM_SETREADONLY, u->prop.editReadOnly ? TRUE : FALSE, 0);
    if (password)
        ApplyPasswordChar(u);
    WPARAM limit = u->prop.editMaxLength > 0 ? (WPARAM)u->prop.editMaxLength : (WPARAM)0x7FFFFFFE;
    SendMessageA(u->editHwnd, EM_SETLIMITTEXT, limit, 0);

    char cur[256];
    cur[0] = 0;
    if (u->kind == K_NUMBER)
    {
        char num[64];
        sprintf_s(num, sizeof(num), "%.*f", u->prop.numberDecimals, u->prop.numberValue);
        CopyUtf8(u->prop.text, sizeof(u->prop.text), num);
        SetEditText(u, num);
    }
    GetEditText(u, cur, sizeof(cur));
    if (strcmp(cur, u->prop.text) != 0)
        SetEditText(u, u->prop.text);

    UpdateEditHint(u);
    PositionEditChild(u);
    InvalidateRect(u->editHwnd, NULL, TRUE);
}

// ---------------------------------------------------------------------------
// B05 复选框：原生回退用标准 BUTTON（BS_AUTOCHECKBOX），保留键盘操作

static void DestroyCheckChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->checkHwnd != NULL)
    {
        DestroyWindow(u->checkHwnd);
        u->checkHwnd = NULL;
    }
    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    if (u->editBrush != NULL) { DeleteObject(u->editBrush); u->editBrush = NULL; }
}

static void ApplyCheckVisibility(CUnit* u)
{
    if (u == NULL || u->checkHwnd == NULL)
        return;
    BOOL show = (!u->design && !u->bridgeReady) ? TRUE : FALSE;
    ShowWindow(u->checkHwnd, show ? SW_SHOW : SW_HIDE);
}

static void PositionCheckChild(CUnit* u)
{
    if (u == NULL || u->checkHwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    SetWindowPos(u->checkHwnd, NULL, 0, 0, rc.right, rc.bottom,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void UpdateCheckChild(CUnit* u);

static void EnsureCheckChild(CUnit* u)
{
    if (u == NULL || u->design || u->checkHwnd != NULL)
        return;
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_LEFT;
    if (u->kind == K_RADIO)
        style |= BS_AUTORADIOBUTTON;
    else if (u->kind == K_TOGGLE)
        style |= BS_AUTOCHECKBOX | BS_PUSHLIKE;
    else
        style |= BS_AUTOCHECKBOX;
    u->checkHwnd = CreateWindowExW(0, L"BUTTON", L"", style, 0, 0, 10, 10,
                                   u->hwnd, (HMENU)(UINT_PTR)3, SelfModule(), NULL);
    if (u->checkHwnd == NULL)
    {
        Trace("check child create failed %lu", GetLastError());
        return;
    }
    ApplyCheckVisibility(u);
    PositionCheckChild(u);
    UpdateCheckChild(u);
}

static void UpdateCheckChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->checkHwnd == NULL)
    {
        EnsureCheckChild(u);
        return;
    }

    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    LOGFONTA lf;
    ZeroMemory(&lf, sizeof(lf));
    INT px = u->prop.fontSize;
    if (px < 6) px = 6;
    if (px > 72) px = 72;
    lf.lfHeight = -px;
    lf.lfWeight = u->prop.fontBold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = u->prop.fontItalic ? TRUE : FALSE;
    lf.lfUnderline = u->prop.fontUnderline ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lstrcpyA(lf.lfFaceName, u->prop.fontName[0] ? u->prop.fontName : "Microsoft YaHei");
    u->editFont = CreateFontIndirectA(&lf);
    if (u->editFont != NULL)
        SendMessageA(u->checkHwnd, WM_SETFONT, (WPARAM)u->editFont, TRUE);

    WCHAR wtext[256];
    wtext[0] = 0;
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.text, -1, wtext, 256);
    SetWindowTextW(u->checkHwnd, wtext);

    SendMessageA(u->checkHwnd, BM_SETCHECK,
                 u->prop.checkedState ? BST_CHECKED : BST_UNCHECKED, 0);
    EnableWindow(u->checkHwnd, u->prop.enabled ? TRUE : FALSE);

    if (u->editBrush != NULL) { DeleteObject(u->editBrush); u->editBrush = NULL; }
    u->editBrush = CreateSolidBrush(EditBackColor(u));

    PositionCheckChild(u);
    InvalidateRect(u->checkHwnd, NULL, TRUE);
}

// 同一路径（同一窗体 + 同一直接容器 + 同一页）的单选按钮互斥。
// 原生回退里每个单选按钮的 BUTTON 子窗口分属不同父窗口，系统不会自动互斥，必须手动取消。
// 组合框原生回退：标准 COMBOBOX 子窗口。
static void ApplyComboVisibility(CUnit* u)
{    if (u == NULL || u->comboHwnd == NULL)
        return;
    BOOL show = (!u->design && !u->bridgeReady) ? TRUE : FALSE;
    ShowWindow(u->comboHwnd, show ? SW_SHOW : SW_HIDE);
}

static void PositionComboChild(CUnit* u)
{
    if (u == NULL || u->comboHwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    SetWindowPos(u->comboHwnd, NULL, 0, 0, rc.right, rc.bottom,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void DestroyComboChild(CUnit* u)
{
    if (u != NULL && u->comboHwnd != NULL)
    {
        DestroyWindow(u->comboHwnd);
        u->comboHwnd = NULL;
    }
}

static void UpdateComboChild(CUnit* u);

static void PositionListChild(CUnit* u)
{
    if (u == NULL || u->listHwnd == NULL || u->hwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    int pad = u->prop.padding;
    if (pad < 0) pad = 0;
    MoveWindow(u->listHwnd, pad, pad,
               (rc.right - rc.left) - pad * 2, (rc.bottom - rc.top) - pad * 2, TRUE);
}

static void UpdateListChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->listHwnd == NULL)
        return;
    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    INT px = u->prop.fontSize;
    if (px < 6) px = 6;
    if (px > 72) px = 72;
    lf.lfHeight = -px;
    lf.lfWeight = u->prop.fontBold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = u->prop.fontItalic ? TRUE : FALSE;
    lf.lfUnderline = u->prop.fontUnderline ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    if (u->prop.fontName[0])
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.fontName, -1, lf.lfFaceName, LF_FACESIZE);
    else
        lstrcpyW(lf.lfFaceName, L"Microsoft YaHei");
    u->editFont = CreateFontIndirectW(&lf);
    if (u->editFont != NULL)
        SendMessageW(u->listHwnd, WM_SETFONT, (WPARAM)u->editFont, TRUE);

    u->suppressEditEvent = TRUE;
    SendMessageW(u->listHwnd, LB_RESETCONTENT, 0, 0);
    char items[4096];
    CopyUtf8(items, sizeof(items), u->prop.listItems);
    char* line = items;
    while (line != NULL && *line != 0)
    {
        char* next = strchr(line, '\n');
        if (next != NULL) *next = 0;
        size_t n = strlen(line);
        while (n > 0 && line[n - 1] == '\r') line[--n] = 0;
        WCHAR w[512];
        w[0] = 0;
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, line, -1, w, 512);
        SendMessageW(u->listHwnd, LB_ADDSTRING, 0, (LPARAM)w);
        line = next ? next + 1 : NULL;
    }
    INT count = (INT)SendMessageW(u->listHwnd, LB_GETCOUNT, 0, 0);
    INT sel = u->prop.listSelected;
    if (sel < -1) sel = -1;
    if (sel >= count) sel = count - 1;
    u->prop.listSelected = sel;
    SendMessageW(u->listHwnd, LB_SETCURSEL, sel >= 0 ? sel : -1, 0);
    u->suppressEditEvent = FALSE;
    PositionListChild(u);
}

// 绑定刷新后让原生回退的标准 LISTBOX 重新读取当前 listItems。
void RefreshNativeListChild(CUnit* u)
{
    UpdateListChild(u);
}

static void EnsureListChild(CUnit* u)
{
    if (u == NULL || u->design || u->listHwnd != NULL)
        return;
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER |
                  (u->prop.listMulti ? LBS_EXTENDEDSEL : 0) |
                  (u->prop.listScroll ? WS_VSCROLL : 0) |
                  LBS_NOTIFY | LBS_NOINTEGRALHEIGHT;
    u->listHwnd = CreateWindowExW(0, L"LISTBOX", L"", style, 0, 0, 10, 10,
                                  u->hwnd, (HMENU)(UINT_PTR)5, SelfModule(), NULL);
    if (u->listHwnd == NULL)
    {
        Trace("listbox child create failed %lu", GetLastError());
        return;
    }
    UpdateListChild(u);
}

static void ListItemText(CUnit* u, int index, char* out, size_t cap)
{
    if (out == NULL || cap == 0) return;
    out[0] = 0;
    if (u == NULL || u->listHwnd == NULL || index < 0) return;
    WCHAR w[512];
    w[0] = 0;
    SendMessageW(u->listHwnd, LB_GETTEXT, index, (LPARAM)w);
    WideCharToMultiByte(g_utf8Mode ? CP_UTF8 : 936, 0, w, -1, out, (int)cap, NULL, NULL);
}

static void EnsureComboChild(CUnit* u)
{
    if (u == NULL || u->design || u->comboHwnd != NULL)
        return;
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
                  (u->prop.comboEditable ? CBS_DROPDOWN : CBS_DROPDOWNLIST);
    u->comboHwnd = CreateWindowExW(0, L"COMBOBOX", L"", style, 0, 0, 10, 10,
                                   u->hwnd, (HMENU)(UINT_PTR)4, SelfModule(), NULL);
    if (u->comboHwnd == NULL)
    {
        Trace("combo child create failed %lu", GetLastError());
        return;
    }
    ApplyComboVisibility(u);
    PositionComboChild(u);
    UpdateComboChild(u);
}

static void UpdateComboChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->comboHwnd == NULL)
    {
        EnsureComboChild(u);
        return;
    }

    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    INT px = u->prop.fontSize;
    if (px < 6) px = 6;
    if (px > 72) px = 72;
    lf.lfHeight = -px;
    lf.lfWeight = u->prop.fontBold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = u->prop.fontItalic ? TRUE : FALSE;
    lf.lfUnderline = u->prop.fontUnderline ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    if (u->prop.fontName[0])
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.fontName, -1, lf.lfFaceName, LF_FACESIZE);
    else
        lstrcpyW(lf.lfFaceName, L"Microsoft YaHei");
    u->editFont = CreateFontIndirectW(&lf);
    if (u->editFont != NULL)
        SendMessageW(u->comboHwnd, WM_SETFONT, (WPARAM)u->editFont, TRUE);

    SendMessageW(u->comboHwnd, CB_RESETCONTENT, 0, 0);
    char items[512];
    CopyUtf8(items, sizeof(items), u->prop.comboItems);
    char* line = items;
    while (line != NULL && *line != 0)
    {
        char* next = strchr(line, '\n');
        if (next != NULL) *next = 0;
        size_t n = strlen(line);
        while (n > 0 && line[n - 1] == '\r') line[--n] = 0;
        if (n > 0)
        {
            WCHAR w[256];
            w[0] = 0;
            MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, line, -1, w, 256);
            SendMessageW(u->comboHwnd, CB_ADDSTRING, 0, (LPARAM)w);
        }
        line = next ? next + 1 : NULL;
    }

    INT sel = u->prop.selectedIndex;
    INT count = (INT)SendMessageW(u->comboHwnd, CB_GETCOUNT, 0, 0);
    if (sel < 0 || sel >= count) sel = count > 0 ? 0 : -1;
    u->prop.selectedIndex = sel;
    SendMessageW(u->comboHwnd, CB_SETCURSEL, sel >= 0 ? sel : -1, 0);
    if (u->prop.comboEditable)
    {
        WCHAR w[256];
        w[0] = 0;
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.text, -1, w, 256);
        SetWindowTextW(u->comboHwnd, w);
    }
    EnableWindow(u->comboHwnd, u->prop.enabled ? TRUE : FALSE);
    PositionComboChild(u);
    InvalidateRect(u->comboHwnd, NULL, TRUE);
}

// 滑块原生回退：标准 TRACKBAR。
static void ApplyTrackVisibility(CUnit* u)
{
    if (u == NULL || u->trackHwnd == NULL)
        return;
    BOOL show = (!u->design && !u->bridgeReady) ? TRUE : FALSE;
    ShowWindow(u->trackHwnd, show ? SW_SHOW : SW_HIDE);
}

static void PositionTrackChild(CUnit* u)
{
    if (u == NULL || u->trackHwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    SetWindowPos(u->trackHwnd, NULL, 2, 2, rc.right - 4, rc.bottom - 4,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void DestroyTrackChild(CUnit* u)
{
    if (u != NULL && u->trackHwnd != NULL)
    {
        DestroyWindow(u->trackHwnd);
        u->trackHwnd = NULL;
    }
}

static void UpdateTrackChild(CUnit* u);

static void EnsureTrackChild(CUnit* u)
{
    if (u == NULL || u->design || u->trackHwnd != NULL)
        return;
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                  (u->prop.sliderOrient ? TBS_VERT : TBS_HORZ);
    u->trackHwnd = CreateWindowExW(0, TRACKBAR_CLASSW, L"", style, 0, 0, 10, 10,
                                   u->hwnd, (HMENU)(UINT_PTR)5, SelfModule(), NULL);
    if (u->trackHwnd == NULL)
    {
        Trace("trackbar child create failed %lu", GetLastError());
        return;
    }
    ApplyTrackVisibility(u);
    PositionTrackChild(u);
    UpdateTrackChild(u);
}

static void UpdateTrackChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->trackHwnd == NULL)
    {
        EnsureTrackChild(u);
        return;
    }
    INT lo = (INT)u->prop.sliderMin;
    INT hi = (INT)u->prop.sliderMax;
    if (hi <= lo) hi = lo + 1;
    SendMessageA(u->trackHwnd, TBM_SETRANGE, TRUE, MAKELONG(lo, hi));
    SendMessageA(u->trackHwnd, TBM_SETPOS, TRUE, (LPARAM)(INT)u->prop.sliderValue);
    EnableWindow(u->trackHwnd, u->prop.enabled ? TRUE : FALSE);
    PositionTrackChild(u);
}

// 进度条原生回退：标准 PROGRESS。
static void ApplyProgressVisibility(CUnit* u)
{
    if (u == NULL || u->progressHwnd == NULL)
        return;
    BOOL show = (!u->design && !u->bridgeReady) ? TRUE : FALSE;
    ShowWindow(u->progressHwnd, show ? SW_SHOW : SW_HIDE);
}

static void PositionProgressChild(CUnit* u)
{
    if (u == NULL || u->progressHwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    SetWindowPos(u->progressHwnd, NULL, 0, 0, rc.right, rc.bottom,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void DestroyProgressChild(CUnit* u)
{
    if (u != NULL && u->progressHwnd != NULL)
    {
        DestroyWindow(u->progressHwnd);
        u->progressHwnd = NULL;
    }
}

static void UpdateProgressChild(CUnit* u);

static void EnsureProgressChild(CUnit* u)
{
    if (u == NULL || u->design || u->progressHwnd != NULL)
        return;
    DWORD style = WS_CHILD | WS_VISIBLE |
                  (u->prop.progressOrient ? PBS_VERTICAL : PBS_SMOOTH);
    u->progressHwnd = CreateWindowExW(0, PROGRESS_CLASSW, L"", style, 0, 0, 10, 10,
                                      u->hwnd, (HMENU)(UINT_PTR)6, SelfModule(), NULL);
    if (u->progressHwnd == NULL)
    {
        Trace("progress child create failed %lu", GetLastError());
        return;
    }
    ApplyProgressVisibility(u);
    PositionProgressChild(u);
    UpdateProgressChild(u);
}

static void UpdateProgressChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->progressHwnd == NULL)
    {
        EnsureProgressChild(u);
        return;
    }
    INT lo = (INT)u->prop.progressMin;
    INT hi = (INT)u->prop.progressMax;
    if (hi <= lo) hi = lo + 1;
    SendMessageA(u->progressHwnd, PBM_SETRANGE32, lo, hi);
    SendMessageA(u->progressHwnd, PBM_SETPOS, (WPARAM)(INT)u->prop.progressValue, 0);
    if (u->prop.progressIndeterminate)
        SendMessageA(u->progressHwnd, PBM_SETMARQUEE, TRUE, 30);
    else
        SendMessageA(u->progressHwnd, PBM_SETMARQUEE, FALSE, 0);
    EnableWindow(u->progressHwnd, u->prop.enabled ? TRUE : FALSE);
    PositionProgressChild(u);
}

// 图片框原生回退：STATIC + 位图；PNG/APNG/GAF 由 WPF 渲染，回退只支持 BMP。
static void ApplyImageVisibility(CUnit* u)
{
    if (u == NULL || u->imageHwnd == NULL)
        return;
    BOOL show = (!u->design && !u->bridgeReady) ? TRUE : FALSE;
    ShowWindow(u->imageHwnd, show ? SW_SHOW : SW_HIDE);
}

static void PositionImageChild(CUnit* u)
{
    if (u == NULL || u->imageHwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    SetWindowPos(u->imageHwnd, NULL, 0, 0, rc.right, rc.bottom,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void DestroyImageChild(CUnit* u)
{
    if (u != NULL && u->imageHwnd != NULL)
    {
        DestroyWindow(u->imageHwnd);
        u->imageHwnd = NULL;
    }
}

static void UpdateImageChild(CUnit* u);

static void EnsureImageChild(CUnit* u)
{
    if (u == NULL || u->design || u->imageHwnd != NULL)
        return;
    u->imageHwnd = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_BITMAP | SS_CENTERIMAGE,
                                   0, 0, 10, 10, u->hwnd, (HMENU)(UINT_PTR)7, SelfModule(), NULL);
    if (u->imageHwnd == NULL)
    {
        Trace("image child create failed %lu", GetLastError());
        return;
    }
    ApplyImageVisibility(u);
    PositionImageChild(u);
    UpdateImageChild(u);
}

static void UpdateImageChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->imageHwnd == NULL)
    {
        EnsureImageChild(u);
        return;
    }
    HBITMAP bmp = NULL;
    if (u->prop.imageSource[0])
    {
        char path[520];
        CopyUtf8(path, sizeof(path), u->prop.imageSource);
        if (lstrlenA(path) > 4 && lstrcmpiA(path + lstrlenA(path) - 4, ".bmp") == 0)
            bmp = (HBITMAP)LoadImageA(NULL, path, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    }
    SendMessageA(u->imageHwnd, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)bmp);
    EnableWindow(u->imageHwnd, u->prop.enabled ? TRUE : FALSE);
    PositionImageChild(u);
}

// 超链接原生回退：STATIC + SS_NOTIFY；单击用 ShellExecute 打开 URL。
static void ApplyLinkVisibility(CUnit* u)
{
    if (u == NULL || u->linkHwnd == NULL)
        return;
    BOOL show = (!u->design && !u->bridgeReady) ? TRUE : FALSE;
    ShowWindow(u->linkHwnd, show ? SW_SHOW : SW_HIDE);
}

static void PositionLinkChild(CUnit* u)
{
    if (u == NULL || u->linkHwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    SetWindowPos(u->linkHwnd, NULL, 0, 0, rc.right, rc.bottom,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void DestroyLinkChild(CUnit* u)
{
    if (u != NULL && u->linkHwnd != NULL)
    {
        DestroyWindow(u->linkHwnd);
        u->linkHwnd = NULL;
    }
}

static void UpdateLinkChild(CUnit* u);

static void EnsureLinkChild(CUnit* u)
{
    if (u == NULL || u->design || u->linkHwnd != NULL)
        return;
    u->linkHwnd = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOTIFY | SS_LEFT,
                                  0, 0, 10, 10, u->hwnd, (HMENU)(UINT_PTR)8, SelfModule(), NULL);
    if (u->linkHwnd == NULL)
    {
        Trace("link child create failed %lu", GetLastError());
        return;
    }
    ApplyLinkVisibility(u);
    PositionLinkChild(u);
    UpdateLinkChild(u);
}

static void UpdateLinkChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->linkHwnd == NULL)
    {
        EnsureLinkChild(u);
        return;
    }
    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    lf.lfHeight = -u->prop.fontSize;
    lf.lfWeight = u->prop.fontBold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = u->prop.fontItalic ? TRUE : FALSE;
    lf.lfUnderline = u->prop.fontUnderline ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lstrcpyW(lf.lfFaceName, L"Microsoft YaHei");
    u->editFont = CreateFontIndirectW(&lf);
    if (u->editFont != NULL)
        SendMessageW(u->linkHwnd, WM_SETFONT, (WPARAM)u->editFont, TRUE);
    WCHAR w[512];
    w[0] = 0;
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.text, -1, w, 512);
    SetWindowTextW(u->linkHwnd, w);
    EnableWindow(u->linkHwnd, u->prop.enabled ? TRUE : FALSE);
    PositionLinkChild(u);
}

static void OpenLinkUrl(CUnit* u)
{
    if (u == NULL)
        return;
    char url[520];
    CopyUtf8(url, sizeof(url), u->prop.linkUrl);
    if (url[0] == 0)
        CopyUtf8(url, sizeof(url), u->prop.text);
    if (url[0] != 0)
        ShellExecuteA(u->hwnd, "open", url, NULL, NULL, SW_SHOWNORMAL);
    FireEvent(u, 0, 0, NULL, u->prop.linkUrl[0] ? u->prop.linkUrl : u->prop.text);
}

// 提示原生回退：STATIC 气泡；显示/隐藏由命令控制。
static void PositionTipChild(CUnit* u)
{
    if (u == NULL || u->tipHwnd == NULL)
        return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    SetWindowPos(u->tipHwnd, NULL, 0, 0, rc.right, rc.bottom,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void DestroyTipChild(CUnit* u)
{
    if (u != NULL && u->tipHwnd != NULL)
    {
        DestroyWindow(u->tipHwnd);
        u->tipHwnd = NULL;
    }
}

static void UpdateTipChild(CUnit* u);

static void PositionDateChild(CUnit* u)
{
    if (u == NULL || u->dateHwnd == NULL) return;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    SetWindowPos(u->dateHwnd, NULL, 0, 0, rc.right, rc.bottom,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

static void DestroyDateChild(CUnit* u)
{
    if (u != NULL && u->dateHwnd != NULL)
    {
        DestroyWindow(u->dateHwnd);
        u->dateHwnd = NULL;
    }
}

static void UpdateDateChild(CUnit* u)
{
    if (u == NULL) return;
    if (u->dateHwnd == NULL)
    {
        if (u->design) return;
        u->dateHwnd = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_CENTER | SS_NOPREFIX,
                                      0, 0, 10, 10, u->hwnd, (HMENU)(UINT_PTR)10, SelfModule(), NULL);
    }
    if (u->dateHwnd == NULL) return;
    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    lf.lfHeight = -u->prop.fontSize;
    lf.lfCharSet = DEFAULT_CHARSET;
    lstrcpyW(lf.lfFaceName, L"Microsoft YaHei");
    u->editFont = CreateFontIndirectW(&lf);
    if (u->editFont != NULL)
        SendMessageW(u->dateHwnd, WM_SETFONT, (WPARAM)u->editFont, TRUE);
    WCHAR w[64];
    w[0] = 0;
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.dateText, -1, w, 64);
    SetWindowTextW(u->dateHwnd, w);
    ShowWindow(u->dateHwnd, (!u->design && !u->bridgeReady) ? SW_SHOW : SW_HIDE);
    PositionDateChild(u);
}

// 日历：把选中日期同步到原生回退当前显示的月份（0 表示还没初始化）。
static void SyncCalendarMonth(CUnit* u)
{
    if (u == NULL || u->kind != K_CALENDAR)
        return;
    INT y = 0, m = 0, d = 0;
    if (DateParseYmd(u->prop.calDate, &y, &m, &d))
    {
        u->calYear = y;
        u->calMonth = m;
    }
    else
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        u->calYear = st.wYear;
        u->calMonth = st.wMonth;
    }
    if (u->hwnd != NULL)
        InvalidateRect(u->hwnd, NULL, TRUE);
}

// 原生回退：点击月历单元格/表头箭头；不依赖托管侧。
static void CalendarClick(CUnit* u, INT x, INT y)
{
    if (u == NULL || u->kind != K_CALENDAR || u->design)
        return;
    char date[32] = { 0 };
    INT nav = 0;
    if (CalendarHitTest(u, x, y, date, sizeof(date), &nav))
    {
        if (date[0] == 0)
            return;
        CopyApiText(u->prop.calDate, sizeof(u->prop.calDate), date);
        SyncCalendarMonth(u);
        InvalidateRect(u->hwnd, NULL, TRUE);
        FireEvent(u, 0, 0, NULL, u->prop.calDate);
        return;
    }
    if (nav != 0)
    {
        INT y2 = u->calYear, m2 = u->calMonth;
        if (y2 < 1900 || m2 < 1 || m2 > 12)
        {
            SYSTEMTIME st;
            GetLocalTime(&st);
            y2 = st.wYear;
            m2 = st.wMonth;
        }
        m2 += nav;
        if (m2 < 1) { m2 = 12; y2--; }
        if (m2 > 12) { m2 = 1; y2++; }
        if (y2 < 1900) { y2 = 1900; m2 = 1; }
        if (y2 > 2200) { y2 = 2200; m2 = 12; }
        u->calYear = y2;
        u->calMonth = m2;
        InvalidateRect(u->hwnd, NULL, TRUE);
    }
}

// ---------------------------------------------------------------------------
// 颜色选择器：十六进制文本 <-> COLORREF + 系统调色板

static COLORREF s_custColors[16] =
{
    RGB(244, 67, 54), RGB(233, 30, 99), RGB(156, 39, 176), RGB(63, 81, 181),
    RGB(33, 150, 243), RGB(0, 188, 212), RGB(0, 150, 136), RGB(76, 175, 80),
    RGB(255, 193, 7), RGB(255, 152, 0), RGB(255, 87, 34), RGB(121, 85, 72),
    RGB(96, 125, 139), RGB(0, 0, 0), RGB(255, 255, 255), RGB(58, 110, 165)
};

static void ColorToHex(COLORREF c, char* out, size_t cap)
{
    if (out == NULL || cap == 0)
        return;
    sprintf_s(out, cap, "#%02X%02X%02X", GetRValue(c), GetGValue(c), GetBValue(c));
}

static BOOL ParseHexColor(const char* text, COLORREF* out)
{
    if (text == NULL || out == NULL)
        return FALSE;
    const char* p = text;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '#') p++;
    else if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) p += 2;
    size_t n = strlen(p);
    unsigned int r = 0, g = 0, b = 0;
    if (n >= 8)
    {
        unsigned int a = 0;
        if (sscanf_s(p, "%2x%2x%2x%2x", &a, &r, &g, &b) != 4) return FALSE;
    }
    else if (n >= 6)
    {
        if (sscanf_s(p, "%2x%2x%2x", &r, &g, &b) != 3) return FALSE;
    }
    else
    {
        return FALSE;
    }
    *out = RGB(r, g, b);
    return TRUE;
}

static BOOL PickSystemColor(HWND owner, COLORREF* color)
{
    if (color == NULL)
        return FALSE;
    CHOOSECOLORW cc;
    ZeroMemory(&cc, sizeof(cc));
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = owner;
    cc.rgbResult = *color;
    cc.lpCustColors = s_custColors;
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (!ChooseColorW(&cc))
        return FALSE;
    *color = cc.rgbResult;
    return TRUE;
}

static void ApplyColorValue(CUnit* u, COLORREF color)
{
    if (u == NULL || u->kind != K_COLORPICKER)
        return;
    u->prop.colorValue = color;
    ClampProps(u);
    InvalidateRect(u->hwnd, NULL, TRUE);
    char hex[16];
    ColorToHex(u->prop.colorValue, hex, sizeof(hex));
    FireEvent(u, 0, 0, NULL, hex);
    if (u->bridgeId)
        BridgeSet(u, P_COLOR_VALUE, (INT)u->prop.colorValue, "");
}

// -----------------------------------------------------------------------
// 颜色选择器的“自定义取色面板”和“屏幕取色”

static CUnit*   s_cpUnit = NULL;
static HWND     s_cpWnd = NULL;
static COLORREF s_cpColor = RGB(0, 0, 0);
static ATOM     s_cpClass = 0;

static CUnit*   s_pickUnit = NULL;
static HWND     s_pickWnd = NULL;
static HBITMAP  s_pickBmp = NULL;
static HDC      s_pickDC = NULL;
static INT      s_pickX = 0, s_pickY = 0, s_pickW = 0, s_pickH = 0;
static ATOM     s_pickClass = 0;

INT ColorPickerPalette(CUnit* u, COLORREF* out, INT max)
{
    INT n = 0;
    const char* p = u ? u->prop.colorPresets : "";
    char tok[16];
    INT o = 0;
    while (p != NULL && *p && n < max)
    {
        char ch = *p++;
        if (ch == '\n' || ch == '\r' || ch == ' ' || ch == '\t' || ch == ',' || ch == ';')
        {
            if (o > 0)
            {
                tok[o] = 0;
                COLORREF c;
                if (ParseHexColor(tok, &c)) out[n++] = c;
                o = 0;
            }
        }
        else if (o < (INT)sizeof(tok) - 1)
        {
            tok[o++] = ch;
        }
    }
    if (o > 0 && n < max)
    {
        tok[o] = 0;
        COLORREF c;
        if (ParseHexColor(tok, &c)) out[n++] = c;
    }
    if (n == 0)
    {
        for (INT i = 0; i < 16 && n < max; i++)
            out[n++] = s_custColors[i];
    }
    return n;
}

static void ColorPanelSetEdits(HWND panel)
{
    if (panel == NULL) return;
    WCHAR w[8];
    for (INT i = 0; i < 3; i++)
    {
        INT v = (i == 0) ? GetRValue(s_cpColor) : (i == 1 ? GetGValue(s_cpColor) : GetBValue(s_cpColor));
        HWND e = GetDlgItem(panel, 100 + i);
        if (e != NULL)
        {
            wsprintfW(w, L"%d", v);
            SetWindowTextW(e, w);
        }
    }
    InvalidateRect(panel, NULL, TRUE);
}

static COLORREF ColorPanelReadEdits(HWND panel)
{
    if (panel == NULL) return s_cpColor;
    INT r = GetDlgItemInt(panel, 100, NULL, FALSE);
    INT g = GetDlgItemInt(panel, 101, NULL, FALSE);
    INT b = GetDlgItemInt(panel, 102, NULL, FALSE);
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    return RGB(r, g, b);
}

static void ScreenPickFinish(BOOL apply, COLORREF color)
{
    if (s_pickWnd != NULL)
    {
        HWND w = s_pickWnd;
        s_pickWnd = NULL;
        DestroyWindow(w);
    }
    if (s_pickBmp != NULL) { DeleteObject(s_pickBmp); s_pickBmp = NULL; }
    if (s_pickDC != NULL) { DeleteDC(s_pickDC); s_pickDC = NULL; }
    CUnit* u = s_pickUnit;
    s_pickUnit = NULL;
    ReleaseCapture();
    if (apply && u != NULL)
        ApplyColorValue(u, color);
}

static LRESULT CALLBACK ScreenPickProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_SETCURSOR:
        SetCursor(LoadCursor(NULL, IDC_CROSS));
        return TRUE;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        if (s_pickDC != NULL)
            BitBlt(dc, 0, 0, s_pickW, s_pickH, s_pickDC, 0, 0, SRCCOPY);
        RECT bar = { 0, 0, s_pickW, 52 };
        HBRUSH bb = CreateSolidBrush(RGB(48, 48, 48));
        FillRect(dc, &bar, bb);
        DeleteObject(bb);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        RECT tr = { 0, 12, s_pickW, 44 };
        const wchar_t* hint = L"单击取屏幕颜色，Esc / 右键取消";
        DrawTextW(dc, hint, -1, &tr, DT_CENTER | DT_SINGLELINE);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONUP:
    {
        POINT pt;
        GetCursorPos(&pt);
        COLORREF c = RGB(0, 0, 0);
        if (s_pickDC != NULL)
            c = GetPixel(s_pickDC, pt.x - s_pickX, pt.y - s_pickY);
        ScreenPickFinish(TRUE, c);
        return 0;
    }
    case WM_RBUTTONUP:
        ScreenPickFinish(FALSE, 0);
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE)
        {
            ScreenPickFinish(FALSE, 0);
            return 0;
        }
        break;
    case WM_DESTROY:
        s_pickWnd = NULL;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void StartScreenPick(CUnit* u)
{
    if (u == NULL || u->kind != K_COLORPICKER)
        return;
    if (s_pickWnd != NULL)
        ScreenPickFinish(FALSE, 0);

    // 先抓屏，再盖全屏窗口：窗口里画的是抓到的画面，取色时从抓屏位图取像素。
    s_pickX = GetSystemMetrics(SM_XVIRTUALSCREEN);
    s_pickY = GetSystemMetrics(SM_YVIRTUALSCREEN);
    s_pickW = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    s_pickH = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (s_pickW <= 0 || s_pickH <= 0)
        return;

    HDC screen = GetDC(NULL);
    s_pickDC = CreateCompatibleDC(screen);
    s_pickBmp = CreateCompatibleBitmap(screen, s_pickW, s_pickH);
    HGDIOBJ old = SelectObject(s_pickDC, s_pickBmp);
    BitBlt(s_pickDC, 0, 0, s_pickW, s_pickH, screen, s_pickX, s_pickY, SRCCOPY);
    SelectObject(s_pickDC, old);
    ReleaseDC(NULL, screen);

    if (s_pickClass == 0)
    {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = ScreenPickProc;
        wc.hInstance = SelfModule();
        wc.hCursor = LoadCursor(NULL, IDC_CROSS);
        wc.lpszClassName = L"ELWPColorPick";
        s_pickClass = RegisterClassExW(&wc);
    }

    s_pickUnit = u;
    s_pickWnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"ELWPColorPick", L"",
                                WS_POPUP | WS_VISIBLE, s_pickX, s_pickY, s_pickW, s_pickH,
                                NULL, NULL, SelfModule(), NULL);
    if (s_pickWnd == NULL)
    {
        ScreenPickFinish(FALSE, 0);
        return;
    }
    ShowWindow(s_pickWnd, SW_SHOW);
    UpdateWindow(s_pickWnd);
    SetForegroundWindow(s_pickWnd);
    SetFocus(s_pickWnd);
    SetCapture(s_pickWnd);
}

static void StartScreenPick(CUnit* u);

static LRESULT CALLBACK ColorPanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect(dc, &rc, GetSysColorBrush(COLOR_WINDOW));
        CUnit* u = s_cpUnit;
        COLORREF pal[16];
        INT n = ColorPickerPalette(u, pal, 16);
        for (INT i = 0; i < n; i++)
        {
            INT x = 8 + (i % 8) * 26;
            INT y = 8 + (i / 8) * 26;
            RECT r = { x, y, x + 20, y + 20 };
            HBRUSH b = CreateSolidBrush(pal[i]);
            FillRect(dc, &r, b);
            DeleteObject(b);
            FrameRect(dc, &r, (HBRUSH)GetStockObject(GRAY_BRUSH));
        }
        RECT pv = { 240, 8, 312, 44 };
        HBRUSH pb = CreateSolidBrush(s_cpColor);
        FillRect(dc, &pv, pb);
        DeleteObject(pb);
        FrameRect(dc, &pv, (HBRUSH)GetStockObject(GRAY_BRUSH));
        char hex[16];
        ColorToHex(s_cpColor, hex, sizeof(hex));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(40, 40, 40));
        RECT tr = { 240, 46, 312, 64 };
        DrawTextA(dc, hex, -1, &tr, DT_CENTER | DT_SINGLELINE);
        const char* labels[3] = { "R", "G", "B" };
        INT lx[3] = { 8, 72, 136 };
        for (INT i = 0; i < 3; i++)
            TextOutA(dc, lx[i], 77, labels[i], 1);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONUP:
    {
        INT x = GET_X_LPARAM(lp);
        INT y = GET_Y_LPARAM(lp);
        if (x >= 8 && y >= 8)
        {
            INT col = (x - 8) / 26;
            INT row = (y - 8) / 26;
            INT idx = row * 8 + col;
            COLORREF pal[16];
            INT n = ColorPickerPalette(s_cpUnit, pal, 16);
            if (col >= 0 && col < 8 && row >= 0 && row < 2 && idx < n)
            {
                COLORREF c = pal[idx];
                CUnit* u = s_cpUnit;
                s_cpUnit = NULL;
                DestroyWindow(hwnd);
                s_cpWnd = NULL;
                if (u != NULL) ApplyColorValue(u, c);
            }
        }
        return 0;
    }
    case WM_COMMAND:
    {
        INT id = LOWORD(wp);
        switch (id)
        {
        case 1:   // 屏幕取色
        {
            CUnit* u = s_cpUnit;
            s_cpUnit = NULL;
            DestroyWindow(hwnd);
            s_cpWnd = NULL;
            StartScreenPick(u);
            return 0;
        }
        case 2:   // 系统调色板
        {
            COLORREF c = s_cpColor;
            if (PickSystemColor(hwnd, &c))
            {
                s_cpColor = c;
                ColorPanelSetEdits(hwnd);
            }
            return 0;
        }
        case 3:   // 确定
        {
            CUnit* u = s_cpUnit;
            COLORREF c = ColorPanelReadEdits(hwnd);
            s_cpUnit = NULL;
            DestroyWindow(hwnd);
            s_cpWnd = NULL;
            if (u != NULL) ApplyColorValue(u, c);
            return 0;
        }
        case 4:   // 取消
            s_cpUnit = NULL;
            DestroyWindow(hwnd);
            s_cpWnd = NULL;
            return 0;
        }
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        s_cpWnd = NULL;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void OpenColorPanel(CUnit* u)
{
    if (u == NULL || u->kind != K_COLORPICKER || u->design)
        return;
    if (s_cpWnd != NULL)
    {
        DestroyWindow(s_cpWnd);
        s_cpWnd = NULL;
    }
    s_cpUnit = u;
    s_cpColor = u->prop.colorValue;

    if (s_cpClass == 0)
    {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = ColorPanelProc;
        wc.hInstance = SelfModule();
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.lpszClassName = L"ELWPColorPanel";
        s_cpClass = RegisterClassExW(&wc);
    }

    RECT wr;
    GetWindowRect(u->hwnd, &wr);
    HWND panel = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"ELWPColorPanel", L"",
                                 WS_POPUP | WS_BORDER, wr.left, wr.bottom + 2, 320, 140,
                                 NULL, NULL, SelfModule(), NULL);
    if (panel == NULL)
        return;
    s_cpWnd = panel;

    static const WCHAR* kBtn[4] = { L"屏幕取色", L"系统调色板", L"确定", L"取消" };
    INT bx[4] = { 8, 104, 210, 258 };
    INT bw[4] = { 90, 100, 42, 46 };
    for (INT i = 0; i < 4; i++)
    {
        HWND b = CreateWindowExW(0, L"BUTTON", kBtn[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                 bx[i], 104, bw[i], 26, panel, (HMENU)(INT_PTR)(i + 1),
                                 SelfModule(), NULL);
        if (b) SendMessageW(b, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    }
    INT ex[3] = { 20, 84, 148 };
    for (INT i = 0; i < 3; i++)
    {
        HWND e = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                 WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_CENTER,
                                 ex[i], 70, 44, 22, panel, (HMENU)(INT_PTR)(100 + i),
                                 SelfModule(), NULL);
        if (e) SendMessageW(e, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    }
    ColorPanelSetEdits(panel);
    ShowWindow(panel, SW_SHOW);
    UpdateWindow(panel);
    SetForegroundWindow(panel);
}


static void EnsureTipChild(CUnit* u)
{
    if (u == NULL || u->design || u->tipHwnd != NULL)
        return;
    u->tipHwnd = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_LEFT | SS_NOPREFIX,
                                 0, 0, 10, 10, u->hwnd, (HMENU)(UINT_PTR)9, SelfModule(), NULL);
    if (u->tipHwnd == NULL)
        return;
    UpdateTipChild(u);
}

static void UpdateTipChild(CUnit* u)
{
    if (u == NULL)
        return;
    if (u->tipHwnd == NULL)
    {
        EnsureTipChild(u);
        return;
    }
    if (u->editFont != NULL) { DeleteObject(u->editFont); u->editFont = NULL; }
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    lf.lfHeight = -u->prop.fontSize;
    lf.lfWeight = u->prop.fontBold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = u->prop.fontItalic ? TRUE : FALSE;
    lf.lfUnderline = u->prop.fontUnderline ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lstrcpyW(lf.lfFaceName, L"Microsoft YaHei");
    u->editFont = CreateFontIndirectW(&lf);
    if (u->editFont != NULL)
        SendMessageW(u->tipHwnd, WM_SETFONT, (WPARAM)u->editFont, TRUE);
    WCHAR w[512];
    w[0] = 0;
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.text, -1, w, 512);
    SetWindowTextW(u->tipHwnd, w);
    ShowWindow(u->tipHwnd, (!u->design && !u->bridgeReady && u->prop.tipVisible) ? SW_SHOW : SW_HIDE);
    PositionTipChild(u);
}

static void UncheckRadioSiblings(CUnit* self){
    if (self == NULL || self->kind != K_RADIO)
        return;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        CUnit* o = s_units[i];
        if (o == self || o->kind != K_RADIO)
            continue;
        if (o->formId != self->formId || o->bindParent != self->bindParent)
            continue;
        if (o->prop.pageIndex != self->prop.pageIndex)
            continue;
        if (!o->prop.checkedState)
            continue;
        o->prop.checkedState = 0;
        if (o->checkHwnd != NULL)
            SendMessageA(o->checkHwnd, BM_SETCHECK, BST_UNCHECKED, 0);
    }
    Unlock();
}

static void UpdateLoadingTimer(CUnit* u);

static void UpdateLoadingTimer(CUnit* u)
{
    if (u == NULL || u->hwnd == NULL)
        return;
    if (u->kind == K_LOADING && u->prop.spinPlaying)
    {
        if (u->timer != 2)
        {
            if (u->timer != 0)
                KillTimer(u->hwnd, u->timer);
            SetTimer(u->hwnd, 2, 33, NULL);
            u->timer = 2;
        }
    }
    else if (u->timer == 2)
    {
        KillTimer(u->hwnd, 2);
        u->timer = 0;
    }
}

static void UpdateNotifyTimer(CUnit* u)
{
    if (u == NULL || u->kind != K_NOTIFY || u->hwnd == NULL)
        return;
    if (u->visible && u->prop.notifyAutoClose > 0)
    {
        if (u->timer != 3)
        {
            if (u->timer != 0)
                KillTimer(u->hwnd, u->timer);
            SetTimer(u->hwnd, 3, (UINT)u->prop.notifyAutoClose, NULL);
            u->timer = 3;
        }
    }
    else if (u->timer == 3)
    {
        KillTimer(u->hwnd, 3);
        u->timer = 0;
    }
}

void NotifySetVisible(CUnit* u, BOOL show)
{
    if (u == NULL || u->kind != K_NOTIFY || u->hwnd == NULL)
        return;
    u->visible = show ? TRUE : FALSE;
    ShowWindow(u->hwnd, show ? SW_SHOW : SW_HIDE);
    if (u->bridgeId)
        BridgeVisibility(u, u->visible);
    UpdateNotifyTimer(u);
}

static BOOL SetPropValue(CUnit* u, INT idx, PUNIT_PROPERTY_VALUE v)
{    if (u == NULL || v == NULL)
        return FALSE;

    INT pid = PropIdForIndex(u->kind, idx);
    INT ival = 0;
    const char* text = NULL;
    BOOL needRepaint = TRUE;

    switch (pid)
    {
    case P_TITLE:
        text = v->m_szText;
        CopyApiText(u->prop.title, sizeof(u->prop.title), text);
        SetWindowTextMode(u->hwnd, u->prop.title);
        break;
    case P_TEXT:
        text = v->m_szText;
        CopyApiText(u->prop.text, sizeof(u->prop.text), text);
        SetWindowTextMode(u->hwnd, u->prop.text);
        break;
    case P_MENU_ITEMS:
        text = v->m_szText;
        CopyApiText(u->prop.menuItems, sizeof(u->prop.menuItems), text);
        break;
    case P_BG:             u->prop.bg = v->m_clr;            ival = (INT)v->m_clr; break;
    case P_FG:             u->prop.fg = v->m_clr;            ival = (INT)v->m_clr; break;
    case P_BORDER:         u->prop.border = v->m_clr;        ival = (INT)v->m_clr; break;
    case P_MENU_BG:        u->prop.menuBg = v->m_clr;        ival = (INT)v->m_clr; break;
    case P_MENU_FG:        u->prop.menuFg = v->m_clr;        ival = (INT)v->m_clr; break;
    case P_EFFECT_COLOR:
        u->prop.effectColor = v->m_clr;
        u->prop.effectAlpha = 255;
        ival = (INT)v->m_clr;
        break;
    case P_RADIUS:         u->prop.radius = v->m_int;        ival = v->m_int; break;
    case P_PADDING:        u->prop.padding = v->m_int;       ival = v->m_int; break;
    case P_FONTSIZE:       u->prop.fontSize = v->m_int;      ival = v->m_int; break;
    case P_MENU_FONT:      u->prop.menuFontSize = v->m_int;  ival = v->m_int; break;
    case P_MENU_RADIUS:    u->prop.menuRadius = v->m_int;    ival = v->m_int; break;
    case P_EFFECT:         u->prop.effect = v->m_int;        ival = v->m_int; break;
    case P_EFFECT_BLUR:    u->prop.effectBlur = v->m_int;    ival = v->m_int; break;
    case P_EFFECT_DEPTH:   u->prop.effectDepth = v->m_int;   ival = v->m_int; break;
    case P_EFFECT_DIR:     u->prop.effectDir = v->m_int;     ival = v->m_int; break;
    case P_EFFECT_OPACITY: u->prop.effectOpacity = v->m_int; ival = v->m_int; break;
    case P_ENABLED:        u->prop.enabled = v->m_bool ? 1 : 0; ival = u->prop.enabled; break;
    case P_BORDERLESS:     u->prop.borderless = v->m_bool ? 1 : 0; ival = u->prop.borderless; break;
    case P_ANIMATE:        u->prop.animate = v->m_bool ? 1 : 0; ival = u->prop.animate; break;
    case P_HIDE_HOST:
        u->prop.hideHost = v->m_bool ? 1 : 0;
        ival = u->prop.hideHost;
        ApplyHostVisibility(u);
        break;
    case P_IMAGE:
        text = v->m_szText;
        CopyApiText(u->prop.imageFile, sizeof(u->prop.imageFile), text);
        // 有底图时关闭窗口效果，避免阴影/发光/模糊叠在图片上
        if (u->prop.imageFile[0] != 0)
        {
            u->prop.effect = EF_NONE;
            if (u->bridgeId)
                BridgeSet(u, P_EFFECT, EF_NONE, NULL);
        }
        break;
    case P_IMAGE_MODE:     u->prop.imageMode = v->m_int;     ival = v->m_int; break;
    case P_MOVABLE:        u->prop.movable = v->m_bool ? 1 : 0; ival = u->prop.movable; break;
    case P_BTN_MIN:        u->prop.btnMin = v->m_bool ? 1 : 0; ival = u->prop.btnMin; break;
    case P_BTN_MAX:        u->prop.btnMax = v->m_bool ? 1 : 0; ival = u->prop.btnMax; break;
    case P_BTN_CLOSE:      u->prop.btnClose = v->m_bool ? 1 : 0; ival = u->prop.btnClose; break;
    case P_DPI_SCALE:      u->prop.dpiScale = v->m_bool ? 1 : 0; ival = u->prop.dpiScale; break;
    case P_MENU_ORIENT:    u->prop.menuOrient = (u->prop.menuOrient & ~1) | (v->m_int ? 1 : 0); ival = u->prop.menuOrient; break;
    case P_MENU_IMAGE:
        text = v->m_szText;
        CopyApiText(u->prop.menuImage, sizeof(u->prop.menuImage), text);
        break;
    case P_MENU_IMAGE_MODE: u->prop.menuImageMode = v->m_int; ival = u->prop.menuImageMode; break;
    case P_MENU_OPACITY:    u->prop.menuOpacity = v->m_int; ival = u->prop.menuOpacity; break;
    case P_MENU_BLUR:       u->prop.menuBlur = v->m_bool ? 1 : 0; ival = u->prop.menuBlur; break;
    case P_MENU_IN_TITLE:   u->prop.menuOrient = (u->prop.menuOrient & ~2) | (v->m_bool ? 2 : 0); ival = (u->prop.menuOrient & 2) ? 1 : 0; break;
    case P_SOLID_REGION:    u->prop.solidRegion = v->m_bool ? 1 : 0; ival = u->prop.solidRegion; break;
    case P_SOLID_RADIUS:    u->prop.solidRadius = v->m_int; ival = u->prop.solidRadius; break;
    case P_SOLID_TOPLINE:   u->prop.solidTopLine = v->m_bool ? 1 : 0; ival = u->prop.solidTopLine; break;
    case P_PACKET_ENABLED:  u->prop.packetEnabled = v->m_bool ? 1 : 0; ival = u->prop.packetEnabled; break;
    case P_PACKET_PORT:     u->prop.packetPort = v->m_int; ival = u->prop.packetPort; break;
    case P_PROXY_ENABLED:
        u->prop.proxyEnabled = v->m_bool ? 1 : 0;
        ival = u->prop.proxyEnabled;
        ProxyApply(u);
        break;
    case P_PROXY_LISTEN:
        u->prop.proxyListen = v->m_int;
        ival = u->prop.proxyListen;
        ProxyApply(u);
        break;
    case P_PROXY_HOST:
        text = v->m_szText;
        CopyApiText(u->prop.proxyHost, sizeof(u->prop.proxyHost), text);
        ProxyApply(u);
        break;
    case P_PROXY_TARGET_PORT:
        u->prop.proxyTargetPort = v->m_int;
        ival = u->prop.proxyTargetPort;
        ProxyApply(u);
        break;
    case P_WEB_WS_CAPTURE:
        u->prop.webWsCapture = v->m_bool ? 1 : 0;
        ival = u->prop.webWsCapture;
        if (u->bridgeId) BridgeSet(u, P_WEB_WS_CAPTURE, ival, "");
        break;
    case P_WEB_WS_RULES:
        text = v->m_szText;
        CopyApiText(u->prop.webWsRules, sizeof(u->prop.webWsRules), text);
        if (u->bridgeId) BridgeSet(u, P_WEB_WS_RULES, 0, u->prop.webWsRules);
        break;
    case P_ICON:
        text = v->m_szText;
        CopyApiText(u->prop.iconFile, sizeof(u->prop.iconFile), text);
        break;
    case P_SPIN_STYLE:   u->prop.spinStyle = v->m_int; ival = u->prop.spinStyle; break;
    case P_SPIN_WIDTH:   u->prop.spinWidth = v->m_int; ival = u->prop.spinWidth; break;
    case P_SPIN_RADIUS:  u->prop.spinRadius = v->m_int; ival = u->prop.spinRadius; break;
    case P_SPIN_SPEED:   u->prop.spinSpeed = v->m_int; ival = u->prop.spinSpeed; break;
    case P_SPIN_AUTO:    u->prop.spinAuto = v->m_bool ? 1 : 0; ival = u->prop.spinAuto; break;
    case P_SPIN_PLAYING: u->prop.spinPlaying = v->m_bool ? 1 : 0; ival = u->prop.spinPlaying; break;
    case P_STATUS_RIGHT:
        text = v->m_szText;
        CopyApiText(u->prop.statusRight, sizeof(u->prop.statusRight), text);
        break;
    case P_NOTIFY_TYPE:      u->prop.notifyType = v->m_int; ival = u->prop.notifyType; break;
    case P_NOTIFY_ICON:
        text = v->m_szText;
        CopyApiText(u->prop.notifyIcon, sizeof(u->prop.notifyIcon), text);
        break;
    case P_NOTIFY_CLOSABLE:  u->prop.notifyClosable = v->m_bool ? 1 : 0; ival = u->prop.notifyClosable; break;
    case P_NOTIFY_AUTOCLOSE: u->prop.notifyAutoClose = v->m_int > 0 ? v->m_int : 0; ival = u->prop.notifyAutoClose; if (u->kind == K_NOTIFY) UpdateNotifyTimer(u); break;
    case P_TRAY_ICON:
        text = v->m_szText;
        CopyApiText(u->prop.trayIcon, sizeof(u->prop.trayIcon), text);
        if (u->kind == K_TRAY) TrayApply(u);
        break;
    case P_TRAY_TIP:
        text = v->m_szText;
        CopyApiText(u->prop.trayTip, sizeof(u->prop.trayTip), text);
        if (u->kind == K_TRAY) TrayApply(u);
        break;
    case P_TRAY_MENU:
        text = v->m_szText;
        CopyApiText(u->prop.trayMenu, sizeof(u->prop.trayMenu), text);
        break;
    case P_TRAY_VISIBLE:
        u->prop.trayVisible = v->m_bool ? 1 : 0;
        ival = u->prop.trayVisible;
        if (u->kind == K_TRAY) TrayApply(u);
        break;
    case P_TOOL_ICON_SIZE: u->prop.toolIconSize = v->m_int; ival = u->prop.toolIconSize; break;
    case P_TOOL_SHOWTEXT:  u->prop.toolShowText = v->m_bool ? 1 : 0; ival = u->prop.toolShowText; break;
    case P_TOOL_ORIENT:    u->prop.toolOrient = v->m_int ? 1 : 0; ival = u->prop.toolOrient; break;
    case P_TOOL_SPACING:   u->prop.toolSpacing = v->m_int; ival = u->prop.toolSpacing; break;
    case P_SHAPE_TYPE:     u->prop.shapeType = v->m_int; ival = u->prop.shapeType; break;
    case P_SHAPE_FILL:     u->prop.shapeFill = v->m_clr; ival = (INT)v->m_clr; break;
    case P_SHAPE_STROKE:   u->prop.shapeStroke = v->m_clr; ival = (INT)v->m_clr; break;
    case P_SHAPE_STROKE_W: u->prop.shapeStrokeWidth = v->m_int; ival = u->prop.shapeStrokeWidth; break;
    case P_SHAPE_PATH:
        text = v->m_szText;
        CopyApiText(u->prop.shapePath, sizeof(u->prop.shapePath), text);
        break;
    case P_SHAPE_LINE_DIR: u->prop.shapeLineDir = v->m_int; ival = u->prop.shapeLineDir; break;
    case P_SHAPE_OPACITY:  u->prop.shapeOpacity = v->m_int; ival = u->prop.shapeOpacity; break;
    case P_MEDIA_FILE:
        text = v->m_szText;
        CopyApiText(u->prop.mediaFile, sizeof(u->prop.mediaFile), text);
        if (u->bridgeId) BridgeSet(u, 900, 0, u->prop.mediaFile);
        break;
    case P_MEDIA_AUTOPLAY:    u->prop.mediaAutoplay = v->m_bool ? 1 : 0; ival = u->prop.mediaAutoplay; break;
    case P_MEDIA_LOOP:        u->prop.mediaLoop = v->m_bool ? 1 : 0; ival = u->prop.mediaLoop; break;
    case P_MEDIA_MUTE:        u->prop.mediaMute = v->m_bool ? 1 : 0; ival = u->prop.mediaMute; break;
    case P_MEDIA_VOLUME:      u->prop.mediaVolume = v->m_int; ival = u->prop.mediaVolume; break;
    case P_MEDIA_CONTROLS:    u->prop.mediaControls = v->m_bool ? 1 : 0; ival = u->prop.mediaControls; break;
    case P_MEDIA_FRAMEMODE:   u->prop.mediaFrameMode = v->m_bool ? 1 : 0; ival = u->prop.mediaFrameMode; break;
    case P_MEDIA_STRETCH:     u->prop.mediaStretch = v->m_int; ival = u->prop.mediaStretch; break;
    case P_MEDIA_TIME:
        u->prop.mediaTime = v->m_int > 0 ? v->m_int : 0; ival = u->prop.mediaTime;
        if (u->bridgeId) BridgeSet(u, 904, u->prop.mediaTime, "");
        break;
    case P_MEDIA_FRAME:
        u->prop.mediaFrame = v->m_int > 0 ? v->m_int : 0; ival = u->prop.mediaFrame;
        if (u->bridgeId) BridgeSet(u, 905, u->prop.mediaFrame, "");
        break;
    case P_MEDIA_DURATION: u->prop.mediaDuration = v->m_int; ival = u->prop.mediaDuration; break;
    case P_MEDIA_FRAMES:   u->prop.mediaFrames = v->m_int; ival = u->prop.mediaFrames; break;
    case P_MEDIA_TRANSPARENT: u->prop.mediaTransparent = v->m_bool ? 1 : 0; ival = u->prop.mediaTransparent; break;
    case P_WEB_URL:
        text = v->m_szText;
        CopyApiText(u->prop.webUrl, sizeof(u->prop.webUrl), text);
        if (u->bridgeId) BridgeSet(u, 1000, 0, u->prop.webUrl);
        break;
    case P_WEB_DEVTOOLS:
        u->prop.webDevTools = v->m_bool ? 1 : 0;
        ival = u->prop.webDevTools;
        if (u->bridgeId) BridgeSet(u, P_WEB_DEVTOOLS, ival, "");
        break;
    case P_WEB_USERDATA:
        text = v->m_szText;
        CopyApiText(u->prop.webUserData, sizeof(u->prop.webUserData), text);
        break;
    case P_WEB_CAPTURE:
        u->prop.webCapture = v->m_bool ? 1 : 0;
        ival = u->prop.webCapture;
        if (u->bridgeId) BridgeSet(u, P_WEB_CAPTURE, ival, "");
        break;
    case P_WEB_FILTER:
        text = v->m_szText;
        CopyApiText(u->prop.webFilter, sizeof(u->prop.webFilter), text);
        if (u->bridgeId) BridgeSet(u, P_WEB_FILTER, 0, u->prop.webFilter);
        break;
    case P_WEB_REDIRECT:
        text = v->m_szText;
        CopyApiText(u->prop.webRedirect, sizeof(u->prop.webRedirect), text);
        if (u->bridgeId) BridgeSet(u, P_WEB_REDIRECT, 0, u->prop.webRedirect);
        break;
    case P_WEB_INTERCEPT:
        u->prop.webIntercept = v->m_bool ? 1 : 0;
        ival = u->prop.webIntercept;
        if (u->bridgeId) BridgeSet(u, P_WEB_INTERCEPT, ival, "");
        break;
    case P_WEB_INJECT:
        text = v->m_szText;
        CopyApiText(u->prop.webInject, sizeof(u->prop.webInject), text);
        if (u->bridgeId) BridgeSet(u, 1008, 0, u->prop.webInject);
        break;
    case P_WIN_TRANSPARENT:
        u->prop.winTransparent = v->m_bool ? 1 : 0;
        ival = u->prop.winTransparent;
        break;
    case P_WEB_RADIUS:
        u->prop.webRadius = v->m_int;
        ival = u->prop.webRadius;
        if (u->bridgeId) BridgeSet(u, 1016, u->prop.webRadius, "");
        break;
    case P_DRAW_PEN:       u->prop.drawPen = (INT)v->m_clr; ival = u->prop.drawPen; break;
    case P_DRAW_WIDTH:     u->prop.drawWidth = v->m_int;     ival = u->prop.drawWidth; break;
    case P_DRAW_MODE:      u->prop.drawMode = v->m_int;      ival = u->prop.drawMode; break;
    case P_DRAW_READONLY:  u->prop.drawReadonly = v->m_bool ? 1 : 0; ival = u->prop.drawReadonly; break;
    case P_CHART_TYPE:     u->prop.chartType = v->m_int; ival = u->prop.chartType; break;
    case P_CHART_DATA:
        text = v->m_szText;
        CopyApiText(u->prop.chartData, sizeof(u->prop.chartData), text);
        break;
    case P_CHART_TITLE:
        text = v->m_szText;
        CopyApiText(u->prop.chartTitle, sizeof(u->prop.chartTitle), text);
        break;
    case P_CHART_LEGEND:   u->prop.chartLegend = v->m_bool ? 1 : 0; ival = u->prop.chartLegend; break;
    case P_CHART_VALUES:   u->prop.chartValues = v->m_bool ? 1 : 0; ival = u->prop.chartValues; break;
    case P_CHART_GRID:     u->prop.chartGrid = v->m_bool ? 1 : 0; ival = u->prop.chartGrid; break;
    case P_CHART_COLOR1:   u->prop.chartColor1 = v->m_clr; ival = (INT)v->m_clr; break;
    case P_CHART_COLOR2:   u->prop.chartColor2 = v->m_clr; ival = (INT)v->m_clr; break;
    case P_CHART_COLOR3:   u->prop.chartColor3 = v->m_clr; ival = (INT)v->m_clr; break;
    case P_ANIM_TARGET:    u->prop.animTarget = v->m_int; ival = u->prop.animTarget; break;
    case P_ANIM_PROP:      u->prop.animProp = v->m_int; ival = u->prop.animProp; break;
    case P_ANIM_FROM:      u->prop.animFrom = v->m_double; break;
    case P_ANIM_TO:        u->prop.animTo = v->m_double; break;
    case P_ANIM_DURATION:  u->prop.animDuration = v->m_int; ival = u->prop.animDuration; break;
    case P_ANIM_DELAY:     u->prop.animDelay = v->m_int; ival = u->prop.animDelay; break;
    case P_ANIM_EASING:    u->prop.animEasing = v->m_int; ival = u->prop.animEasing; break;
    case P_ANIM_LOOP:      u->prop.animLoop = v->m_bool ? 1 : 0; ival = u->prop.animLoop; break;
    case P_ANIM_AUTOREVERSE: u->prop.animAutoReverse = v->m_bool ? 1 : 0; ival = u->prop.animAutoReverse; break;
    case P_ANIM_AUTOSTART: u->prop.animAutoStart = v->m_bool ? 1 : 0; ival = u->prop.animAutoStart; break;
    case P_TRANS_TARGET:   u->prop.transTarget = v->m_int; ival = u->prop.transTarget; break;
    case P_TRANS_ROTATE:   u->prop.transRotate = v->m_double; break;
    case P_TRANS_SCALEX:   u->prop.transScaleX = v->m_double; break;
    case P_TRANS_SCALEY:   u->prop.transScaleY = v->m_double; break;
    case P_TRANS_TRANSLATEX: u->prop.transTranslateX = v->m_double; break;
    case P_TRANS_TRANSLATEY: u->prop.transTranslateY = v->m_double; break;
    case P_TRANS_SKEWX:    u->prop.transSkewX = v->m_double; break;
    case P_TRANS_SKEWY:    u->prop.transSkewY = v->m_double; break;
    case P_TRANS_ORIGINX:  u->prop.transOriginX = v->m_double; break;
    case P_TRANS_ORIGINY:  u->prop.transOriginY = v->m_double; break;
    case P_TRANS_AUTOAPPLY:u->prop.transAutoApply = v->m_bool ? 1 : 0; ival = u->prop.transAutoApply; break;
    case P_FLASH_URL:
        text = v->m_szText;
        CopyApiText(u->prop.flashUrl, sizeof(u->prop.flashUrl), text);
        break;
    case P_FLASH_ENGINE:   u->prop.flashEngine = v->m_int; ival = u->prop.flashEngine; break;
    case P_FLASH_AUTOPLAY: u->prop.flashAutoplay = v->m_bool ? 1 : 0; ival = u->prop.flashAutoplay; break;
    case P_FLASH_LOOP:     u->prop.flashLoop = v->m_bool ? 1 : 0; ival = u->prop.flashLoop; break;
    case P_FLASH_SCALE:    u->prop.flashScale = v->m_int; ival = u->prop.flashScale; break;
    case P_FLASH_CONTROLS: u->prop.flashControls = v->m_bool ? 1 : 0; ival = u->prop.flashControls; break;
    case P_FLASH_MUTE:     u->prop.flashMute = v->m_bool ? 1 : 0; ival = u->prop.flashMute; break;
    case P_FLASH_FULLSCREEN: u->prop.flashFullscreen = v->m_bool ? 1 : 0; ival = u->prop.flashFullscreen; break;
    case P_FLASH_RUFFLE_DIR:
        text = v->m_szText;
        CopyApiText(u->prop.flashRuffleDir, sizeof(u->prop.flashRuffleDir), text);
        break;
    case P_FLASH_VARS:
        text = v->m_szText;
        CopyApiText(u->prop.flashVars, sizeof(u->prop.flashVars), text);
        break;
    case P_FLASH_REDIRECT:
        text = v->m_szText;
        CopyApiText(u->prop.flashRedirect, sizeof(u->prop.flashRedirect), text);
        break;
    case P_FLASH_MENU:     u->prop.flashMenu = v->m_bool ? 1 : 0; ival = u->prop.flashMenu; break;
    case P_FLASH_MOVIE_DATA:
        text = v->m_szText;
        CopyApiText(u->prop.flashMovieData, sizeof(u->prop.flashMovieData), text);
        break;
    case P_FLASH_SCRIPT_ACCESS: u->prop.flashScriptAccess = v->m_int; ival = u->prop.flashScriptAccess; break;
    case P_FLASH_SW_REMOTE:
        text = v->m_szText;
        CopyApiText(u->prop.flashSwRemote, sizeof(u->prop.flashSwRemote), text);
        break;
    case P_FLASH_EMBED_MOVIE: u->prop.flashEmbedMovie = v->m_bool ? 1 : 0; ival = u->prop.flashEmbedMovie; break;
    case P_FLASH_DEVICE_FONT: u->prop.flashDeviceFont = v->m_bool ? 1 : 0; ival = u->prop.flashDeviceFont; break;
    case P_FLASH_BASE:
        text = v->m_szText;
        CopyApiText(u->prop.flashBase, sizeof(u->prop.flashBase), text);
        break;
    case P_FLASH_SALIGN:
        text = v->m_szText;
        CopyApiText(u->prop.flashSAlign, sizeof(u->prop.flashSAlign), text);
        break;
    case P_FLASH_WMODE:    u->prop.flashWMode = v->m_int; ival = u->prop.flashWMode; break;
    case P_FLASH_ALIGN_MODE: u->prop.flashAlignMode = v->m_int; ival = u->prop.flashAlignMode; break;
    case P_FLASH_QUALITY:  u->prop.flashQuality = v->m_int; ival = u->prop.flashQuality; break;
    case P_FLASH_CURRENT_FRAME: u->prop.flashCurrentFrame = v->m_int; ival = u->prop.flashCurrentFrame; break;
    case P_FLASH_PLAYING:  u->prop.flashPlaying = v->m_bool ? 1 : 0; ival = u->prop.flashPlaying; break;
    case P_FLASH_TAB_ORDER: u->prop.flashTabOrder = v->m_int; ival = u->prop.flashTabOrder; break;
    case P_FLASH_BGCOLOR:  u->prop.flashBgColor = v->m_clr; ival = (INT)v->m_clr; break;
    case P_LIST_ITEMS:
        if (BindingActive(u))
            BindingUnbind(u);
        text = v->m_szText;
        CopyApiText(u->prop.listItems, sizeof(u->prop.listItems), text);
        ClearVirtualView(u);
        if (u->kind == K_DATASET)
        {
            // 设计期/属性面板直接改「项目」：丢掉旧动态行，重新按属性文本初始化。
            DataSetDispose(u);
            RefreshBoundViews(u);
        }
        break;
    case P_LIST_SELECTED: u->prop.listSelected = v->m_int; ival = u->prop.listSelected; break;
    case P_LIST_MULTI:    u->prop.listMulti = v->m_bool ? 1 : 0; ival = u->prop.listMulti; break;
    case P_LIST_SCROLL:   u->prop.listScroll = v->m_bool ? 1 : 0; ival = u->prop.listScroll; break;
    case P_VIEW_COLUMNS:
        text = v->m_szText;
        CopyApiText(u->prop.viewColumns, sizeof(u->prop.viewColumns), text);
        // 手动改列定义即退出「自动列」，否则下一次刷新会被数据集合覆盖。
        u->prop.bindAutoColumns = 0;
        if (u->kind == K_DATASET)
            RefreshBoundViews(u);
        break;
    case P_VIEW_MODE:     u->prop.viewMode = v->m_int; ival = u->prop.viewMode; break;
    case P_TABLE_ALT_BG:  u->prop.tableAltBg = v->m_clr; ival = (INT)v->m_clr; break;
    case P_TABLE_EDITABLE: u->prop.tableEditable = v->m_bool ? 1 : 0; ival = u->prop.tableEditable; break;
    case P_TABLE_ROWNO:    u->prop.tableRowNo = v->m_bool ? 1 : 0; ival = u->prop.tableRowNo; break;
    case P_PAGER_MODE:     u->prop.pagerMode = v->m_int; ival = u->prop.pagerMode; break;
    case P_PAGER_PAGE:     u->prop.pagerPage = v->m_int; ival = u->prop.pagerPage; break;
    case P_PAGER_SIZE:     u->prop.pagerSize = v->m_int; ival = u->prop.pagerSize; break;
    case P_PAGER_TOTAL:    u->prop.pagerTotal = v->m_int; ival = u->prop.pagerTotal; break;
    case P_PAGER_PAGES:    u->prop.pagerPages = v->m_int; ival = u->prop.pagerPages; break;
    case P_MENU_ALIGN:      u->prop.menuOrient = (u->prop.menuOrient & ~0x30) | ((v->m_int & 3) << 4); ival = (u->prop.menuOrient >> 4) & 3; break;
    case P_MENU_MODE:
        u->prop.menuMode = v->m_int ? 1 : 0;
        ival = u->prop.menuMode;
        break;
    case P_CONTEXT_TARGET:
    {
        HWND h = (HWND)(INT_PTR)v->m_int;
        CUnit* target = h ? UnitByHwnd(h) : NULL;
        u->prop.ctxTargetFormId = target ? target->formId : 0;
        u->prop.ctxTargetUnitId = target ? target->unitId : 0;
        ival = target ? (INT)(INT_PTR)target->hwnd : 0;
        break;
    }
    case P_CONTEXT_TARGET_ID:
    {
        INT id = v->m_int;
        u->prop.ctxTargetFormId = id > 0 ? u->formId : 0;
        u->prop.ctxTargetUnitId = id > 0 ? (DWORD)id : 0;
        CUnit* target = UnitByIds(u->prop.ctxTargetFormId, u->prop.ctxTargetUnitId);
        ival = (INT)u->prop.ctxTargetUnitId;
        if (u->bridgeId)
            BridgeSet(u, P_CONTEXT_TARGET, target ? (INT)(INT_PTR)target->hwnd : 0, "");
        break;
    }
    case P_FONT_NAME:
        text = v->m_szText;
        CopyApiText(u->prop.fontName, sizeof(u->prop.fontName), text);
        break;
    case P_FONT_BOLD:      u->prop.fontBold = v->m_bool ? 1 : 0; ival = u->prop.fontBold; break;
    case P_FONT_ITALIC:    u->prop.fontItalic = v->m_bool ? 1 : 0; ival = u->prop.fontItalic; break;
    case P_FONT_UNDERLINE: u->prop.fontUnderline = v->m_bool ? 1 : 0; ival = u->prop.fontUnderline; break;
    case P_TEXT_ALIGN:     u->prop.textAlign = v->m_int; ival = u->prop.textAlign; break;
    case P_TEXT_VALIGN:    u->prop.textValign = v->m_int; ival = u->prop.textValign; break;
    case P_GRID_COLS:
        text = v->m_szText;
        CopyApiText(u->prop.gridCols, sizeof(u->prop.gridCols), text);
        break;
    case P_GRID_ROWS:
        text = v->m_szText;
        CopyApiText(u->prop.gridRows, sizeof(u->prop.gridRows), text);
        break;
    case P_GRID_GAP_X:     u->prop.gridGapX = v->m_int; ival = u->prop.gridGapX; break;
    case P_GRID_GAP_Y:     u->prop.gridGapY = v->m_int; ival = u->prop.gridGapY; break;
    case P_STACK_ORIENT:   u->prop.stackOrient = v->m_int ? 1 : 0; ival = u->prop.stackOrient; break;
    case P_STACK_SPACING:  u->prop.stackSpacing = v->m_int; ival = u->prop.stackSpacing; break;
    case P_STACK_STRETCH:  u->prop.stackStretch = v->m_bool ? 1 : 0; ival = u->prop.stackStretch; break;
    case P_WRAP_ORIENT:    u->prop.wrapOrient = v->m_int ? 1 : 0; ival = u->prop.wrapOrient; break;
    case P_WRAP_GAP_X:     u->prop.wrapGapX = v->m_int; ival = u->prop.wrapGapX; break;
    case P_WRAP_GAP_Y:     u->prop.wrapGapY = v->m_int; ival = u->prop.wrapGapY; break;
    case P_DOCK_EDGE:      u->prop.dockEdge = v->m_int; ival = u->prop.dockEdge; break;
    case P_TAB_INDEX:
        u->prop.tabIndex = v->m_int;
        if (u->prop.tabIndex < 0) u->prop.tabIndex = 0;
        ival = u->prop.tabIndex;
        if (u->kind == K_TABS)
            ApplyTabPageChildren(u);
        break;
    case P_TAB_ITEMS:      text = v->m_szText; CopyApiText(u->prop.tabItems, sizeof(u->prop.tabItems), text); break;
    case P_PAGE:
    {
        INT known = RecallPage(u->formId, u->unitId);
        if (known < 0)
            known = LoadPageFromRegistry(u->formId, u->unitId);
        INT want = v->m_int;
        if (want < 0) want = 0;
        if (want == 0 && known > 0 && GetTickCount() - u->bornTick < 2000)
        {
            ival = u->prop.pageIndex;
            break;
        }
        u->prop.pageIndex = want;
        ival = u->prop.pageIndex;
        RememberPage(u->formId, u->unitId, u->prop.pageIndex);
        if (u->bindParent != NULL && u->bindParent->kind == K_TABS)
            ApplyTabPageChildren(u->bindParent);
        else
        {
            CUnit* tab = FindOwnerTab(u);
            if (tab != NULL)
                ApplyTabPageChildren(tab);
        }
        break;
    }
    case P_TAB_HEADER_POS: u->prop.tabHeaderPos = v->m_int; ival = u->prop.tabHeaderPos; break;
    case P_TAB_TEXT_VERT:  u->prop.tabTextVert = v->m_int ? 1 : 0; ival = u->prop.tabTextVert; break;
    case P_TAB_HIDE_HEAD:  u->prop.tabHideHeader = v->m_bool ? 1 : 0; ival = u->prop.tabHideHeader; break;
    case P_TAB_HEADER_BG:  u->prop.tabHeaderBg = v->m_clr; ival = (INT)v->m_clr; break;
    case P_TAB_HEADER_SEL: u->prop.tabHeaderSel = v->m_clr; ival = (INT)v->m_clr; break;
    case P_TAB_HEADER_FG:  u->prop.tabHeaderFg = v->m_clr; ival = (INT)v->m_clr; break;
    case P_TAB_HEADER_IMG: text = v->m_szText; CopyApiText(u->prop.tabImageFile, sizeof(u->prop.tabImageFile), text); break;
    case P_TAB_PAGE_BG:    u->prop.tabPageBg = v->m_clr; ival = (INT)v->m_clr; break;
    case P_TAB_DEF_COLORS: u->prop.tabDefaultColors = v->m_bool ? 1 : 0; ival = u->prop.tabDefaultColors; break;
    case P_TAB_HEADER_W:   u->prop.tabHeaderW = v->m_int; ival = u->prop.tabHeaderW; break;
    case P_TAB_HEADER_H:   u->prop.tabHeaderH = v->m_int; ival = u->prop.tabHeaderH; break;
    case P_TAB_NAV:        u->prop.tabHeaderNav = v->m_bool ? 1 : 0; ival = u->prop.tabHeaderNav; break;
    case P_TRANSPARENT_BG: u->prop.labelTransparent = v->m_bool ? 1 : 0; ival = u->prop.labelTransparent; break;
    case P_LABEL_BORDERLESS: u->prop.labelBorderless = v->m_bool ? 1 : 0; ival = u->prop.labelBorderless; break;
    case P_BORDER_WIDTH:   u->prop.labelBorderWidth = v->m_int; ival = u->prop.labelBorderWidth; break;
    case P_LABEL_FROST:    u->prop.labelFrost = v->m_bool ? 1 : 0; ival = u->prop.labelFrost; break;
    case P_FROST_BLUR:     u->prop.labelFrostBlur = v->m_int; ival = u->prop.labelFrostBlur; break;
    case P_TAB_MANAGE:
        if (v->m_bool)
            EditTabItems(u);
        ival = 0;
        break;
    case P_EXPANDED:       u->prop.expanded = v->m_bool ? 1 : 0; ival = u->prop.expanded; break;
    case P_GRID_ROW:       u->prop.gridRow = v->m_int; ival = u->prop.gridRow; break;
    case P_GRID_COL:       u->prop.gridCol = v->m_int; ival = u->prop.gridCol; break;
    case P_GRID_ROWSPAN:   u->prop.gridRowSpan = v->m_int; ival = u->prop.gridRowSpan; break;
    case P_GRID_COLSPAN:   u->prop.gridColSpan = v->m_int; ival = u->prop.gridColSpan; break;
    case P_EDIT_HINT:
        text = v->m_szText;
        CopyApiText(u->prop.editHint, sizeof(u->prop.editHint), text);
        break;
    case P_EDIT_MULTILINE: u->prop.editMultiline = v->m_bool ? 1 : 0; ival = u->prop.editMultiline; break;
    case P_EDIT_READONLY:  u->prop.editReadOnly = v->m_bool ? 1 : 0; ival = u->prop.editReadOnly; break;
    case P_EDIT_MAXLEN:    u->prop.editMaxLength = v->m_int; ival = u->prop.editMaxLength; break;
    case P_PWD_CHAR:
        text = v->m_szText;
        CopyApiText(u->prop.passwordChar, sizeof(u->prop.passwordChar), text);
        break;
    case P_CHECKED:        u->prop.checkedState = v->m_bool ? 1 : 0; ival = u->prop.checkedState;
        if (u->kind == K_RADIO && u->prop.checkedState && u->bridgeId == 0)
            UncheckRadioSiblings(u);
        break;
    case P_CHECKED_BG:     u->prop.checkedBg = v->m_clr; ival = (INT)v->m_clr; break;
    case P_CHECKED_FG:     u->prop.checkedFg = v->m_clr; ival = (INT)v->m_clr; break;
    case P_SEL_INDEX:      u->prop.selectedIndex = v->m_int; ival = u->prop.selectedIndex; break;
    case P_COMBO_ITEMS:
        text = v->m_szText;
        CopyApiText(u->prop.comboItems, sizeof(u->prop.comboItems), text);
        break;
    case P_EDITABLE:       u->prop.comboEditable = v->m_bool ? 1 : 0; ival = u->prop.comboEditable; break;
    case P_NUMBER_VALUE:   u->prop.numberValue = v->m_double; break;
    case P_NUMBER_MIN:     u->prop.numberMin = v->m_double; break;
    case P_NUMBER_MAX:     u->prop.numberMax = v->m_double; break;
    case P_NUMBER_STEP:    u->prop.numberStep = v->m_double; break;
    case P_NUMBER_DECIMALS:u->prop.numberDecimals = v->m_int; ival = u->prop.numberDecimals; break;
    case P_SLIDER_MIN:     u->prop.sliderMin = v->m_double; break;
    case P_SLIDER_MAX:     u->prop.sliderMax = v->m_double; break;
    case P_SLIDER_VALUE:   u->prop.sliderValue = v->m_double; break;
    case P_SLIDER_STEP:    u->prop.sliderStep = v->m_double; break;
    case P_SLIDER_ORIENT:  u->prop.sliderOrient = v->m_int ? 1 : 0; ival = u->prop.sliderOrient; break;
    case P_SLIDER_SHOWVALUE:u->prop.sliderShowValue = v->m_bool ? 1 : 0; ival = u->prop.sliderShowValue; break;
    case P_PROGRESS_MIN:   u->prop.progressMin = v->m_double; break;
    case P_PROGRESS_MAX:   u->prop.progressMax = v->m_double; break;
    case P_PROGRESS_VALUE: u->prop.progressValue = v->m_double; break;
    case P_PROGRESS_ORIENT:u->prop.progressOrient = v->m_int ? 1 : 0; ival = u->prop.progressOrient; break;
    case P_PROGRESS_SHOWTEXT:u->prop.progressShowText = v->m_bool ? 1 : 0; ival = u->prop.progressShowText; break;
    case P_PROGRESS_INDETERMINATE:u->prop.progressIndeterminate = v->m_bool ? 1 : 0; ival = u->prop.progressIndeterminate; break;
    case P_PROGRESS_SYSTEMSTYLE:u->prop.progressSystemStyle = v->m_bool ? 1 : 0; ival = u->prop.progressSystemStyle; break;
    case P_PROGRESS_BGIMAGE:
        text = v->m_szText;
        CopyApiText(u->prop.progressBgImage, sizeof(u->prop.progressBgImage), text);
        break;
    case P_PROGRESS_FILLIMAGE:
        text = v->m_szText;
        CopyApiText(u->prop.progressFillImage, sizeof(u->prop.progressFillImage), text);
        break;
    case P_PROGRESS_THUMBIMAGE:
        text = v->m_szText;
        CopyApiText(u->prop.progressThumbImage, sizeof(u->prop.progressThumbImage), text);
        break;
    case P_PROGRESS_IMAGEMODE:u->prop.progressImageMode = v->m_int ? 1 : 0; ival = u->prop.progressImageMode; break;
    case P_IMAGE_SOURCE:
        text = v->m_szText;
        CopyApiText(u->prop.imageSource, sizeof(u->prop.imageSource), text);
        break;
    case P_IMAGE_ANIM:
        text = v->m_szText;
        CopyApiText(u->prop.imageAnim, sizeof(u->prop.imageAnim), text);
        break;
    case P_LINK_TEXT:
        text = v->m_szText;
        CopyApiText(u->prop.text, sizeof(u->prop.text), text);
        break;
    case P_LINK_URL:
        text = v->m_szText;
        CopyApiText(u->prop.linkUrl, sizeof(u->prop.linkUrl), text);
        break;
    case P_LINK_VISITED:   u->prop.linkVisited = v->m_clr; ival = (INT)v->m_clr; break;
    case P_LINK_HOVER:     u->prop.linkHover = v->m_clr; ival = (INT)v->m_clr; break;
    case P_TIP_TEXT:
        text = v->m_szText;
        CopyApiText(u->prop.text, sizeof(u->prop.text), text);
        break;
    case P_TIP_AUTOHIDE:   u->prop.tipAutoHide = v->m_int; ival = u->prop.tipAutoHide; break;
    case P_TIP_VISIBLE:    u->prop.tipVisible = v->m_bool ? 1 : 0; ival = u->prop.tipVisible; break;
    case P_SEP_ORIENT:     u->prop.sepOrient = v->m_int ? 1 : 0; ival = u->prop.sepOrient; break;
    case P_SEP_THICKNESS:  u->prop.sepThickness = v->m_int; ival = u->prop.sepThickness; break;
    case P_SEP_COLOR:      u->prop.sepColor = v->m_clr; ival = (INT)v->m_clr; break;
    case P_DATE_TEXT:
        text = v->m_szText;
        CopyApiText(u->prop.dateText, sizeof(u->prop.dateText), text);
        break;
    case P_DATE_FORMAT:
        text = v->m_szText;
        CopyApiText(u->prop.dateFormat, sizeof(u->prop.dateFormat), text);
        break;
    case P_DATE_MIN:
        text = v->m_szText;
        CopyApiText(u->prop.dateMin, sizeof(u->prop.dateMin), text);
        break;
    case P_DATE_MAX:
        text = v->m_szText;
        CopyApiText(u->prop.dateMax, sizeof(u->prop.dateMax), text);
        break;
    case P_DATE_SHOWWEEK:  u->prop.dateShowWeek = v->m_bool ? 1 : 0; ival = u->prop.dateShowWeek; break;
    case P_DATE_EDITABLE:  u->prop.dateEditable = v->m_bool ? 1 : 0; ival = u->prop.dateEditable; break;
    case P_CAL_DATE:
        text = v->m_szText;
        CopyApiText(u->prop.calDate, sizeof(u->prop.calDate), text);
        if (u->kind == K_CALENDAR)
            SyncCalendarMonth(u);
        break;
    case P_CAL_MIN:
        text = v->m_szText;
        CopyApiText(u->prop.calMin, sizeof(u->prop.calMin), text);
        break;
    case P_CAL_MAX:
        text = v->m_szText;
        CopyApiText(u->prop.calMax, sizeof(u->prop.calMax), text);
        break;
    case P_CAL_SHOWWEEK:   u->prop.calShowWeek = v->m_bool ? 1 : 0; ival = u->prop.calShowWeek; break;
    case P_CAL_SHOWTODAY:  u->prop.calShowToday = v->m_bool ? 1 : 0; ival = u->prop.calShowToday; break;
    case P_CAL_MODE:       u->prop.calMode = v->m_int; ival = u->prop.calMode; break;
    case P_COLOR_VALUE:    u->prop.colorValue = v->m_clr; ival = (INT)v->m_clr; break;
    case P_COLOR_ALPHA:    u->prop.colorAlpha = v->m_int; ival = u->prop.colorAlpha; break;
    case P_COLOR_SHOWALPHA:u->prop.colorShowAlpha = v->m_bool ? 1 : 0; ival = u->prop.colorShowAlpha; break;
    case P_COLOR_PRESETS:
        text = v->m_szText;
        CopyApiText(u->prop.colorPresets, sizeof(u->prop.colorPresets), text);
        break;
    case P_COLOR_PANEL:    u->prop.colorPanelMode = v->m_bool ? 1 : 0; ival = u->prop.colorPanelMode; break;
    case P_RADIO_GROUP:
        text = v->m_szText;
        CopyApiText(u->prop.radioGroup, sizeof(u->prop.radioGroup), text);
        break;
    case P_BIND_SOURCE:
        BindingBindHandle(u, (HWND)(INT_PTR)v->m_int);
        ival = BindingSourceHwnd(u);
        break;
    case P_BIND_SOURCE_ID:
        BindingBindId(u, v->m_int);
        ival = (INT)u->prop.bindUnitId;
        break;
    case P_BIND_AUTO_COLUMNS:
        u->prop.bindAutoColumns = v->m_bool ? 1 : 0;
        ival = u->prop.bindAutoColumns;
        BindingSync(u);
        break;
    case P_BIND_AUTO_REFRESH:
        u->prop.bindAutoRefresh = v->m_bool ? 1 : 0;
        ival = u->prop.bindAutoRefresh;
        break;
    case P_BIND_PAGER:
        BindingBindPagerHandle(u, (HWND)(INT_PTR)v->m_int);
        ival = BindingPagerHwnd(u);
        break;
    case P_BIND_PAGER_ID:
        BindingBindPagerId(u, v->m_int);
        ival = (INT)u->prop.bindPagerUnitId;
        break;
    default:
        return FALSE;
    }

    ClampProps(u);
    if (u->kind == K_LOADING)
        UpdateLoadingTimer(u);
    if (u->kind == K_LISTBOX && u->listHwnd != NULL)
        UpdateListChild(u);
    if (u->kind == K_LISTVIEW && u->listHwnd != NULL)
        UpdateListChild(u);
    if (u->kind == K_TABLE && u->listHwnd != NULL)
        UpdateListChild(u);
    if (u->kind == K_TREE && u->listHwnd != NULL)
        UpdateListChild(u);

    if (IsEditKind(u->kind))
        UpdateEditChild(u);
    else if (IsCheckKind(u->kind))
        UpdateCheckChild(u);

    if (u->bridgeId != 0)
    {
        if ((pid >= P_NUMBER_VALUE && pid <= P_NUMBER_STEP) ||
            (pid >= P_SLIDER_MIN && pid <= P_SLIDER_STEP) ||
            pid == P_PROGRESS_MIN || pid == P_PROGRESS_MAX || pid == P_PROGRESS_VALUE ||
            pid == P_ANIM_FROM || pid == P_ANIM_TO ||
            (pid >= P_TRANS_ROTATE && pid <= P_TRANS_ORIGINY))
            BridgeSetDouble(u, pid, v->m_double);
        else
            BridgeSet(u, pid, ival, text);
    }
    if (needRepaint && u->hwnd)
        InvalidateRect(u->hwnd, NULL, TRUE);
    return TRUE;
}

// ---------------------------------------------------------------------------
// 宿主窗体显隐

static void ApplyHostVisibility(CUnit* u)
{
    if (u == NULL || u->design || u->kind != K_WINDOW || u->hwnd == NULL)
        return;
    HWND root = GetAncestor(u->hwnd, GA_ROOT);
    if (root == NULL || root == u->hwnd)
        return;

    // 用户明确要求宿主窗体「可视 = 假」：直接隐藏，而不是只被 WPF 盖住。
    if (u->prop.hideHost && u->bridgeReady)
    {
        if (!u->hostHidden)
        {
            s_hostChange++;
            ShowWindow(root, SW_HIDE);
            s_hostChange--;
            u->hostHidden = TRUE;
            BridgeGeometry(u);
            Trace("host hidden root=%p", (void*)root);
        }
    }
    else if (u->hostHidden)
    {
        s_hostChange++;
        ShowWindow(root, SW_SHOW);
        s_hostChange--;
        u->hostHidden = FALSE;
        BridgeGeometry(u);
        Trace("host restored root=%p", (void*)root);
    }
}

static void RestoreHost(CUnit* u)
{
    if (u == NULL || !u->hostHidden)
        return;
    HWND root = GetAncestor(u->hwnd, GA_ROOT);
    if (root && root != u->hwnd)
        ShowWindow(root, SW_SHOW);
    u->hostHidden = FALSE;
}

// ---------------------------------------------------------------------------
// 事件

void FireEvent(CUnit* u, INT eventIndex, INT argCount, const INT* args, const char* gbkText)
{
    if (u == NULL || g_notifySys == NULL)
        return;
    if (argCount < 0)
        argCount = 0;
    if (argCount > MAX_EVENT2_ARG_COUNT)
        argCount = MAX_EVENT2_ARG_COUNT;

    Trace("event form=%lu unit=%lu idx=%d args=%d", u->formId, u->unitId, eventIndex, argCount);

    EVENT_NOTIFY2 ev(u->formId, u->unitId, eventIndex);
    INT n = 0;
    for (; n < argCount; n++)
    {
        ev.m_arg[n].m_inf.m_int = args ? args[n] : 0;
        ev.m_arg[n].m_inf.m_dtDataType = SDT_INT;
        ev.m_arg[n].m_dwState = 0;
    }
    if (gbkText != NULL && n < MAX_EVENT2_ARG_COUNT)
    {
        ev.m_arg[n].m_inf.m_pText = (LPTSTR)gbkText;
        ev.m_arg[n].m_inf.m_dtDataType = SDT_TEXT;
        ev.m_arg[n].m_dwState = 0;
        n++;
    }
    ev.m_nArgCount = n;
    ev.m_blHasRetVal = FALSE;
    ev.m_infRetData.m_dtDataType = _SDT_NULL;
    NotifySys(NRS_EVENT_NOTIFY2, (DWORD)(INT_PTR)&ev, 0);
}

void FireEventBin(CUnit* u, INT eventIndex, INT argCount, const INT* args,
                  const BYTE* data, INT size)
{
    if (u == NULL || g_notifySys == NULL)
        return;
    if (argCount < 0) argCount = 0;
    if (argCount > MAX_EVENT2_ARG_COUNT) argCount = MAX_EVENT2_ARG_COUNT;

    Trace("event-bin form=%lu unit=%lu idx=%d args=%d size=%d",
          u->formId, u->unitId, eventIndex, argCount, size);

    EVENT_NOTIFY2 ev(u->formId, u->unitId, eventIndex);
    INT n = 0;
    for (; n < argCount; n++)
    {
        ev.m_arg[n].m_inf.m_int = args ? args[n] : 0;
        ev.m_arg[n].m_inf.m_dtDataType = SDT_INT;
        ev.m_arg[n].m_dwState = 0;
    }
    LPBYTE bin = NULL;
    if (n < MAX_EVENT2_ARG_COUNT)
    {
        if (size < 0) size = 0;
        bin = (LPBYTE)MakeBin((const char*)data, size);
        ev.m_arg[n].m_inf.m_pBin = bin;
        ev.m_arg[n].m_inf.m_dtDataType = SDT_BIN;
        ev.m_arg[n].m_dwState = 0;
        n++;
    }
    ev.m_nArgCount = n;
    ev.m_blHasRetVal = FALSE;
    ev.m_infRetData.m_dtDataType = _SDT_NULL;
    NotifySys(NRS_EVENT_NOTIFY2, (DWORD)(INT_PTR)&ev, 0);
    if (bin != NULL)
        SysFree(bin);
}

void FireEventNumber(CUnit* u, INT eventIndex, DOUBLE value)
{
    if (u == NULL || g_notifySys == NULL)
        return;
    EVENT_NOTIFY2 ev(u->formId, u->unitId, eventIndex);
    ev.m_arg[0].m_inf.m_double = value;
    ev.m_arg[0].m_inf.m_dtDataType = SDT_DOUBLE;
    ev.m_arg[0].m_dwState = 0;
    ev.m_nArgCount = 1;
    ev.m_blHasRetVal = FALSE;
    ev.m_infRetData.m_dtDataType = _SDT_NULL;
    NotifySys(NRS_EVENT_NOTIFY2, (DWORD)(INT_PTR)&ev, 0);
}

// ---------------------------------------------------------------------------
// 窗口过程

static BOOL EnsureWindowClass()
{
    static BOOL ready = FALSE;
    if (ready)
        return TRUE;

    WNDCLASSEXA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = UnitProc;
    wc.hInstance = SelfModule();
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = ELWP_CLASS_NAME;
    if (RegisterClassExA(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return FALSE;
    ready = TRUE;
    return TRUE;
}

static BOOL PointIn(HWND hwnd, INT x, INT y)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    return x >= rc.left && x < rc.right && y >= rc.top && y < rc.bottom;
}

static COLORREF SampleParentBg(HWND hwnd)
{
    HWND parent = GetParent(hwnd);
    if (parent == NULL)
        return GetSysColor(COLOR_BTNFACE);

    POINT pt = { 2, 2 };
    ClientToScreen(hwnd, &pt);
    ScreenToClient(parent, &pt);

    HDC dc = GetDC(parent);
    if (dc)
    {
        COLORREF c = GetPixel(dc, pt.x, pt.y);
        ReleaseDC(parent, dc);
        if (c != CLR_INVALID)
            return c;
    }
    return GetSysColor(COLOR_BTNFACE);
}

static void HandleBridgeEvent(CUnit* u, EventPacket* p)
{
    if (u == NULL || p == NULL)
        return;

    switch (p->eventId)
    {
    case EV_READY:
        u->bridgeReady = TRUE;
        u->bridgeFailed = FALSE;
        ApplyHostVisibility(u);
        ApplyEditVisibility(u);
        ApplyCheckVisibility(u);
        InvalidateRect(u->hwnd, NULL, TRUE);
        break;

    case EV_FAILED:
        u->bridgeReady = FALSE;
        u->bridgeFailed = TRUE;
        RestoreHost(u);
        ApplyEditVisibility(u);
        ApplyCheckVisibility(u);
        InvalidateRect(u->hwnd, NULL, TRUE);
        break;

    case EV_CLOSE:
        if (u->kind == K_NOTIFY && !u->design)
        {
            NotifySetVisible(u, FALSE);
            FireEvent(u, 1, 0, NULL, NULL);
        }
        else if (u->kind == K_WINDOW && !u->design)
        {
            RestoreHost(u);
            HWND root = GetAncestor(u->hwnd, GA_ROOT);
            if (root && root != u->hwnd)
                PostMessageA(root, WM_CLOSE, 0, 0);
            else
                DestroyWindow(u->hwnd);
        }
        break;

    case EV_CLICK:
        FireEvent(u, E_CLICK, 0, NULL, NULL);
        break;

    case EV_MENU:
        FireEvent(u, E_MENU_CLICK, 1, &p->arg, p->text);
        break;

    case EV_TEXT:
        if (u->kind == K_COLORPICKER)
        {
            COLORREF c;
            if (ParseHexColor(p->text, &c))
                u->prop.colorValue = c;
            ClampProps(u);
            InvalidateRect(u->hwnd, NULL, TRUE);
            char hex[16];
            ColorToHex(u->prop.colorValue, hex, sizeof(hex));
            FireEvent(u, 0, 0, NULL, hex);
            break;
        }
        if (u->kind == K_CALENDAR)
        {
            CopyApiText(u->prop.calDate, sizeof(u->prop.calDate), p->text ? p->text : "");
            ClampProps(u);
            SyncCalendarMonth(u);
            FireEvent(u, 0, 0, NULL, u->prop.calDate);
            break;
        }
        if (u->kind == K_DATE)
        {
            CopyApiText(u->prop.dateText, sizeof(u->prop.dateText), p->text ? p->text : "");
            UpdateDateChild(u);
            FireEvent(u, 0, 0, NULL, u->prop.dateText);
            break;
        }
        if (IsEditKind(u->kind))
        {
            if (g_utf8Mode)
                CopyUtf8(u->prop.text, sizeof(u->prop.text), p->text ? p->text : "");
            else
                CopyGbk(u->prop.text, sizeof(u->prop.text), p->text ? p->text : "");
            if (u->editHwnd != NULL)
            {
                char cur[256];
                cur[0] = 0;
                GetEditText(u, cur, sizeof(cur));
                if (strcmp(cur, u->prop.text) != 0)
                    SetEditText(u, u->prop.text);
            }
            UpdateEditHint(u);
            FireEvent(u, 0, 0, NULL, u->prop.text);
        }
        break;

    case EV_ENTER:
        if (u->kind == K_EDIT || u->kind == K_PASSWORD)
            FireEvent(u, 1, 0, NULL, NULL);
        break;

    case EV_CHECK:
        if (IsCheckKind(u->kind))
        {
            INT state = p->arg ? 1 : 0;
            u->prop.checkedState = state;
            FireEvent(u, 0, 1, &state, NULL);
        }
        break;
    case EV_SELCHANGE:
        if (u->kind == K_COMBO)
        {
            INT index = p->arg;
            u->prop.selectedIndex = index < 0 ? 0 : index;
            FireEvent(u, 0, 1, &u->prop.selectedIndex, NULL);
        }
        else if (u->kind == K_PAGER)
        {
            // WPF 分页条翻页：把页码回写到原生属性，并刷新绑定到该分页条的视图。
            INT page = p->arg;
            INT pages = u->prop.pagerMode != 0
                ? u->prop.pagerPages
                : (u->prop.pagerTotal > 0 && u->prop.pagerSize > 0
                   ? (u->prop.pagerTotal + u->prop.pagerSize - 1) / u->prop.pagerSize : 0);
            if (page < 0) page = 0;
            if (pages > 0 && page >= pages) page = pages - 1;
            u->prop.pagerPage = page;
            if (u->bridgeId)
                BridgeSet(u, P_PAGER_PAGE, page, "");
            RefreshViewsForPager(u);
            FireEvent(u, 0, 1, &page, NULL);
        }
        break;
    case EV_LOAD:
        if (u->kind == K_IMAGE)
            FireEvent(u, 1, 1, &p->arg, NULL);
        break;
    case EV_MEDIA_POS:
        u->prop.mediaTime = p->arg;
        if (p->text != NULL) u->prop.mediaFrame = atoi(p->text);
        if (u->kind == K_MEDIA)
        {
            INT a[2] = { p->arg, u->prop.mediaFrame };
            FireEvent(u, 1, 2, a, NULL);
        }
        break;
    case EV_MEDIA_OPEN:
        u->prop.mediaDuration = p->arg;
        if (p->text != NULL) u->prop.mediaFrames = atoi(p->text);
        if (u->kind == K_MEDIA)
        {
            INT a[2] = { u->prop.mediaDuration, u->prop.mediaFrames };
            FireEvent(u, 0, 2, a, NULL);
        }
        break;
    case EV_MEDIA_END:
        if (u->kind == K_MEDIA)
            FireEvent(u, 2, 0, NULL, NULL);
        break;
    case EV_MEDIA_ERR:
        if (u->kind == K_MEDIA)
            FireEvent(u, 3, 0, NULL, p->text);
        break;
    case EV_WEB_NAV:
        if (u->kind == K_WEB) FireEvent(u, 0, 0, NULL, p->text);
        break;
    case EV_WEB_REQ:
        if (u->kind == K_WEB) FireEvent(u, 1, 0, NULL, p->text);
        break;
    case EV_WEB_RESP:
        if (u->kind == K_WEB) FireEvent(u, 2, 0, NULL, p->text);
        break;
    case EV_WEB_CONSOLE:
        if (u->kind == K_WEB) FireEvent(u, 3, 0, NULL, p->text);
        break;
    case EV_WEB_ERROR:
        if (u->kind == K_WEB) FireEvent(u, 4, 0, NULL, p->text);
        break;
    case EV_WEB_WS_SEND:
        if (u->kind == K_WEB) FireEvent(u, 5, 0, NULL, p->text);
        break;
    case EV_WEB_WS_RECV:
        if (u->kind == K_WEB) FireEvent(u, 6, 0, NULL, p->text);
        break;
    case EV_DRAW_CHANGED:
        if (u->kind == K_DRAW) FireEvent(u, 0, 1, &p->arg, NULL);
        break;
    case EV_CHART_CLICK:
        if (u->kind == K_CHART)
        {
            INT idx = p->arg;
            FireEvent(u, 0, 2, &idx, p->text);
        }
        break;
    case EV_ANIM_DONE:
        if (u->kind == K_ANIM) FireEvent(u, 0, 0, NULL, NULL);
        break;
    case EV_FLASH_LOAD:
        if (u->kind == K_FLASH || u->kind == K_FLASH_PLAYER) FireEvent(u, 0, 0, NULL, p->text);
        break;
    case EV_FLASH_ERROR:
        if (u->kind == K_FLASH || u->kind == K_FLASH_PLAYER) FireEvent(u, 1, 0, NULL, p->text);
        break;
    }
}

static LRESULT CALLBACK UnitProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    CUnit* u = UnitByHwnd(hwnd);

    switch (msg)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        if (u && u->bridgeReady && !u->design)
        {
            // WPF 已经覆盖这个区域；只铺父窗口底色，避免圆角外出现白边。
            HBRUSH b = CreateSolidBrush(u->parentBg);
            FillRect(dc, &rc, b);
            DeleteObject(b);
        }
        else if (u)
        {
            PaintUnit(u, dc, rc);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_WINDOWPOSCHANGED:
        if (u)
        {
            RECT oldRc = u->lastRect;
            RECT newRc;
            if (GetWindowRect(hwnd, &newRc))
            {
                if (u->bridgeId)
                    BridgeGeometry(u);      // 内部会更新 lastRect
                else
                    u->lastRect = newRc;

                if (u->design)
                {
                    if (IsBindContainer(u->kind))
                    {
                        if (!u->movingChildren)
                            MoveBoundChildren(u, oldRc, newRc);
                        if (u->kind == K_TABS)
                            ApplyTabPageChildren(u);
                    }
                    // 单独移动任意组件（含容器）时，更新它相对父容器的偏移；
                    // 被父容器带着移动时（父级 movingChildren）不更新。
                    if (u->bindParent != NULL && !u->bindParent->movingChildren)
                    {
                        RECT pr;
                        if (GetWindowRect(u->bindParent->hwnd, &pr))
                        {
                            RECT cr;
                            if (GetWindowRect(u->hwnd, &cr))
                            {
                                u->bindOffset.x = cr.left - pr.left;
                                u->bindOffset.y = cr.top - pr.top;
                            }
                        }
                    }
                }
            }
        }
        break;

    case WM_SIZE:
        if (u)
        {
            if (u->bridgeId)
                BridgeGeometry(u);
            if (IsEditKind(u->kind))
                PositionEditChild(u);
            if (IsCheckKind(u->kind))
                PositionCheckChild(u);
            if (u->kind == K_COMBO)
                PositionComboChild(u);
            if (u->kind == K_SLIDER)
                PositionTrackChild(u);
            if (u->kind == K_PROGRESS)
                PositionProgressChild(u);
            if (u->kind == K_IMAGE)
                PositionImageChild(u);
            if (u->kind == K_LINK)
                PositionLinkChild(u);
            if (u->kind == K_TIP)
                PositionTipChild(u);
            if (u->kind == K_DATE)
                PositionDateChild(u);
            if (u->kind == K_WINDOW && !u->design && LOWORD(lParam) > 0 && HIWORD(lParam) > 0)
            {
                INT a[2] = { (INT)LOWORD(lParam), (INT)HIWORD(lParam) };
                FireEvent(u, E_SIZE, 2, a, NULL);
            }
        }
        return 0;

    case WM_HSCROLL:
    case WM_VSCROLL:
        if (u != NULL && u->kind == K_SLIDER && u->trackHwnd != NULL &&
            (HWND)lParam == u->trackHwnd)
        {
            INT pos = (INT)SendMessageA(u->trackHwnd, TBM_GETPOS, 0, 0);
            DOUBLE v = pos;
            if (v < u->prop.sliderMin) v = u->prop.sliderMin;
            if (v > u->prop.sliderMax) v = u->prop.sliderMax;
            u->prop.sliderValue = v;
            FireEventNumber(u, 0, v);
            return 0;
        }
        break;

    case WM_COMMAND:
        if (u != NULL && IsCheckKind(u->kind) && u->checkHwnd != NULL &&
            (HWND)lParam == u->checkHwnd && HIWORD(wParam) == BN_CLICKED)
        {
            INT state = SendMessageA(u->checkHwnd, BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0;
            u->prop.checkedState = state;
            if (u->kind == K_RADIO && state)
                UncheckRadioSiblings(u);
            FireEvent(u, 0, 1, &state, NULL);
            return 0;
        }
        if (u != NULL && u->kind == K_LINK && u->linkHwnd != NULL &&
            (HWND)lParam == u->linkHwnd && HIWORD(wParam) == STN_CLICKED)
        {
            OpenLinkUrl(u);
            return 0;
        }
        if (u != NULL && (u->kind == K_LISTBOX || u->kind == K_LISTVIEW || u->kind == K_TABLE || u->kind == K_TREE) && u->listHwnd != NULL &&
            (HWND)lParam == u->listHwnd && HIWORD(wParam) == LBN_SELCHANGE)
        {
            if (u->suppressEditEvent)
                return 0;
            INT sel = (INT)SendMessageA(u->listHwnd, LB_GETCURSEL, 0, 0);
            u->prop.listSelected = sel;
            char text[512] = { 0 };
            ListItemText(u, sel, text, sizeof(text));
            INT args[2] = { sel, 0 };
            FireEvent(u, 0, 2, args, text);
            if (u->bridgeId)
                BridgeSet(u, P_LIST_SELECTED, sel, "");
            return 0;
        }
        if (u != NULL && u->kind == K_COMBO && u->comboHwnd != NULL &&
            (HWND)lParam == u->comboHwnd)
        {
            WORD code = HIWORD(wParam);
            if (code == CBN_SELCHANGE)
            {
                INT sel = (INT)SendMessageA(u->comboHwnd, CB_GETCURSEL, 0, 0);
                u->prop.selectedIndex = sel < 0 ? 0 : sel;
                FireEvent(u, EV_SELCHANGE, 1, &u->prop.selectedIndex, NULL);
            }
            else if (code == CBN_EDITCHANGE && u->prop.comboEditable)
            {
                GetWindowTextMode(u->comboHwnd, u->prop.text, sizeof(u->prop.text));
                FireEvent(u, EV_TEXT, 0, NULL, u->prop.text);
            }
            return 0;
        }
        if (u != NULL && IsEditKind(u->kind) && u->editHwnd != NULL &&
            (HWND)lParam == u->editHwnd && HIWORD(wParam) == EN_CHANGE)
        {
            if (!u->suppressEditEvent)
            {
                char buf[256];
                buf[0] = 0;
                GetEditText(u, buf, sizeof(buf));
                if (u->kind == K_NUMBER)
                {
                    DOUBLE v = atof(buf);
                    if (v < u->prop.numberMin) v = u->prop.numberMin;
                    if (v > u->prop.numberMax) v = u->prop.numberMax;
                    u->prop.numberValue = v;
                    FireEventNumber(u, 0, v);
                    return 0;
                }
                if (g_utf8Mode)
                    CopyUtf8(u->prop.text, sizeof(u->prop.text), buf);
                else
                    CopyGbk(u->prop.text, sizeof(u->prop.text), buf);
                UpdateEditHint(u);
                FireEvent(u, 0, 0, NULL, u->prop.text);
            }
            return 0;
        }
        break;

    case WM_CTLCOLORBTN:
        if (u != NULL && IsCheckKind(u->kind) && u->checkHwnd != NULL &&
            (HWND)lParam == u->checkHwnd)
        {
            HDC dc = (HDC)wParam;
            SetTextColor(dc, u->prop.fg);
            SetBkColor(dc, EditBackColor(u));
            if (u->editBrush == NULL)
                u->editBrush = CreateSolidBrush(EditBackColor(u));
            return (LRESULT)u->editBrush;
        }
        break;

    case WM_CTLCOLORSTATIC:
        if (u != NULL && IsEditKind(u->kind) && u->editHintWnd != NULL &&
            (HWND)lParam == u->editHintWnd)
        {
            HDC dc = (HDC)wParam;
            SetTextColor(dc, RGB(150, 150, 150));
            SetBkColor(dc, EditBackColor(u));
            if (u->editBrush == NULL)
                u->editBrush = CreateSolidBrush(EditBackColor(u));
            return (LRESULT)u->editBrush;
        }
        break;

    case WM_CTLCOLOREDIT:
        if (u != NULL && IsEditKind(u->kind) && u->editHwnd != NULL &&
            (HWND)lParam == u->editHwnd)
        {
            HDC dc = (HDC)wParam;
            SetTextColor(dc, u->prop.fg);
            SetBkColor(dc, EditBackColor(u));
            if (u->editBrush == NULL)
                u->editBrush = CreateSolidBrush(EditBackColor(u));
            return (LRESULT)u->editBrush;
        }
        break;

    case WM_SHOWWINDOW:
        if (u && s_hostChange == 0)
        {
            u->visible = wParam ? TRUE : FALSE;
            if (u->bridgeId && !u->suppressShow)
                BridgeVisibility(u, u->visible);
        }
        break;

    case WM_TIMER:
        if (u && u->kind == K_NOTIFY && wParam == 3)
        {
            KillTimer(hwnd, 3);
            u->timer = 0;
            NotifySetVisible(u, FALSE);
            FireEvent(u, 1, 0, NULL, NULL);   // 关闭
            return 0;
        }
        if (u && u->kind == K_LOADING)
        {
            if (u->prop.spinPlaying)
            {
                int step = u->prop.spinSpeed / 30;
                if (step < 1) step = 1;
                u->spinAngle = (u->spinAngle + step) % 360;
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        // 宿主窗体被拖动时，子窗口不会收到 WM_WINDOWPOSCHANGED；窗口组件负责轮询。
        if (u && u->bridgeId && u->kind == K_WINDOW)
        {
            RECT rc;
            if (GetWindowRect(hwnd, &rc) && !EqualRect(&rc, &u->lastRect))
            {
                u->lastRect = rc;
                BridgeGeometry(u);
            }
        }
        return 0;

    case WM_LBUTTONDOWN:
        if (u)
        {
            SetFocus(hwnd);
            INT x = GET_X_LPARAM(lParam);
            INT y = GET_Y_LPARAM(lParam);

            if (u->kind == K_WINDOW && !u->design && !u->prop.borderless && y < 36)
            {
                if (x >= 0 && HitCloseButton(u, x, y))
                {
                    u->pressed = TRUE;
                    SetCapture(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                }
                else
                {
                    HWND root = GetAncestor(hwnd, GA_ROOT);
                    if (root && root != hwnd)
                    {
                        ReleaseCapture();
                        SendMessageA(root, WM_NCLBUTTONDOWN, HTCAPTION, 0);
                    }
                }
                return 0;
            }

            if (u->kind == K_PAGER)
            {
                int pages = u->prop.pagerMode ? u->prop.pagerPages
                    : (u->prop.pagerTotal > 0 && u->prop.pagerSize > 0
                       ? (u->prop.pagerTotal + u->prop.pagerSize - 1) / u->prop.pagerSize : 0);
                RECT rc;
                GetClientRect(hwnd, &rc);
                if (x < (rc.right - rc.left) / 3 && u->prop.pagerPage > 0)
                    u->prop.pagerPage--;
                else if (x > (rc.right - rc.left) * 2 / 3 && (pages == 0 || u->prop.pagerPage + 1 < pages))
                    u->prop.pagerPage++;
                if (u->bridgeId)
                    BridgeSet(u, P_PAGER_PAGE, u->prop.pagerPage, "");
                FireEvent(u, 0, 1, &u->prop.pagerPage, NULL);
                InvalidateRect(hwnd, NULL, TRUE);
                return 0;
            }
            if (u->kind == K_BUTTON && u->prop.enabled)
            {
                u->pressed = TRUE;
                SetCapture(hwnd);
                InvalidateRect(hwnd, NULL, TRUE);
            }
            else if (u->kind == K_MENU)
            {
                u->hover = TRUE;
                InvalidateRect(hwnd, NULL, TRUE);
            }
        }
        return 0;

    case WM_MOUSEMOVE:
        if (u)
        {
            if (!u->trackingMouse)
            {
                TRACKMOUSEEVENT tme;
                ZeroMemory(&tme, sizeof(tme));
                tme.cbSize = sizeof(tme);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = hwnd;
                if (TrackMouseEvent(&tme))
                    u->trackingMouse = TRUE;
            }
            if (u->kind == K_BUTTON || u->kind == K_MENU)
            {
                INT idx = (u->kind == K_MENU) ? HitMenuItem(u, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)) : -1;
                if (!u->hover || idx != u->hoverIndex)
                {
                    u->hover = TRUE;
                    u->hoverIndex = idx;
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
        }
        return 0;

    case WM_MOUSELEAVE:
        if (u)
        {
            u->trackingMouse = FALSE;
            if (u->hover || u->hoverIndex >= 0)
            {
                u->hover = FALSE;
                u->hoverIndex = -1;
                InvalidateRect(hwnd, NULL, TRUE);
            }
        }
        return 0;

    case WM_LBUTTONUP:
        if (u)
        {
            INT x = GET_X_LPARAM(lParam);
            INT y = GET_Y_LPARAM(lParam);

            if (u->kind == K_WINDOW && u->pressed)
            {
                u->pressed = FALSE;
                ReleaseCapture();
                if (HitCloseButton(u, x, y))
                {
                    RestoreHost(u);
                    HWND root = GetAncestor(hwnd, GA_ROOT);
                    if (root && root != hwnd)
                        PostMessageA(root, WM_CLOSE, 0, 0);
                    else
                        DestroyWindow(hwnd);
                }
                InvalidateRect(hwnd, NULL, TRUE);
                return 0;
            }

            if (u->kind == K_BUTTON)
            {
                BOOL was = u->pressed;
                u->pressed = FALSE;
                if (GetCapture() == hwnd)
                    ReleaseCapture();
                InvalidateRect(hwnd, NULL, TRUE);
                if (was && u->prop.enabled && PointIn(hwnd, x, y))
                    FireEvent(u, E_CLICK, 0, NULL, NULL);
                return 0;
            }

            if (u->kind == K_STATUS && PointIn(hwnd, x, y))
            {
                FireEvent(u, E_CLICK, 0, NULL, NULL);
                return 0;
            }

            if (u->kind == K_TRAY && PointIn(hwnd, x, y))
            {
                FireEvent(u, 0, 0, NULL, NULL);
                return 0;
            }

            if (u->kind == K_SHAPE && PointIn(hwnd, x, y))
            {
                FireEvent(u, 0, 0, NULL, NULL);
                return 0;
            }

            if (u->kind == K_TOOLBAR && PointIn(hwnd, x, y))
            {
                INT idx = ToolbarHitTest(u, x, y);
                if (idx >= 0)
                {
                    char text[512] = { 0 };
                    ToolbarItemText(u, idx, text, sizeof(text));
                    INT a[1] = { idx };
                    FireEvent(u, 0, 1, a, text);
                }
                return 0;
            }

            if (u->kind == K_NOTIFY && PointIn(hwnd, x, y))
            {
                RECT rc;
                GetClientRect(hwnd, &rc);
                if (u->prop.notifyClosable && x > rc.right - 30 && y < 30)
                {
                    NotifySetVisible(u, FALSE);
                    FireEvent(u, 1, 0, NULL, NULL);
                }
                else
                {
                    FireEvent(u, E_CLICK, 0, NULL, NULL);
                }
                return 0;
            }

            if (u->kind == K_CALENDAR && PointIn(hwnd, x, y))
            {
                CalendarClick(u, x, y);
                return 0;
            }

            if (u->kind == K_COLORPICKER && PointIn(hwnd, x, y))
            {
                if (u->prop.colorPanelMode)
                {
                    RECT rcClient;
                    GetClientRect(hwnd, &rcClient);
                    RECT cells[16], pickBtn, sysBtn, preview;
                    INT n = ColorPanelLayout(u, rcClient, cells, &pickBtn, &sysBtn, &preview);
                    COLORREF pal[16];
                    INT pn = ColorPickerPalette(u, pal, 16);
                    POINT pt = { x, y };
                    BOOL handled = FALSE;
                    for (INT i = 0; i < n && i < pn; i++)
                    {
                        if (PtInRect(&cells[i], pt))
                        {
                            ApplyColorValue(u, pal[i]);
                            handled = TRUE;
                            break;
                        }
                    }
                    if (!handled && PtInRect(&pickBtn, pt))
                    {
                        StartScreenPick(u);
                        handled = TRUE;
                    }
                    if (!handled && PtInRect(&sysBtn, pt))
                    {
                        COLORREF c = u->prop.colorValue;
                        HWND root = GetAncestor(hwnd, GA_ROOT);
                        if (PickSystemColor(root ? root : hwnd, &c))
                            ApplyColorValue(u, c);
                        handled = TRUE;
                    }
                    if (!handled)
                        OpenColorPanel(u);   // 预览/RGB 区域：打开详细面板
                    return 0;
                }
                OpenColorPanel(u);
                return 0;
            }

            if ((u->kind == K_PANEL || IsLayoutKind(u->kind) || u->kind == K_BORDER ||
                 u->kind == K_SCROLL || u->kind == K_GROUP || u->kind == K_POPUP || u->kind == K_LABEL) &&
                PointIn(hwnd, x, y))
            {
                FireEvent(u, E_CLICK, 0, NULL, NULL);
                return 0;
            }

            if (u->kind == K_TABS && u->bridgeId == 0 && PointIn(hwnd, x, y))
            {
                INT idx = HitTabHeader(u, x, y);
                if (idx >= 0)
                {
                    u->prop.tabIndex = idx;
                    ApplyTabPageChildren(u);
                    InvalidateRect(hwnd, NULL, TRUE);
                    if (!u->design)
                    {
                        INT a[1] = { idx };
                        FireEvent(u, 0, 1, a, NULL);
                    }
                    return 0;
                }
            }

            if ((u->kind == K_TABS || u->kind == K_EXPAND || u->kind == K_SPLIT) &&
                PointIn(hwnd, x, y))
            {
                INT a[1];
                if (u->kind == K_TABS)        a[0] = u->prop.tabIndex;
                else if (u->kind == K_EXPAND) a[0] = u->prop.expanded;
                else                          a[0] = (INT)u->lastRect.left;
                FireEvent(u, 0, 1, a, NULL);
                return 0;
            }

            if (u->kind == K_MENU)
            {
                INT idx = HitMenuItem(u, x, y);
                char item[256] = { 0 };
                if (idx >= 0 && GetMenuItem(u, idx, item, sizeof(item)))
                {
                    INT a[1] = { idx };
                    FireEvent(u, E_MENU_CLICK, 1, a, item);
                }
                return 0;
            }
        }
        return 0;

    case WM_KEYDOWN:
        if (u && u->kind == K_BUTTON && u->prop.enabled &&
            (wParam == VK_RETURN || wParam == VK_SPACE))
        {
            FireEvent(u, E_CLICK, 0, NULL, NULL);
            return 0;
        }
        if (u && u->kind == K_EDIT && wParam == VK_RETURN)
        {
            FireEvent(u, 1, 0, NULL, NULL);
            return 0;
        }
        if (u && u->kind == K_PASSWORD && wParam == VK_RETURN)
        {
            FireEvent(u, 1, 0, NULL, NULL);
            return 0;
        }
        break;

    case WM_SETCURSOR:
        if (u && (u->kind == K_BUTTON || u->kind == K_MENU) && LOWORD(lParam) == HTCLIENT)
        {
            SetCursor(LoadCursor(NULL, IDC_HAND));
            return TRUE;
        }
        break;

    case WM_GETTEXT:
    {
        if (u == NULL || lParam == 0 || wParam == 0)
            return 0;
        char label[512] = { 0 };
        UnitLabel(u, label, sizeof(label));
        lstrcpynA((char*)lParam, label, (int)wParam);
        return (LRESULT)strlen((char*)lParam);
    }

    case WM_GETTEXTLENGTH:
        if (u)
        {
            char label[512] = { 0 };
            UnitLabel(u, label, sizeof(label));
            return (LRESULT)strlen(label);
        }
        return 0;

    case WU_GET_WND_PTR:
        return u ? (LRESULT)u->eunit : 0;

    case ELWP_MSG_PACKET_EVENT:
    {
        PacketEventPacket* p = (PacketEventPacket*)lParam;
        if (p)
        {
            FireEventBin(p->unit, p->eventIndex, p->argCount, p->args, p->data, p->size);
            if (p->done)
                SetEvent(p->done);
        }
        return 0;
    }

    case ELWP_MSG_EVENT:
    {
        EventPacket* p = (EventPacket*)lParam;
        if (p)
        {
            HandleBridgeEvent(u, p);
            if (p->text)
                free(p->text);
            free(p);
        }
        return 0;
    }

    case WM_APP + 20:   // 托盘图标回调
        if (u)
            TrayOnCallback(u, lParam);
        return 0;

    case WM_APP + 1:    // 兼容旧协议：无文本事件
        if (u)
            FireEvent(u, (INT)wParam, 0, NULL, NULL);
        return 0;

    case WM_CLOSE:
        if (u && !u->design)
        {
            RestoreHost(u);
            HWND root = GetAncestor(hwnd, GA_ROOT);
            if (root && root != hwnd)
            {
                PostMessageA(root, WM_CLOSE, 0, 0);
                return 0;
            }
        }
        break;

    case WM_NCDESTROY:
        if (u)
        {
            RestoreHost(u);
            if (u->viewDataFile[0])
                DeleteFileA(u->viewDataFile);
            u->viewDataFile[0] = 0;
            if (u->dataText) { free(u->dataText); u->dataText = NULL; }
            if (u->kind == K_DATASET)
                DataSetDispose(u);
            if (u->kind == K_TRAY)
                TrayRemove(u);
            if (u->timer)
                KillTimer(hwnd, u->timer);
            // 级联销毁：容器删除时，其绑定子组件一起销毁（支持嵌套）
            for (;;)
            {
                CUnit* child = NULL;
                Lock();
                for (INT i = 0; i < s_count; i++)
                {
                    if (s_units[i] != u && s_units[i]->bindParent == u)
                    {
                        child = s_units[i];
                        break;
                    }
                }
                Unlock();
                if (child == NULL)
                    break;
                DestroyWindow(child->hwnd);
            }
            if (u->kind == K_PROXY)
                ProxyStop(u);
            UnregisterUnit(u);
            if (u->bridgeId)
                BridgeDestroy(u);
            DestroyEditChild(u);
            DestroyCheckChild(u);
            DestroyComboChild(u);
            DestroyTrackChild(u);
            DestroyProgressChild(u);
            DestroyImageChild(u);
            DestroyLinkChild(u);
            DestroyTipChild(u);
            DestroyDateChild(u);
            if (u->eunit && g_notifySys)
                NotifySys(NAS_DELETE_CWND_OBJECT, (DWORD)u->eunit, 0);
            delete u;
        }
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// 创建

static CUnit* FindOwnerWindow(CUnit* child)
{
    if (child == NULL || child->kind == K_WINDOW || child->hwnd == NULL)
        return NULL;

    RECT cr;
    if (!GetWindowRect(child->hwnd, &cr))
        return NULL;
    POINT center = { (cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2 };

    CUnit* best = NULL;
    LONG bestArea = 0;

    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        CUnit* w = s_units[i];
        if (w == child || w->kind != K_WINDOW || w->design || w->bridgeId == 0)
            continue;
        RECT wr;
        if (!GetWindowRect(w->hwnd, &wr))
            continue;
        if (center.x < wr.left || center.x >= wr.right ||
            center.y < wr.top || center.y >= wr.bottom)
            continue;
        LONG area = (wr.right - wr.left) * (wr.bottom - wr.top);
        if (best == NULL || area < bestArea)
        {
            best = w;
            bestArea = area;
        }
    }
    Unlock();
    return best;
}

// 后创建的窗口收编先创建的独立子组件
static void AdoptOrphans(CUnit* win)
{
    if (win == NULL || win->bridgeId == 0 || win->hwnd == NULL)
        return;

    RECT wr;
    if (!GetWindowRect(win->hwnd, &wr))
        return;

    CUnit* list[ELWP_MAX_UNITS];
    INT count = 0;
    Lock();
    for (INT i = 0; i < s_count && count < ELWP_MAX_UNITS; i++)
    {
        CUnit* x = s_units[i];
        if (x == win || x->kind == K_WINDOW || x->design || x->bridgeId == 0 || x->ownerBridge != 0)
            continue;
        list[count++] = x;
    }
    Unlock();

    for (INT i = 0; i < count; i++)
    {
        CUnit* x = list[i];
        RECT xr;
        if (!GetWindowRect(x->hwnd, &xr))
            continue;
        POINT c = { (xr.left + xr.right) / 2, (xr.top + xr.bottom) / 2 };
        if (c.x < wr.left || c.x >= wr.right || c.y < wr.top || c.y >= wr.bottom)
            continue;
        x->ownerBridge = win->bridgeId;
        BridgeAttach(x, win->bridgeId);
        Trace("adopt unit=%p -> window=%p", (void*)x, (void*)win);
    }
}

struct PageMemo { DWORD formId; DWORD unitId; INT page; };
static PageMemo s_pageMemo[512];
static INT s_pageMemoCount = 0;

static void PageIniPath(char* buf, int size)
{
    buf[0] = 0;
    // 优先放到支持库所在目录（随库走，最可靠）
    HMODULE mod = SelfModule();
    if (mod != NULL)
    {
        GetModuleFileNameA(mod, buf, size);
        char* slash = strrchr(buf, '\\\\');
        if (slash != NULL)
        {
            slash[1] = 0;
            lstrcatA(buf, "ELanguageWPF-pages.ini");
            return;
        }
    }
    const char* appdata = getenv("APPDATA");
    if (appdata != NULL && appdata[0] != 0)
        lstrcpynA(buf, appdata, size);
    else
        buf[0] = 0;
    if (buf[0] != 0)
        lstrcatA(buf, "\\ELanguageWPF-pages.ini");
}

static void SavePageToRegistry(DWORD formId, DWORD unitId, INT page)
{
    char path[MAX_PATH];
    PageIniPath(path, MAX_PATH);
    if (path[0] == 0)
        return;
    char key[64];
    char value[16];
    wsprintfA(key, "%u:%u", (unsigned)formId, (unsigned)unitId);
    wsprintfA(value, "%d", page);
    BOOL w = WritePrivateProfileStringA("Pages", key, value, path);
    Trace("savepage %s=%s -> %s ok=%d", key, value, path, w);
}

static INT LoadPageFromRegistry(DWORD formId, DWORD unitId)
{
    char path[MAX_PATH];
    PageIniPath(path, MAX_PATH);
    if (path[0] == 0)
        return -1;
    char key[64];
    wsprintfA(key, "%u:%u", (unsigned)formId, (unsigned)unitId);
    return (INT)GetPrivateProfileIntA("Pages", key, (INT)-1, path);
}
static void RememberPage(DWORD formId, DWORD unitId, INT page)
{
    SavePageToRegistry(formId, unitId, page);
    for (INT i = 0; i < s_pageMemoCount; i++)
    {
        if (s_pageMemo[i].formId == formId && s_pageMemo[i].unitId == unitId)
        {
            s_pageMemo[i].page = page;
            return;
        }
    }
    if (s_pageMemoCount < 512)
    {
        s_pageMemo[s_pageMemoCount].formId = formId;
        s_pageMemo[s_pageMemoCount].unitId = unitId;
        s_pageMemo[s_pageMemoCount].page = page;
        s_pageMemoCount++;
    }
}

static INT RecallPage(DWORD formId, DWORD unitId)
{
    for (INT i = 0; i < s_pageMemoCount; i++)
        if (s_pageMemo[i].formId == formId && s_pageMemo[i].unitId == unitId)
            return s_pageMemo[i].page;
    return -1;
}

static BOOL IsBindContainer(INT kind)
{
    return kind == K_GROUP || kind == K_TABS || kind == K_EXPAND || kind == K_POPUP;
}

static CUnit* FindOwnerTab(CUnit* child)
{
    if (child == NULL || child->kind == K_WINDOW || child->hwnd == NULL)
        return NULL;
    RECT cr;
    if (!GetWindowRect(child->hwnd, &cr))
        return NULL;
    POINT c = { (cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2 };

    CUnit* best = NULL;
    LONG bestArea = 0;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        CUnit* t = s_units[i];
        if (t == child || t->kind != K_TABS || t->hwnd == NULL)
            continue;
        RECT tr;
        if (!GetWindowRect(t->hwnd, &tr))
            continue;
        if (c.x < tr.left || c.x >= tr.right || c.y < tr.top || c.y >= tr.bottom)
            continue;
        LONG area = (tr.right - tr.left) * (tr.bottom - tr.top);
        if (best == NULL || area < bestArea)
        {
            best = t;
            bestArea = area;
        }
    }
    Unlock();
    return best;
}

// 设计期/原生回退：按「页」显示或隐藏标签页内的子组件。
// 运行期有 WPF 时由托管侧按页过滤，这里不重复操作，避免和桥同步打架。
static void ApplyTabPageChildren(CUnit* tab)
{
    if (tab == NULL || tab->kind != K_TABS || tab->hwnd == NULL || tab->bridgeId != 0)
        return;
    RECT tr;
    if (!GetWindowRect(tab->hwnd, &tr))
        return;

    CUnit* list[ELWP_MAX_UNITS];
    INT n = 0;
    Lock();
    for (INT i = 0; i < s_count && n < ELWP_MAX_UNITS; i++)
    {
        CUnit* x = s_units[i];
        if (x == tab || x->kind == K_WINDOW || x->hwnd == NULL)
            continue;
        if (x->bindParent != tab)
        {
            // 兼容“先放组件、后放标签页”的顺序：中心点落在标签页内的组件自动归标签页
            RECT xr;
            if (!GetWindowRect(x->hwnd, &xr))
                continue;
            POINT c = { (xr.left + xr.right) / 2, (xr.top + xr.bottom) / 2 };
            if (xr.left < tr.left || xr.right > tr.right ||
                xr.top < tr.top || xr.bottom > tr.bottom)
                continue;   // 必须完整落在标签页内
            if ((xr.right - xr.left) * (xr.bottom - xr.top) >=
                (tr.right - tr.left) * (tr.bottom - tr.top))
                continue;   // 不能把祖先/同级大容器认领进来
            if (x->bindParent != NULL && x->bindParent->kind != K_GROUP &&
                x->bindParent->kind != K_PANEL && x->bindParent->kind != K_CANVAS &&
                x->bindParent->kind != K_BORDER)
                continue;
            x->bindParent = tab;
            x->bindOffset.x = xr.left - tr.left;
            x->bindOffset.y = xr.top - tr.top;
        }
        list[n++] = x;
    }
    Unlock();

    for (INT i = 0; i < n; i++)
    {
        CUnit* x = list[i];
        INT childPage = x->prop.pageIndex > 0 ? x->prop.pageIndex : 1;
        BOOL show = (childPage == tab->prop.tabIndex + 1) ? TRUE : FALSE;
        if (show != IsWindowVisible(x->hwnd))
        {
            ShowWindow(x->hwnd, show ? SW_SHOW : SW_HIDE);
            InvalidateRect(x->hwnd, NULL, TRUE);
        }
    }
}

static CUnit* FindBindParentAt(CUnit* child)
{
    if (child == NULL || child->kind == K_WINDOW || child->hwnd == NULL)
        return NULL;
    RECT cr;
    if (!GetWindowRect(child->hwnd, &cr))
        return NULL;
    POINT c = { (cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2 };

    CUnit* best = NULL;
    LONG bestArea = 0;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        CUnit* u = s_units[i];
        if (u == child || u->kind == K_WINDOW || !IsBindContainer(u->kind) || u->hwnd == NULL)
            continue;
        RECT ur;
        if (!GetWindowRect(u->hwnd, &ur))
            continue;
        if (c.x < ur.left || c.x >= ur.right || c.y < ur.top || c.y >= ur.bottom)
            continue;
        LONG area = (ur.right - ur.left) * (ur.bottom - ur.top);
        if (best == NULL || area < bestArea)
        {
            best = u;
            bestArea = area;
        }
    }
    Unlock();
    return best;
}

static CUnit* FindBindParent(CUnit* child, CUnit* box, const RECT& boxOld)
{
    if (child == NULL || child->kind == K_WINDOW || child->hwnd == NULL)
        return NULL;
    RECT cr;
    if (!GetWindowRect(child->hwnd, &cr))
        return NULL;
    POINT c = { (cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2 };

    CUnit* best = NULL;
    LONG bestArea = 0;
    Lock();
    for (INT i = 0; i < s_count; i++)
    {
        CUnit* u = s_units[i];
        if (u == child || u->kind == K_WINDOW || !IsBindContainer(u->kind) || u->hwnd == NULL)
            continue;
        RECT ur;
        if (u == box)
            ur = boxOld;            // 容器已经移动过，用旧矩形判断归属
        else if (!GetWindowRect(u->hwnd, &ur))
            continue;
        if (c.x < ur.left || c.x >= ur.right || c.y < ur.top || c.y >= ur.bottom)
            continue;
        LONG area = (ur.right - ur.left) * (ur.bottom - ur.top);
        if (best == NULL || area < bestArea)
        {
            best = u;
            bestArea = area;
        }
    }
    Unlock();
    return best;
}
// 容器移动时把“完整落在旧矩形里”的直接子组件一起平移（分组框/标签页/展开面板/弹出层）。
// 只处理直接子组件：嵌套容器由它自己的窗口过程继续移动其内部组件，避免重复位移。
static void MoveBoundChildren(CUnit* box, const RECT& oldRc, const RECT& newRc)
{
    if (box == NULL || box->hwnd == NULL)
        return;
    // 创建/IDE 初次摆放阶段的临时移动不联动，避免嵌套容器把子组件位置带偏
    if (GetTickCount() - box->bornTick < 800)
        return;

    RECT br;
    if (!GetWindowRect(box->hwnd, &br))
        return;

    CUnit* list[ELWP_MAX_UNITS];
    INT n = 0;
    Lock();
    for (INT i = 0; i < s_count && n < ELWP_MAX_UNITS; i++)
    {
        CUnit* x = s_units[i];
        if (x->bindParent == box && x->kind != K_WINDOW && x->hwnd != NULL)
            list[n++] = x;
    }
    Unlock();

    box->movingChildren = TRUE;
    for (INT i = 0; i < n; i++)
    {
        CUnit* x = list[i];
        RECT xr;
        if (!GetWindowRect(x->hwnd, &xr))
            continue;
        POINT pt = { br.left + x->bindOffset.x, br.top + x->bindOffset.y };
        MapWindowPoints(HWND_DESKTOP, GetParent(x->hwnd), &pt, 1);
        SetWindowPos(x->hwnd, NULL, pt.x, pt.y, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        GetWindowRect(x->hwnd, &x->lastRect);
    }
    box->movingChildren = FALSE;
}
static void BlobFieldGbkToUtf8(char* field, size_t cap)
{
    if (field == NULL || field[0] == 0)
        return;
    char* utf8 = GbkToUtf8Alloc(field);
    if (utf8 != NULL)
    {
        CopyUtf8(field, cap, utf8);
        free(utf8);
    }
}

static void MigrateBlobToUtf8(UnitBlob* p)
{
    if (p == NULL)
        return;
    BlobFieldGbkToUtf8(p->title, sizeof(p->title));
    BlobFieldGbkToUtf8(p->text, sizeof(p->text));
    BlobFieldGbkToUtf8(p->menuItems, sizeof(p->menuItems));
    BlobFieldGbkToUtf8(p->imageFile, sizeof(p->imageFile));
    BlobFieldGbkToUtf8(p->fontName, sizeof(p->fontName));
    BlobFieldGbkToUtf8(p->gridCols, sizeof(p->gridCols));
    BlobFieldGbkToUtf8(p->gridRows, sizeof(p->gridRows));
    BlobFieldGbkToUtf8(p->tabItems, sizeof(p->tabItems));
    BlobFieldGbkToUtf8(p->tabImageFile, sizeof(p->tabImageFile));
    BlobFieldGbkToUtf8(p->editHint, sizeof(p->editHint));
    BlobFieldGbkToUtf8(p->passwordChar, sizeof(p->passwordChar));
    BlobFieldGbkToUtf8(p->radioGroup, sizeof(p->radioGroup));
}

static void LoadBlob(CUnit* u, const BYTE* data, INT size)
{
    if (u == NULL || data == NULL || size < (INT)(sizeof(DWORD) + 2 * sizeof(INT)))
        return;

    const UnitBlob* b = (const UnitBlob*)data;
    if (b->magic != ELWP_MAGIC || b->version < 1 || b->version > ELWP_BLOB_VERSION ||
        b->kind != u->kind)
    {
        Trace("blob ignored magic=0x%08X ver=%d kind=%d", b->magic, b->version, b->kind);
        return;
    }

    INT n = size;
    if (n > (INT)sizeof(UnitBlob))
        n = (INT)sizeof(UnitBlob);
    memcpy(&u->prop, b, n);
    // build 162：旧的「磨砂范围=仅边框」合并为「实体区域=真」
    if ((u->prop.menuOrient & 8) != 0)
    {
        u->prop.solidRegion = 1;
        u->prop.menuOrient &= ~8;
    }
    if (g_utf8Mode && b->version < 17)
        MigrateBlobToUtf8(&u->prop);
    u->prop.magic = ELWP_MAGIC;
    u->prop.version = ELWP_BLOB_VERSION;
    u->prop.kind = u->kind;
    ClampProps(u);
}

static HUNIT CreateUnitCommon(INT kind, LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                              HWND hParentWnd, UINT uID,
                              INT x, INT y, INT cx, INT cy,
                              DWORD dwWinFormID, DWORD dwUnitID, BOOL blInDesignMode)
{
    if (hParentWnd == NULL || !IsWindow(hParentWnd))
        return NULL;
    if (!EnsureWindowClass())
        return NULL;

    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;

    CUnit* u = new CUnit();
    if (u == NULL)
        return NULL;
    ZeroMemory(u, sizeof(CUnit));

    SetDefaults(u, kind);
    u->kind = kind;
    LoadBlob(u, pAllData, nAllDataSize);
    if (u->prop.pageIndex == 0)
    {
        INT remembered = RecallPage(dwWinFormID, dwUnitID);
        if (remembered < 0)
            remembered = LoadPageFromRegistry(dwWinFormID, dwUnitID);
        if (remembered >= 0)
            u->prop.pageIndex = remembered;
    }
    u->design = blInDesignMode ? TRUE : FALSE;
    u->formId = dwWinFormID;
    u->unitId = dwUnitID;
    u->bornTick = GetTickCount();
    u->visible = TRUE;
    u->hoverIndex = -1;

    DWORD style = dwStyle;
    style &= ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME | WS_SYSMENU |
               WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_BORDER | WS_DLGFRAME |
               WS_DISABLED | WS_GROUP | WS_TABSTOP);
    style |= WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS;

    u->hwnd = CreateWindowExA(0, ELWP_CLASS_NAME, "", style,
                              x, y, cx, cy, hParentWnd,
                              (HMENU)(UINT_PTR)uID, SelfModule(), NULL);
    if (u->hwnd == NULL)
    {
        delete u;
        return NULL;
    }

    SetWindowTextMode(u->hwnd, kind == K_BUTTON ? u->prop.text
                         : kind == K_WINDOW ? u->prop.title : "");
    if (kind == K_RECV || kind == K_SEND || kind == K_PROXY)
    {
        // 不可视组件：保留 E 组件对象和消息窗口，但不显示、不进入托管 UI。
        ShowWindow(u->hwnd, SW_HIDE);
        u->visible = FALSE;
    }
    // 窗口组件永远垫在同库其它组件下面；菜单/容器/按钮浮在窗口上方。
    SetWindowPos(u->hwnd, kind == K_WINDOW ? HWND_BOTTOM : HWND_TOP,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    u->parentBg = SampleParentBg(u->hwnd);
    u->bgSampled = TRUE;
    GetWindowRect(u->hwnd, &u->lastRect);
    u->bindParent = (kind == K_WINDOW) ? NULL : FindBindParentAt(u);
    {
        // 新建组件自动归到最近的标签页祖先的当前页（第一页也赋 1）
        CUnit* pageTab = (u->bindParent != NULL && u->bindParent->kind == K_TABS)
                         ? u->bindParent : FindOwnerTab(u);
        if (pageTab != NULL && u->prop.pageIndex == 0 &&
            RecallPage(u->formId, u->unitId) < 0 &&
            LoadPageFromRegistry(u->formId, u->unitId) < 0)
        {
            // 新建（无属性块）取当前页；读取工程时 0 页按第 1 页，避免重启被改成当前页
            if (pAllData == NULL || nAllDataSize < 16)
                u->prop.pageIndex = pageTab->prop.tabIndex + 1;
            else
                u->prop.pageIndex = 1;
            RememberPage(u->formId, u->unitId, u->prop.pageIndex);
        }
    }
    if (u->bindParent != NULL)
    {
        RECT pr;
        if (GetWindowRect(u->bindParent->hwnd, &pr))
        {
            u->bindOffset.x = u->lastRect.left - pr.left;
            u->bindOffset.y = u->lastRect.top - pr.top;
        }
        Trace("bind unit=%p -> parent=%p", (void*)u, (void*)u->bindParent);
    }

    u->eunit = (HUNIT)NotifySys(NAS_CREATE_CWND_OBJECT_FROM_HWND,
                                (DWORD)(UINT_PTR)u->hwnd, 0);
    if (u->eunit == 0)
    {
        if (g_notifySys != NULL)
        {
            Trace("NAS_CREATE_CWND_OBJECT_FROM_HWND failed");
            DestroyWindow(u->hwnd);
            delete u;
            return NULL;
        }
        u->eunit = (HUNIT)(UINT_PTR)u->hwnd;   // 独立测试环境
    }

    RegisterUnit(u);
    if (kind == K_RECV || kind == K_SEND)
        PacketEnsureHook();
    if (kind == K_PROXY)
        ProxyApply(u);

    if (IsEditKind(kind) && !blInDesignMode)
        EnsureEditChild(u);
    if (kind == K_CHECK && !blInDesignMode)
        EnsureCheckChild(u);
    if (kind == K_RADIO && !blInDesignMode)
        EnsureCheckChild(u);
    if (kind == K_TOGGLE && !blInDesignMode)
        EnsureCheckChild(u);
    if (kind == K_COMBO && !blInDesignMode)
        EnsureComboChild(u);
    if (kind == K_SLIDER && !blInDesignMode)
        EnsureTrackChild(u);
    if (kind == K_PROGRESS && !blInDesignMode)
        EnsureProgressChild(u);
    if (kind == K_LISTBOX && !blInDesignMode)
        EnsureListChild(u);
    if (kind == K_LISTVIEW && !blInDesignMode)
        EnsureListChild(u);
    if (kind == K_TABLE && !blInDesignMode)
        EnsureListChild(u);
    if (kind == K_TREE && !blInDesignMode)
        EnsureListChild(u);
    if (kind == K_IMAGE && !blInDesignMode)
        EnsureImageChild(u);
    if (kind == K_LINK && !blInDesignMode)
        EnsureLinkChild(u);
    if (kind == K_TIP && !blInDesignMode)
        EnsureTipChild(u);
    if (kind == K_DATE && !blInDesignMode)
        UpdateDateChild(u);
    if (kind == K_CALENDAR)
        SyncCalendarMonth(u);
    if (kind == K_LOADING)
    {
        u->spinAngle = 0;
        UpdateLoadingTimer(u);
    }

    // 标签页：新组件按「页」显示/隐藏，保证设计期也像选择夹一样分页。
    if (kind != K_WINDOW)
    {
        CUnit* tab = (kind == K_TABS) ? u : FindOwnerTab(u);
        if (tab != NULL)
            ApplyTabPageChildren(tab);
    }

    if (!blInDesignMode && kind != K_RECV && kind != K_SEND && kind != K_PROXY && BridgeStart())
    {
        CUnit* owner = (kind == K_WINDOW) ? NULL : FindOwnerWindow(u);
        INT ownerBridge = owner ? owner->bridgeId : 0;
        BridgeCreate(u, ownerBridge);
        u->ownerBridge = ownerBridge;

        if (kind == K_WINDOW)
        {
            SetTimer(u->hwnd, 1, 100, NULL);
            u->timer = 1;
            AdoptOrphans(u);
        }
    }

    // 数据绑定：数据集合创建后主动刷新绑定到它的视图；视图/分页条创建时
    // 若设计期已填「数据源ID」，这里会立刻解析并同步。
    if (kind == K_DATASET)
        RefreshBoundViews(u);
    else if (IsBindViewKind(kind) || kind == K_PAGER)
        BindingSync(u);

    if (kind == K_MENU)
        SyncContextMenuTarget(u);
    else
        NotifyContextMenusForTarget(u);

    if (kind == K_NOTIFY)
        UpdateNotifyTimer(u);
    if (kind == K_TRAY)
        TrayApply(u);

    InvalidateRect(u->hwnd, NULL, TRUE);
    Trace("create kind=%d design=%d hwnd=%p eunit=%p bridge=%d",
          kind, blInDesignMode, (void*)u->hwnd, (void*)u->eunit, u->bridgeId);
    return u->eunit;
}

static HUNIT WINAPI Create_Window(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                  HWND hParentWnd, UINT uID, HMENU hMenu,
                                  INT x, INT y, INT cx, INT cy,
                                  DWORD dwWinFormID, DWORD dwUnitID,
                                  HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_WINDOW, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Panel(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                 HWND hParentWnd, UINT uID, HMENU hMenu,
                                 INT x, INT y, INT cx, INT cy,
                                 DWORD dwWinFormID, DWORD dwUnitID,
                                 HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_PANEL, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Button(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                  HWND hParentWnd, UINT uID, HMENU hMenu,
                                  INT x, INT y, INT cx, INT cy,
                                  DWORD dwWinFormID, DWORD dwUnitID,
                                  HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_BUTTON, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Menu(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                HWND hParentWnd, UINT uID, HMENU hMenu,
                                INT x, INT y, INT cx, INT cy,
                                DWORD dwWinFormID, DWORD dwUnitID,
                                HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_MENU, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Grid(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                HWND hParentWnd, UINT uID, HMENU hMenu,
                                INT x, INT y, INT cx, INT cy,
                                DWORD dwWinFormID, DWORD dwUnitID,
                                HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_GRID, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Stack(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                 HWND hParentWnd, UINT uID, HMENU hMenu,
                                 INT x, INT y, INT cx, INT cy,
                                 DWORD dwWinFormID, DWORD dwUnitID,
                                 HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_STACK, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Dock(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                HWND hParentWnd, UINT uID, HMENU hMenu,
                                INT x, INT y, INT cx, INT cy,
                                DWORD dwWinFormID, DWORD dwUnitID,
                                HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_DOCK, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Wrap(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                HWND hParentWnd, UINT uID, HMENU hMenu,
                                INT x, INT y, INT cx, INT cy,
                                DWORD dwWinFormID, DWORD dwUnitID,
                                HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_WRAP, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Canvas(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                  HWND hParentWnd, UINT uID, HMENU hMenu,
                                  INT x, INT y, INT cx, INT cy,
                                  DWORD dwWinFormID, DWORD dwUnitID,
                                  HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_CANVAS, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Border(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                  HWND hParentWnd, UINT uID, HMENU hMenu,
                                  INT x, INT y, INT cx, INT cy,
                                  DWORD dwWinFormID, DWORD dwUnitID,
                                  HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_BORDER, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Scroll(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                  HWND hParentWnd, UINT uID, HMENU hMenu,
                                  INT x, INT y, INT cx, INT cy,
                                  DWORD dwWinFormID, DWORD dwUnitID,
                                  HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_SCROLL, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Group(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                 HWND hParentWnd, UINT uID, HMENU hMenu,
                                 INT x, INT y, INT cx, INT cy,
                                 DWORD dwWinFormID, DWORD dwUnitID,
                                 HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_GROUP, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Tabs(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                HWND hParentWnd, UINT uID, HMENU hMenu,
                                INT x, INT y, INT cx, INT cy,
                                DWORD dwWinFormID, DWORD dwUnitID,
                                HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_TABS, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Expand(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                  HWND hParentWnd, UINT uID, HMENU hMenu,
                                  INT x, INT y, INT cx, INT cy,
                                  DWORD dwWinFormID, DWORD dwUnitID,
                                  HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_EXPAND, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Split(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                 HWND hParentWnd, UINT uID, HMENU hMenu,
                                 INT x, INT y, INT cx, INT cy,
                                 DWORD dwWinFormID, DWORD dwUnitID,
                                 HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_SPLIT, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Label(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_LABEL, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Edit(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_EDIT, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Password(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_PASSWORD, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_RichText(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_RICHTEXT, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Check(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_CHECK, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Radio(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_RADIO, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Toggle(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_TOGGLE, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Combo(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_COMBO, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Number(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_NUMBER, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Slider(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_SLIDER, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Progress(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_PROGRESS, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Loading(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_LOADING, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_ListBox(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_LISTBOX, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_ListView(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_LISTVIEW, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Table(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_TABLE, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Tree(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_TREE, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_DataTool(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_DATATOOL, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Pager(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_PAGER, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_DataSet(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_DATASET, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Status(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_STATUS, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Notify(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_NOTIFY, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Tray(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_TRAY, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Toolbar(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_TOOLBAR, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Shape(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_SHAPE, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Media(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_MEDIA, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Web(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_WEB, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Draw(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_DRAW, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Chart(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_CHART, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Anim(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_ANIM, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Trans(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_TRANS, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Flash(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_FLASH, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_FlashPlayer(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_FLASH_PLAYER, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Recv(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_RECV, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Send(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_SEND, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Proxy(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_PROXY, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Image(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_IMAGE, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Link(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_LINK, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Tip(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_TIP, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Separator(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_SEPARATOR, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Date(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_DATE, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Calendar(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_CALENDAR, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_ColorPicker(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle, HWND hParentWnd, UINT uID, HMENU hMenu, INT x, INT y, INT cx, INT cy, DWORD dwWinFormID, DWORD dwUnitID, HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_COLORPICKER, pAllData, nAllDataSize, dwStyle, hParentWnd, uID, x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

static HUNIT WINAPI Create_Popup(LPBYTE pAllData, INT nAllDataSize, DWORD dwStyle,
                                 HWND hParentWnd, UINT uID, HMENU hMenu,
                                 INT x, INT y, INT cx, INT cy,
                                 DWORD dwWinFormID, DWORD dwUnitID,
                                 HWND hDesignWnd, BOOL blInDesignMode)
{
    (void)hMenu; (void)hDesignWnd;
    return CreateUnitCommon(K_POPUP, pAllData, nAllDataSize, dwStyle, hParentWnd, uID,
                            x, y, cx, cy, dwWinFormID, dwUnitID, blInDesignMode);
}

// ---------------------------------------------------------------------------
// 属性接口

static BOOL WINAPI NotifyPropertyChanged(HUNIT hUnit, INT nIndex,
                                         PUNIT_PROPERTY_VALUE pValue, LPTSTR* ppszTip)
{
    __try
    {
        if (ppszTip)
            *ppszTip = NULL;
        CUnit* u = UnitByHandle(hUnit);
        if (u == NULL)
        {
            Trace("setprop unit not found h=%p idx=%d", (void*)hUnit, nIndex);
            return FALSE;
        }
        BOOL ok = SetPropValue(u, nIndex, pValue);
        Trace("setprop idx=%d ok=%d", nIndex, ok);
        return FALSE;   // 本库所有属性都原地生效，不要求重建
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
        if (pValue == NULL)
            return FALSE;
        ZeroMemory(pValue, sizeof(UNIT_PROPERTY_VALUE));
        CUnit* u = UnitByHandle(hUnit);
        if (u == NULL)
            return FALSE;
        return GetPropValue(u, nIndex, pValue);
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
        CUnit* u = UnitByHandle(hUnit);
        if (u == NULL)
            return NULL;

        HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, sizeof(UnitBlob));
        if (h == NULL)
            return NULL;
        void* p = GlobalLock(h);
        if (p)
        {
            u->prop.magic = ELWP_MAGIC;
            u->prop.version = ELWP_BLOB_VERSION;
            u->prop.kind = u->kind;
            memcpy(p, &u->prop, sizeof(UnitBlob));
            GlobalUnlock(h);
        }
        return h;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return NULL;
    }
}

static BOOL WINAPI PropertyUpdateUI(HUNIT hUnit, INT nIndex)
{
    (void)hUnit; (void)nIndex;
    return TRUE;
}

static BOOL WINAPI NeedThisKey(HUNIT hUnit, WORD wKey)
{
    (void)hUnit; (void)wKey;
    return FALSE;
}

static INT WINAPI NotifyReceiver(INT nMsg, DWORD dwParam1, DWORD dwParam2, INT w, INT h)
{
    if (nMsg == NU_GET_CREATE_SIZE_IN_DESIGNER)
    {
        if (dwParam1) *(INT*)dwParam1 = w;
        if (dwParam2) *(INT*)dwParam2 = h;
        return 1;
    }
    return 0;
}

static INT WINAPI Receiver_Window(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 520, 360); }
static INT WINAPI Receiver_Panel(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 200); }
static INT WINAPI Receiver_Button(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 120, 40); }
static INT WINAPI Receiver_Menu(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 36); }
static INT WINAPI Receiver_Grid(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 340, 240); }
static INT WINAPI Receiver_Stack(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 240, 220); }
static INT WINAPI Receiver_Dock(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 340, 240); }
static INT WINAPI Receiver_Wrap(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 160); }
static INT WINAPI Receiver_Canvas(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 200); }
static INT WINAPI Receiver_Border(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 200); }
static INT WINAPI Receiver_Scroll(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 240); }
static INT WINAPI Receiver_Group(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 200); }
static INT WINAPI Receiver_Tabs(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 360, 240); }
static INT WINAPI Receiver_Expand(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 220); }
static INT WINAPI Receiver_Split(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 8, 200); }
static INT WINAPI Receiver_Label(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 120, 28); }
static INT WINAPI Receiver_Edit(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 180, 30); }
static INT WINAPI Receiver_Password(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 180, 30); }
static INT WINAPI Receiver_RichText(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 160); }
static INT WINAPI Receiver_Check(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Radio(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Toggle(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Combo(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Number(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Slider(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Progress(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Loading(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 120, 120); }
static INT WINAPI Receiver_ListBox(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 220, 140); }
static INT WINAPI Receiver_ListView(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 260, 160); }
static INT WINAPI Receiver_Table(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 300, 180); }
static INT WINAPI Receiver_Tree(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 260, 180); }
static INT WINAPI Receiver_DataTool(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 80, 24); }
static INT WINAPI Receiver_Pager(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 240, 32); }
static INT WINAPI Receiver_DataSet(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 80, 24); }
static INT WINAPI Receiver_Status(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 360, 28); }
static INT WINAPI Receiver_Notify(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 360, 64); }
static INT WINAPI Receiver_Tray(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 80, 24); }
static INT WINAPI Receiver_Toolbar(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 360, 36); }
static INT WINAPI Receiver_Shape(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 100); }
static INT WINAPI Receiver_Media(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 360, 240); }
static INT WINAPI Receiver_Web(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 640, 480); }
static INT WINAPI Receiver_Draw(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 360, 240); }
static INT WINAPI Receiver_Chart(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 420, 260); }
static INT WINAPI Receiver_Anim(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 40); }
static INT WINAPI Receiver_Trans(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 40); }
static INT WINAPI Receiver_Flash(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 640, 480); }
static INT WINAPI Receiver_FlashPlayer(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 480, 360); }
static INT WINAPI Receiver_Recv(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 0, 0); }
static INT WINAPI Receiver_Send(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 0, 0); }
static INT WINAPI Receiver_Proxy(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 0, 0); }
static INT WINAPI Receiver_Image(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Link(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Tip(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Separator(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Date(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 160, 30); }
static INT WINAPI Receiver_Calendar(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 260, 240); }
static INT WINAPI Receiver_ColorPicker(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 200, 36); }

static INT WINAPI Receiver_Popup(INT nMsg, DWORD p1, DWORD p2)
{ return NotifyReceiver(nMsg, p1, p2, 320, 200); }

static PFN_INTERFACE WINAPI MakeInterface(INT no, PFN_CREATE_UNIT create, PFN_INTERFACE receiver)
{
    switch (no)
    {
    case ITF_CREATE_UNIT:             return (PFN_INTERFACE)create;
    case ITF_PROPERTY_UPDATE_UI:      return (PFN_INTERFACE)PropertyUpdateUI;
    case ITF_NOTIFY_PROPERTY_CHANGED: return (PFN_INTERFACE)NotifyPropertyChanged;
    case ITF_GET_ALL_PROPERTY_DATA:   return (PFN_INTERFACE)GetAllPropertyData;
    case ITF_GET_PROPERTY_DATA:       return (PFN_INTERFACE)GetPropertyData;
    case ITF_IS_NEED_THIS_KEY:        return (PFN_INTERFACE)NeedThisKey;
    case ITF_GET_NOTIFY_RECEIVER:     return receiver;
    }
    return NULL;
}

PFN_INTERFACE WINAPI Interface_Window(INT no)
{ return MakeInterface(no, Create_Window, (PFN_INTERFACE)Receiver_Window); }
PFN_INTERFACE WINAPI Interface_Panel(INT no)
{ return MakeInterface(no, Create_Panel, (PFN_INTERFACE)Receiver_Panel); }
PFN_INTERFACE WINAPI Interface_Button(INT no)
{ return MakeInterface(no, Create_Button, (PFN_INTERFACE)Receiver_Button); }
PFN_INTERFACE WINAPI Interface_Menu(INT no)
{ return MakeInterface(no, Create_Menu, (PFN_INTERFACE)Receiver_Menu); }
PFN_INTERFACE WINAPI Interface_Grid(INT no)
{ return MakeInterface(no, Create_Grid, (PFN_INTERFACE)Receiver_Grid); }
PFN_INTERFACE WINAPI Interface_Stack(INT no)
{ return MakeInterface(no, Create_Stack, (PFN_INTERFACE)Receiver_Stack); }
PFN_INTERFACE WINAPI Interface_Dock(INT no)
{ return MakeInterface(no, Create_Dock, (PFN_INTERFACE)Receiver_Dock); }
PFN_INTERFACE WINAPI Interface_Wrap(INT no)
{ return MakeInterface(no, Create_Wrap, (PFN_INTERFACE)Receiver_Wrap); }
PFN_INTERFACE WINAPI Interface_Canvas(INT no)
{ return MakeInterface(no, Create_Canvas, (PFN_INTERFACE)Receiver_Canvas); }
PFN_INTERFACE WINAPI Interface_Border(INT no)
{ return MakeInterface(no, Create_Border, (PFN_INTERFACE)Receiver_Border); }
PFN_INTERFACE WINAPI Interface_Scroll(INT no)
{ return MakeInterface(no, Create_Scroll, (PFN_INTERFACE)Receiver_Scroll); }
PFN_INTERFACE WINAPI Interface_Group(INT no)
{ return MakeInterface(no, Create_Group, (PFN_INTERFACE)Receiver_Group); }
PFN_INTERFACE WINAPI Interface_Tabs(INT no)
{ return MakeInterface(no, Create_Tabs, (PFN_INTERFACE)Receiver_Tabs); }
PFN_INTERFACE WINAPI Interface_Expand(INT no)
{ return MakeInterface(no, Create_Expand, (PFN_INTERFACE)Receiver_Expand); }
PFN_INTERFACE WINAPI Interface_Split(INT no)
{ return MakeInterface(no, Create_Split, (PFN_INTERFACE)Receiver_Split); }
PFN_INTERFACE WINAPI Interface_Popup(INT no)
{ return MakeInterface(no, Create_Popup, (PFN_INTERFACE)Receiver_Popup); }
PFN_INTERFACE WINAPI Interface_Label(INT no)
{ return MakeInterface(no, Create_Label, (PFN_INTERFACE)Receiver_Label); }
PFN_INTERFACE WINAPI Interface_Edit(INT no)
{ return MakeInterface(no, Create_Edit, (PFN_INTERFACE)Receiver_Edit); }
PFN_INTERFACE WINAPI Interface_Password(INT no)
{ return MakeInterface(no, Create_Password, (PFN_INTERFACE)Receiver_Password); }
PFN_INTERFACE WINAPI Interface_RichText(INT no)
{ return MakeInterface(no, Create_RichText, (PFN_INTERFACE)Receiver_RichText); }
PFN_INTERFACE WINAPI Interface_Check(INT no)
{ return MakeInterface(no, Create_Check, (PFN_INTERFACE)Receiver_Check); }
PFN_INTERFACE WINAPI Interface_Radio(INT no)
{ return MakeInterface(no, Create_Radio, (PFN_INTERFACE)Receiver_Radio); }
PFN_INTERFACE WINAPI Interface_Toggle(INT no)
{ return MakeInterface(no, Create_Toggle, (PFN_INTERFACE)Receiver_Toggle); }
PFN_INTERFACE WINAPI Interface_Combo(INT no)
{ return MakeInterface(no, Create_Combo, (PFN_INTERFACE)Receiver_Combo); }
PFN_INTERFACE WINAPI Interface_Number(INT no)
{ return MakeInterface(no, Create_Number, (PFN_INTERFACE)Receiver_Number); }
PFN_INTERFACE WINAPI Interface_Slider(INT no)
{ return MakeInterface(no, Create_Slider, (PFN_INTERFACE)Receiver_Slider); }
PFN_INTERFACE WINAPI Interface_Progress(INT no)
{ return MakeInterface(no, Create_Progress, (PFN_INTERFACE)Receiver_Progress); }
PFN_INTERFACE WINAPI Interface_Loading(INT no)
{ return MakeInterface(no, Create_Loading, (PFN_INTERFACE)Receiver_Loading); }
PFN_INTERFACE WINAPI Interface_ListBox(INT no)
{ return MakeInterface(no, Create_ListBox, (PFN_INTERFACE)Receiver_ListBox); }
PFN_INTERFACE WINAPI Interface_ListView(INT no)
{ return MakeInterface(no, Create_ListView, (PFN_INTERFACE)Receiver_ListView); }
PFN_INTERFACE WINAPI Interface_Table(INT no)
{ return MakeInterface(no, Create_Table, (PFN_INTERFACE)Receiver_Table); }
PFN_INTERFACE WINAPI Interface_Tree(INT no)
{ return MakeInterface(no, Create_Tree, (PFN_INTERFACE)Receiver_Tree); }
PFN_INTERFACE WINAPI Interface_DataTool(INT no)
{ return MakeInterface(no, Create_DataTool, (PFN_INTERFACE)Receiver_DataTool); }
PFN_INTERFACE WINAPI Interface_Pager(INT no)
{ return MakeInterface(no, Create_Pager, (PFN_INTERFACE)Receiver_Pager); }
PFN_INTERFACE WINAPI Interface_DataSet(INT no)
{ return MakeInterface(no, Create_DataSet, (PFN_INTERFACE)Receiver_DataSet); }
PFN_INTERFACE WINAPI Interface_Status(INT no)
{ return MakeInterface(no, Create_Status, (PFN_INTERFACE)Receiver_Status); }
PFN_INTERFACE WINAPI Interface_Notify(INT no)
{ return MakeInterface(no, Create_Notify, (PFN_INTERFACE)Receiver_Notify); }
PFN_INTERFACE WINAPI Interface_Tray(INT no)
{ return MakeInterface(no, Create_Tray, (PFN_INTERFACE)Receiver_Tray); }
PFN_INTERFACE WINAPI Interface_Toolbar(INT no)
{ return MakeInterface(no, Create_Toolbar, (PFN_INTERFACE)Receiver_Toolbar); }
PFN_INTERFACE WINAPI Interface_Shape(INT no)
{ return MakeInterface(no, Create_Shape, (PFN_INTERFACE)Receiver_Shape); }
PFN_INTERFACE WINAPI Interface_Media(INT no)
{ return MakeInterface(no, Create_Media, (PFN_INTERFACE)Receiver_Media); }
PFN_INTERFACE WINAPI Interface_Web(INT no)
{ return MakeInterface(no, Create_Web, (PFN_INTERFACE)Receiver_Web); }
PFN_INTERFACE WINAPI Interface_Draw(INT no)
{ return MakeInterface(no, Create_Draw, (PFN_INTERFACE)Receiver_Draw); }
PFN_INTERFACE WINAPI Interface_Chart(INT no)
{ return MakeInterface(no, Create_Chart, (PFN_INTERFACE)Receiver_Chart); }
PFN_INTERFACE WINAPI Interface_Anim(INT no)
{ return MakeInterface(no, Create_Anim, (PFN_INTERFACE)Receiver_Anim); }
PFN_INTERFACE WINAPI Interface_Trans(INT no)
{ return MakeInterface(no, Create_Trans, (PFN_INTERFACE)Receiver_Trans); }
PFN_INTERFACE WINAPI Interface_Flash(INT no)
{ return MakeInterface(no, Create_Flash, (PFN_INTERFACE)Receiver_Flash); }
PFN_INTERFACE WINAPI Interface_FlashPlayer(INT no)
{ return MakeInterface(no, Create_FlashPlayer, (PFN_INTERFACE)Receiver_FlashPlayer); }
PFN_INTERFACE WINAPI Interface_Recv(INT no)
{ return MakeInterface(no, Create_Recv, (PFN_INTERFACE)Receiver_Recv); }
PFN_INTERFACE WINAPI Interface_Send(INT no)
{ return MakeInterface(no, Create_Send, (PFN_INTERFACE)Receiver_Send); }
PFN_INTERFACE WINAPI Interface_Proxy(INT no)
{ return MakeInterface(no, Create_Proxy, (PFN_INTERFACE)Receiver_Proxy); }
PFN_INTERFACE WINAPI Interface_Image(INT no)
{ return MakeInterface(no, Create_Image, (PFN_INTERFACE)Receiver_Image); }
PFN_INTERFACE WINAPI Interface_Link(INT no)
{ return MakeInterface(no, Create_Link, (PFN_INTERFACE)Receiver_Link); }
PFN_INTERFACE WINAPI Interface_Tip(INT no)
{ return MakeInterface(no, Create_Tip, (PFN_INTERFACE)Receiver_Tip); }
PFN_INTERFACE WINAPI Interface_Separator(INT no)
{ return MakeInterface(no, Create_Separator, (PFN_INTERFACE)Receiver_Separator); }
PFN_INTERFACE WINAPI Interface_Date(INT no)
{ return MakeInterface(no, Create_Date, (PFN_INTERFACE)Receiver_Date); }
PFN_INTERFACE WINAPI Interface_Calendar(INT no)
{ return MakeInterface(no, Create_Calendar, (PFN_INTERFACE)Receiver_Calendar); }
PFN_INTERFACE WINAPI Interface_ColorPicker(INT no)
{ return MakeInterface(no, Create_ColorPicker, (PFN_INTERFACE)Receiver_ColorPicker); }

// ---------------------------------------------------------------------------
// 成员命令

// 简易菜单编辑器：列表编辑 + 新增顶层/子项/删除，避免只能手工敲缩进。
typedef struct
{
    CUnit* unit;
    HWND   owner;
    HWND   edit;
    BOOL   modified;
} MENU_EDIT_CTX;

static ATOM s_menuEditClass = 0;

static void MenuEditInsertLine(HWND edit, const char* prefix, const char* text)
{
    DWORD sel = (DWORD)SendMessageA(edit, EM_GETSEL, 0, 0);
    INT line = (INT)SendMessageA(edit, EM_LINEFROMCHAR, (WPARAM)(INT)sel, 0);
    INT start = (INT)SendMessageA(edit, EM_LINEINDEX, (WPARAM)line, 0);
    INT len = (INT)SendMessageA(edit, EM_LINELENGTH, (WPARAM)start, 0);
    SendMessageA(edit, EM_SETSEL, (WPARAM)(start + len), (LPARAM)(start + len));
    char buf[512];
    wsprintfA(buf, "\r\n%s%s", prefix, text);
    SendMessageA(edit, EM_REPLACESEL, TRUE, (LPARAM)buf);
}

static void MenuEditDeleteLine(HWND edit)
{
    DWORD sel = (DWORD)SendMessageA(edit, EM_GETSEL, 0, 0);
    INT line = (INT)SendMessageA(edit, EM_LINEFROMCHAR, (WPARAM)(INT)sel, 0);
    INT start = (INT)SendMessageA(edit, EM_LINEINDEX, (WPARAM)line, 0);
    INT len = (INT)SendMessageA(edit, EM_LINELENGTH, (WPARAM)start, 0);
    INT end = start + len;
    if (end < start) end = start;
    if (end + 2 <= (INT)SendMessageA(edit, WM_GETTEXTLENGTH, 0, 0))
        end += 2;
    SendMessageA(edit, EM_SETSEL, (WPARAM)start, (LPARAM)end);
    SendMessageA(edit, EM_REPLACESEL, TRUE, (LPARAM)"");
}

static LRESULT CALLBACK MenuEditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    MENU_EDIT_CTX* ctx = (MENU_EDIT_CTX*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    switch (msg)
    {
    case WM_CREATE:
    {
        ctx = (MENU_EDIT_CTX*)((LPCREATESTRUCTA)lp)->lpCreateParams;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)ctx);
        HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HWND tip = CreateWindowExA(0, "STATIC", "每行一个菜单项；行首两个空格表示子项。选中行后点“新增子项”。",
                                   WS_CHILD | WS_VISIBLE, 12, 10, 520, 22, hwnd, NULL, g_hInst, NULL);
        SendMessageA(tip, WM_SETFONT, (WPARAM)font, TRUE);
        ctx->edit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE |
                                    ES_WANTRETURN | ES_AUTOVSCROLL | WS_VSCROLL,
                                    12, 38, 520, 310, hwnd, (HMENU)100, g_hInst, NULL);
        SendMessageA(ctx->edit, WM_SETFONT, (WPARAM)font, TRUE);
        SetWindowTextMode(ctx->edit, ctx->unit ? ctx->unit->prop.menuItems : "");

        struct { const char* text; INT id; INT x; INT w; } buttons[] =
        {
            { "新增顶层", 101, 12, 86 },
            { "新增子项", 102, 104, 86 },
            { "删除当前行", 103, 196, 96 },
            { "确定", 1, 356, 80 },
            { "取消", 2, 444, 80 },
        };
        for (int i = 0; i < 5; i++)
        {
            HWND b = CreateWindowExA(0, "BUTTON", buttons[i].text,
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                     buttons[i].x, 360, buttons[i].w, 28,
                                     hwnd, (HMENU)(INT_PTR)buttons[i].id, g_hInst, NULL);
            SendMessageA(b, WM_SETFONT, (WPARAM)font, TRUE);
        }
        return 0;
    }
    case WM_COMMAND:
        if (ctx == NULL)
            break;
        switch (LOWORD(wp))
        {
        case 101: MenuEditInsertLine(ctx->edit, "", "新菜单项"); ctx->modified = TRUE; return 0;
        case 102: MenuEditInsertLine(ctx->edit, "  ", "新子项"); ctx->modified = TRUE; return 0;
        case 103: MenuEditDeleteLine(ctx->edit); ctx->modified = TRUE; return 0;
        case 1:
        {
            int len = GetWindowTextLengthA(ctx->edit);
            char* text = (char*)malloc(len + 1);
            if (text)
            {
                GetWindowTextMode(ctx->edit, text, len + 1);
                if (ctx->unit)
                {
                    UNIT_PROPERTY_VALUE v;
                    ZeroMemory(&v, sizeof(v));
                    v.m_szText = text;
                    SetPropValue(ctx->unit, 0, &v);   // 菜单项
                }
                free(text);
            }
            ctx->modified = TRUE;
            DestroyWindow(hwnd);
            return 0;
        }
        case 2:
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static BOOL EditMenuItems(CUnit* u)
{
    if (u == NULL || u->kind != K_MENU || u->hwnd == NULL)
        return FALSE;

    if (s_menuEditClass == 0)
    {
        WNDCLASSA wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.lpfnWndProc = MenuEditProc;
        wc.hInstance = g_hInst;
        wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = "ELWPMenuEditor";
        s_menuEditClass = RegisterClassA(&wc);
    }
    if (s_menuEditClass == 0)
        return FALSE;

    MENU_EDIT_CTX ctx;
    ZeroMemory(&ctx, sizeof(ctx));
    ctx.unit = u;
    ctx.owner = GetAncestor(u->hwnd, GA_ROOT);
    if (ctx.owner == NULL)
        ctx.owner = u->hwnd;
    EnableWindow(ctx.owner, FALSE);

    HWND hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "ELWPMenuEditor", "管理菜单项",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                CW_USEDEFAULT, CW_USEDEFAULT, 560, 440,
                                ctx.owner, NULL, g_hInst, &ctx);
    if (hwnd == NULL)
    {
        EnableWindow(ctx.owner, TRUE);
        return FALSE;
    }

    RECT ro, rw;
    GetWindowRect(ctx.owner, &ro);
    GetWindowRect(hwnd, &rw);
    SetWindowPos(hwnd, NULL,
                 ro.left + (ro.right - ro.left - (rw.right - rw.left)) / 2,
                 ro.top + (ro.bottom - ro.top - (rw.bottom - rw.top)) / 2,
                 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    ShowWindow(hwnd, SW_SHOW);
    SetFocus(GetDlgItem(hwnd, 100));

    while (IsWindow(hwnd))
    {
        MSG msg;
        if (GetMessageA(&msg, NULL, 0, 0) <= 0)
            break;
        if (!IsDialogMessageA(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    EnableWindow(ctx.owner, TRUE);
    SetActiveWindow(ctx.owner);
    return ctx.modified;
}

// ---------------- 标签页编辑器 ----------------
struct TAB_EDIT_CTX { CUnit* unit; HWND edit; HWND owner; BOOL modified; };

static LRESULT CALLBACK TabEditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    TAB_EDIT_CTX* ctx = (TAB_EDIT_CTX*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    switch (msg)
    {
    case WM_CREATE:
    {
        ctx = (TAB_EDIT_CTX*)((LPCREATESTRUCTA)lp)->lpCreateParams;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)ctx);
        HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HWND tip = CreateWindowExA(0, "STATIC", "每行一个标签页标题；可先写好多行再确定。",
                                   WS_CHILD | WS_VISIBLE, 12, 10, 460, 20, hwnd, NULL, g_hInst, NULL);
        SendMessageA(tip, WM_SETFONT, (WPARAM)font, TRUE);
        ctx->edit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE |
                                    ES_WANTRETURN | ES_AUTOVSCROLL | WS_VSCROLL,
                                    12, 36, 460, 260, hwnd, (HMENU)100, g_hInst, NULL);
        SendMessageA(ctx->edit, WM_SETFONT, (WPARAM)font, TRUE);
        SetWindowTextMode(ctx->edit, ctx->unit ? ctx->unit->prop.tabItems : "");

        struct { const char* text; INT id; INT x; INT w; } buttons[] =
        {
            { "新增一行", 101, 12, 90 },
            { "删除当前行", 102, 108, 100 },
            { "确定", 1, 316, 74 },
            { "取消", 2, 398, 74 },
        };
        for (int i = 0; i < 4; i++)
        {
            HWND b = CreateWindowExA(0, "BUTTON", buttons[i].text,
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                     buttons[i].x, 306, buttons[i].w, 28,
                                     hwnd, (HMENU)(INT_PTR)buttons[i].id, g_hInst, NULL);
            SendMessageA(b, WM_SETFONT, (WPARAM)font, TRUE);
        }
        return 0;
    }
    case WM_COMMAND:
        if (ctx == NULL) break;
        switch (LOWORD(wp))
        {
        case 101: MenuEditInsertLine(ctx->edit, "", "新标签"); ctx->modified = TRUE; return 0;
        case 102: MenuEditDeleteLine(ctx->edit); ctx->modified = TRUE; return 0;
        case 1:
        {
            int len = GetWindowTextLengthA(ctx->edit);
            char* text = (char*)malloc(len + 1);
            if (text)
            {
                GetWindowTextMode(ctx->edit, text, len + 1);
                if (ctx->unit)
                {
                    UNIT_PROPERTY_VALUE v;
                    ZeroMemory(&v, sizeof(v));
                    v.m_szText = text;
                    SetPropValue(ctx->unit, 7, &v);   // 标签项
                    ApplyTabPageChildren(ctx->unit);
                    InvalidateRect(ctx->unit->hwnd, NULL, TRUE);
                }
                free(text);
            }
            ctx->modified = TRUE;
            DestroyWindow(hwnd);
            return 0;
        }
        case 2:
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static BOOL EditTabItems(CUnit* u)
{
    if (u == NULL || u->kind != K_TABS || u->hwnd == NULL)
        return FALSE;
    static ATOM tabEditClass = 0;
    if (tabEditClass == 0)
    {
        WNDCLASSA wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.lpfnWndProc = TabEditProc;
        wc.hInstance = g_hInst;
        wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = "ELWPTabEditor";
        tabEditClass = RegisterClassA(&wc);
    }
    if (tabEditClass == 0)
        return FALSE;

    TAB_EDIT_CTX ctx;
    ZeroMemory(&ctx, sizeof(ctx));
    ctx.unit = u;
    ctx.owner = GetAncestor(u->hwnd, GA_ROOT);
    if (ctx.owner == NULL) ctx.owner = u->hwnd;
    EnableWindow(ctx.owner, FALSE);

    HWND hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "ELWPTabEditor", "管理标签页",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                CW_USEDEFAULT, CW_USEDEFAULT, 500, 390,
                                ctx.owner, NULL, g_hInst, &ctx);
    if (hwnd == NULL) { EnableWindow(ctx.owner, TRUE); return FALSE; }

    RECT ro, rw;
    GetWindowRect(ctx.owner, &ro);
    GetWindowRect(hwnd, &rw);
    SetWindowPos(hwnd, NULL,
                 ro.left + (ro.right - ro.left - (rw.right - rw.left)) / 2,
                 ro.top + (ro.bottom - ro.top - (rw.bottom - rw.top)) / 2,
                 0, 0, SWP_NOSIZE | SWP_NOZORDER);

    ShowWindow(hwnd, SW_SHOW);
    SetFocus(GetDlgItem(hwnd, 100));
    while (IsWindow(hwnd))
    {
        MSG msg;
        if (GetMessageA(&msg, NULL, 0, 0) <= 0) break;
        if (!IsDialogMessageA(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    EnableWindow(ctx.owner, TRUE);
    SetActiveWindow(ctx.owner);
    return ctx.modified;
}

extern "C" void __cdecl Cmd_EditTabItems(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u && u->kind == K_TABS)
        EditTabItems(u);
    pRet->m_pText = CloneGbkText(u ? u->prop.tabItems : "");
    pRet->m_dtDataType = SDT_TEXT;
}
extern "C" void __cdecl Cmd_EditMenuItems(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u && u->kind == K_MENU)
        EditMenuItems(u);
    pRet->m_pText = CloneGbkText(u ? u->prop.menuItems : "");
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_GetWindowHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetPanelHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetButtonHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetMenuHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_PopupContextMenu(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    BOOL ok = FALSE;
    if (u != NULL && u->kind == K_MENU && u->prop.menuMode != 0 && u->bridgeId)
    {
        BridgeSet(u, P_CONTEXT_OPEN, 0, "");
        ok = TRUE;
    }
    pRet->m_bool = ok;
    pRet->m_dtDataType = SDT_BOOL;
}

extern "C" void __cdecl Cmd_GetGridHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetStackHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetDockHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetWrapHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetCanvasHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetBorderHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetScrollHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetGroupHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetTabsHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetExpandHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetSplitHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetLabelHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetEditHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetPasswordHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetRichTextHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetCheckHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetChecked(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_bool = (u && u->prop.checkedState) ? TRUE : FALSE;
    pRet->m_dtDataType = SDT_BOOL;
}

extern "C" void __cdecl Cmd_GetRadioHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetToggleHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetComboHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetComboSel(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? u->prop.selectedIndex : 0;
    pRet->m_dtDataType = SDT_INT;
}

static void ComboSelectedText(CUnit* u, char* out, size_t cap)
{
    if (out == NULL || cap == 0)
        return;
    out[0] = 0;
    if (u == NULL)
        return;
    if (u->prop.comboEditable && u->prop.text[0] != 0)
    {
        CopyUtf8(out, cap, u->prop.text);
        return;
    }
    char items[512];
    CopyUtf8(items, sizeof(items), u->prop.comboItems);
    char* line = items;
    INT index = 0;
    while (line != NULL && *line != 0)
    {
        char* next = strchr(line, '\n');
        if (next != NULL) *next = 0;
        size_t n = strlen(line);
        while (n > 0 && line[n - 1] == '\r') line[--n] = 0;
        if (index == u->prop.selectedIndex)
        {
            CopyUtf8(out, cap, line);
            return;
        }
        index++;
        line = next ? next + 1 : NULL;
    }
}

extern "C" void __cdecl Cmd_GetComboText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    char text[512] = { 0 };
    ComboSelectedText(u, text, sizeof(text));
    if (g_utf8Mode)
        pRet->m_pText = CloneGbkText(text);
    else
    {
        char* gbk = Utf8ToGbkAlloc(text);
        pRet->m_pText = CloneGbkText(gbk ? gbk : "");
        if (gbk) free(gbk);
    }
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_AddComboItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* text = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || u->kind != K_COMBO || text[0] == 0)
        return;
    size_t cur = strlen(u->prop.comboItems);
    size_t add = strlen(text);
    if (cur + add + 2 < sizeof(u->prop.comboItems))
    {
        if (cur > 0) u->prop.comboItems[cur++] = '\n';
        memcpy(u->prop.comboItems + cur, text, add + 1);
        UpdateComboChild(u);
        if (u->bridgeId) BridgeSetSync(u, P_COMBO_ITEMS, 0, u->prop.comboItems);
    }
}

extern "C" void __cdecl Cmd_ClearComboItems(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_COMBO)
        return;
    u->prop.comboItems[0] = 0;
    u->prop.selectedIndex = 0;
    u->prop.text[0] = 0;
    UpdateComboChild(u);
    if (u->bridgeId) BridgeSetSync(u, P_COMBO_ITEMS, 0, "");
}

static INT ComboSplitItems(CUnit* u, char lines[][256], INT maxLines)
{
    if (u == NULL || maxLines <= 0)
        return 0;
    char copy[512];
    CopyUtf8(copy, sizeof(copy), u->prop.comboItems);
    INT count = 0;
    char* line = copy;
    while (line != NULL && *line != 0 && count < maxLines)
    {
        char* next = strchr(line, '\n');
        if (next != NULL) *next = 0;
        size_t n = strlen(line);
        while (n > 0 && line[n - 1] == '\r') line[--n] = 0;
        CopyUtf8(lines[count], 256, line);
        count++;
        line = next ? next + 1 : NULL;
    }
    return count;
}

static void ComboJoinItems(CUnit* u, char lines[][256], INT count)
{
    u->prop.comboItems[0] = 0;
    size_t pos = 0;
    for (INT i = 0; i < count; i++)
    {
        size_t n = strlen(lines[i]);
        if (pos + n + 2 >= sizeof(u->prop.comboItems))
            break;
        if (i > 0) u->prop.comboItems[pos++] = '\n';
        memcpy(u->prop.comboItems + pos, lines[i], n);
        pos += n;
        u->prop.comboItems[pos] = 0;
    }
}

static const BYTE* BinDataArgAt(INT nArgCount, PMDATA_INF pArgInf, INT pos, int* outLen)
{
    if (outLen)
        *outLen = 0;
    if (nArgCount <= pos || pArgInf == NULL || pArgInf[pos].m_pBin == NULL)
        return NULL;
    const BYTE* p = pArgInf[pos].m_pBin;
    int len = *(const INT*)(p + 4);
    if (len < 0)
        len = 0;
    if (outLen)
        *outLen = len;
    return p + 8;
}

static void ComboApplyItem(CUnit* u, INT index, const char* text, INT op)
{
    if (u == NULL || u->kind != K_COMBO)
        return;
    char lines[64][256];
    INT count = ComboSplitItems(u, lines, 64);
    if (index < 0) index = 0;
    if (index > count) index = count;

    if (op == 0) // set
    {
        if (index < count)
            CopyUtf8(lines[index], 256, text ? text : "");
        else if (count < 64)
        {
            CopyUtf8(lines[count], 256, text ? text : "");
            count++;
        }
    }
    else if (op == 1) // insert
    {
        if (count < 64 && index <= count)
        {
            for (INT i = count; i > index; i--)
                memcpy(lines[i], lines[i - 1], 256);
            CopyUtf8(lines[index], 256, text ? text : "");
            count++;
        }
    }
    else // remove
    {
        if (index < count)
        {
            for (INT i = index; i + 1 < count; i++)
                memcpy(lines[i], lines[i + 1], 256);
            count--;
        }
    }

    ComboJoinItems(u, lines, count);
    if (u->prop.selectedIndex >= count)
        u->prop.selectedIndex = count > 0 ? count - 1 : 0;
    UpdateComboChild(u);
    if (u->bridgeId)
    {
        INT pid = op == 0 ? P_COMBO_SET : (op == 1 ? P_COMBO_INSERT : P_COMBO_REMOVE);
        BridgeSetSync(u, pid, index, text ? text : "");
    }
}

static INT ComboIntArg(INT nArgCount, PMDATA_INF pArgInf, INT pos)
{
    if (nArgCount <= pos || pArgInf == NULL)
        return 0;
    return pArgInf[pos].m_int;
}

static const char* ComboTextArgAt(INT nArgCount, PMDATA_INF pArgInf, INT pos)
{
    if (nArgCount <= pos || pArgInf == NULL || pArgInf[pos].m_pText == NULL)
        return "";
    return pArgInf[pos].m_pText;
}

extern "C" void __cdecl Cmd_ComboSetItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    ComboApplyItem(u, ComboIntArg(nArgCount, pArgInf, 1),
                   ComboTextArgAt(nArgCount, pArgInf, 2), 0);
}

extern "C" void __cdecl Cmd_ComboInsertItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    ComboApplyItem(u, ComboIntArg(nArgCount, pArgInf, 1),
                   ComboTextArgAt(nArgCount, pArgInf, 2), 1);
}

extern "C" void __cdecl Cmd_ComboRemoveItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    ComboApplyItem(u, ComboIntArg(nArgCount, pArgInf, 1), "", 2);
}

extern "C" void __cdecl Cmd_ComboGetItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    char lines[64][256];
    INT count = ComboSplitItems(u, lines, 64);
    INT index = ComboIntArg(nArgCount, pArgInf, 1);
    if (index < 0 || index >= count) index = 0;
    pRet->m_pText = CloneGbkText(count > 0 ? lines[index] : "");
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_ComboCount(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    char lines[64][256];
    pRet->m_int = ComboSplitItems(u, lines, 64);
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_ComboSetItemUtf8(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    int len = 0;
    const BYTE* data = BinDataArgAt(nArgCount, pArgInf, 2, &len);
    if (u == NULL || data == NULL || len <= 0)
        return;
    char* utf8 = (char*)malloc(len + 1);
    if (utf8 == NULL)
        return;
    memcpy(utf8, data, len);
    utf8[len] = 0;
    char* internal = g_utf8Mode ? _strdup(utf8) : Utf8ToGbkAlloc(utf8);
    if (internal != NULL)
    {
        ComboApplyItem(u, ComboIntArg(nArgCount, pArgInf, 1), internal, 0);
        free(internal);
    }
    free(utf8);
}

extern "C" void __cdecl Cmd_ComboAddItemUtf8(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    int len = 0;
    const BYTE* data = BinDataArgAt(nArgCount, pArgInf, 1, &len);
    if (u == NULL || data == NULL || len <= 0)
        return;
    char* utf8 = (char*)malloc(len + 1);
    if (utf8 == NULL)
        return;
    memcpy(utf8, data, len);
    utf8[len] = 0;
    char* internal = g_utf8Mode ? _strdup(utf8) : Utf8ToGbkAlloc(utf8);
    if (internal != NULL)
    {
        size_t cur = strlen(u->prop.comboItems);
        size_t add = strlen(internal);
        if (cur + add + 2 < sizeof(u->prop.comboItems))
        {
            if (cur > 0) u->prop.comboItems[cur++] = '\n';
            memcpy(u->prop.comboItems + cur, internal, add + 1);
            UpdateComboChild(u);
            if (u->bridgeId) BridgeSetSync(u, P_COMBO_ADD, 0, internal);
        }
        free(internal);
    }
    free(utf8);
}

extern "C" void __cdecl Cmd_ComboGetItemUtf8(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    char lines[64][256];
    INT count = ComboSplitItems(u, lines, 64);
    INT index = ComboIntArg(nArgCount, pArgInf, 1);
    if (index < 0 || index >= count) index = 0;
    const char* text = count > 0 ? lines[index] : "";
    char* utf8 = g_utf8Mode ? _strdup(text) : GbkToUtf8Alloc(text);
    pRet->m_pBin = MakeBin(utf8, utf8 ? (int)strlen(utf8) : 0);
    pRet->m_dtDataType = SDT_BIN;
    if (utf8) free(utf8);
}

extern "C" void __cdecl Cmd_GetNumber(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf){
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_double = u ? u->prop.numberValue : 0;
    pRet->m_dtDataType = SDT_DOUBLE;
}

extern "C" void __cdecl Cmd_GetNumberHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_SetNumber(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_NUMBER || nArgCount < 2)
        return;
    DOUBLE v = pArgInf[1].m_double;
    if (v < u->prop.numberMin) v = u->prop.numberMin;
    if (v > u->prop.numberMax) v = u->prop.numberMax;
    u->prop.numberValue = v;
    UpdateEditChild(u);
    if (u->bridgeId) BridgeSetDouble(u, P_NUMBER_VALUE, v);
    FireEventNumber(u, 0, v);
}

extern "C" void __cdecl Cmd_GetNumberText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    char buf[64] = { 0 };
    if (u)
        sprintf_s(buf, sizeof(buf), "%.*f", u->prop.numberDecimals, u->prop.numberValue);
    pRet->m_pText = CloneGbkText(buf);
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_GetSliderHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetSlider(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_double = u ? u->prop.sliderValue : 0;
    pRet->m_dtDataType = SDT_DOUBLE;
}

extern "C" void __cdecl Cmd_SetSlider(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_SLIDER || nArgCount < 2)
        return;
    DOUBLE v = pArgInf[1].m_double;
    if (v < u->prop.sliderMin) v = u->prop.sliderMin;
    if (v > u->prop.sliderMax) v = u->prop.sliderMax;
    u->prop.sliderValue = v;
    UpdateTrackChild(u);
    if (u->bridgeId) BridgeSetDouble(u, P_SLIDER_VALUE, v);
    FireEventNumber(u, 0, v);
}

extern "C" void __cdecl Cmd_GetSliderText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    char buf[64] = { 0 };
    if (u)
        sprintf_s(buf, sizeof(buf), "%.3f", u->prop.sliderValue);
    pRet->m_pText = CloneGbkText(buf);
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_GetProgressHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetProgress(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_double = u ? u->prop.progressValue : 0;
    pRet->m_dtDataType = SDT_DOUBLE;
}

extern "C" void __cdecl Cmd_SetProgress(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_PROGRESS || nArgCount < 2)
        return;
    DOUBLE v = pArgInf[1].m_double;
    if (v < u->prop.progressMin) v = u->prop.progressMin;
    if (v > u->prop.progressMax) v = u->prop.progressMax;
    u->prop.progressValue = v;
    UpdateProgressChild(u);
    if (u->bridgeId) BridgeSetDouble(u, P_PROGRESS_VALUE, v);
    FireEventNumber(u, 0, v);
}

extern "C" void __cdecl Cmd_GetProgressText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    char buf[64] = { 0 };
    if (u)
        sprintf_s(buf, sizeof(buf), "%.2f", u->prop.progressValue);
    pRet->m_pText = CloneGbkText(buf);
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_GetImageHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_SetImageSource(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_IMAGE)
        return;
    const char* text = CmdTextArg(nArgCount, pArgInf);
    CopyApiText(u->prop.imageSource, sizeof(u->prop.imageSource), text);
    UpdateImageChild(u);
    if (u->bridgeId) BridgeSet(u, P_IMAGE_SOURCE, 0, u->prop.imageSource);
}

static unsigned int GafU32(const std::vector<unsigned char>& d, size_t o)
{
    if (o + 4 > d.size()) return 0;
    return (unsigned int)d[o] | ((unsigned int)d[o + 1] << 8) |
           ((unsigned int)d[o + 2] << 16) | ((unsigned int)d[o + 3] << 24);
}

static unsigned short GafU16(const std::vector<unsigned char>& d, size_t o)
{
    if (o + 2 > d.size()) return 0;
    return (unsigned short)((unsigned int)d[o] | ((unsigned int)d[o + 1] << 8));
}

static void ParseGafSequences(const std::vector<unsigned char>& d, size_t pos, size_t end,
                              std::set<std::string>& seen, std::string& out)
{
    if (pos + 4 > end) return;
    unsigned int count = GafU32(d, pos);
    pos += 4;
    for (unsigned int i = 0; i < count && pos + 2 <= end; i++)
    {
        unsigned int n = GafU16(d, pos);
        pos += 2;
        if (pos + n > end) return;
        std::string name((const char*)&d[pos], n);
        pos += n;
        if (pos + 4 > end) return;
        unsigned short start = GafU16(d, pos);
        unsigned short stop = GafU16(d, pos + 2);
        pos += 4;
        if (name.empty() || seen.count(name)) continue;
        seen.insert(name);
        unsigned int frames = stop >= start ? (unsigned int)(stop - start + 1) : 0;
        char line[256];
        wsprintfA(line, "%s\t%u", name.c_str(), frames);
        out += line;
        out += "\r\n";
    }
}

static void WalkGafTags(const std::vector<unsigned char>& d, size_t pos, size_t end,
                        std::set<std::string>& seen, std::string& out, int depth)
{
    if (depth > 6) return;
    while (pos + 6 <= end)
    {
        short type = (short)GafU16(d, pos);
        int len = (int)GafU32(d, pos + 2);
        if (type == 0 || len < 0 || pos + 6 + (size_t)len > end) break;
        size_t payload = pos + 6;
        size_t tagEnd = payload + (size_t)len;
        if (type == 6)
        {
            ParseGafSequences(d, payload, tagEnd, seen, out);
        }
        else if (type == 13)
        {
            size_t p = payload + 32; // id + frameCount + bounds rect + pivot point
            if (p < tagEnd)
            {
                unsigned char hasLink = d[p++];
                if (hasLink)
                {
                    unsigned int n = GafU16(d, p);
                    p += 2 + n;
                }
                WalkGafTags(d, p, tagEnd, seen, out, depth + 1);
            }
        }
        pos = tagEnd;
    }
}

// 读取 GAF 的 sequences 表：每行“代码块名 <TAB> 帧数”。
static bool ReadGafSequenceTable(const char* path, std::string& out)
{
    out.clear();
    if (path == NULL || path[0] == 0) return false;
    FILE* f = NULL;
    int wn = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    if (wn > 0)
    {
        std::vector<wchar_t> wp(wn);
        MultiByteToWideChar(CP_UTF8, 0, path, -1, &wp[0], wn);
        f = _wfopen(&wp[0], L"rb");
    }
    if (f == NULL) f = fopen(path, "rb");
    if (f == NULL) return false;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < 12 || size > 64 * 1024 * 1024)
    {
        fclose(f);
        return false;
    }
    std::vector<unsigned char> data((size_t)size);
    if (fread(&data[0], 1, (size_t)size, f) != (size_t)size)
    {
        fclose(f);
        return false;
    }
    fclose(f);

    size_t pos = 10;
    {
        unsigned int n = GafU32(data, pos);
        pos += 4 + (size_t)n * 4;
        if (pos + 4 > data.size()) return false;
        n = GafU32(data, pos);
        pos += 4 + (size_t)n * 4;
    }
    if (pos >= data.size()) return false;

    std::set<std::string> seen;
    WalkGafTags(data, pos, data.size(), seen, out, 0);
    return !out.empty();
}

static bool GafCachePath(const char* source, const char* anim, char* out, size_t cap)
{
    if (source == NULL || out == NULL || cap == 0) return false;
    if (_strnicmp(source, "http://", 7) != 0 && _strnicmp(source, "https://", 8) != 0)
        return false;

    std::string key = std::string(source) + "|" + (anim ? anim : "");
    unsigned char hash[20];
    DWORD hashLen = sizeof(hash);
    HCRYPTPROV prov = 0;
    HCRYPTHASH h = 0;
    if (!CryptAcquireContextA(&prov, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT))
        return false;
    if (!CryptCreateHash(prov, CALG_SHA1, 0, 0, &h))
    {
        CryptReleaseContext(prov, 0);
        return false;
    }
    CryptHashData(h, (const BYTE*)key.data(), (DWORD)key.size(), 0);
    CryptGetHashParam(h, HP_HASHVAL, hash, &hashLen, 0);
    CryptDestroyHash(h);
    CryptReleaseContext(prov, 0);

    char hex[41];
    for (int i = 0; i < 20; i++) wsprintfA(hex + i * 2, "%02x", hash[i]);
    hex[40] = 0;

    char local[MAX_PATH];
    DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", local, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return false;
    wsprintfA(out, "%s\\ELanguageWPF\\imagecache\\%s\\anim.gaf", local, hex);
    return true;
}

extern "C" void __cdecl Cmd_GetImageSequences(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    std::string table;
    if (u != NULL && u->kind == K_IMAGE)
    {
        std::string path = u->prop.imageSource;
        char cachePath[MAX_PATH];
        if (GafCachePath(u->prop.imageSource, u->prop.imageAnim, cachePath, sizeof(cachePath)) &&
            GetFileAttributesA(cachePath) != INVALID_FILE_ATTRIBUTES)
            path = cachePath;
        ReadGafSequenceTable(path.c_str(), table);
    }
    pRet->m_pText = CloneGbkText(table.c_str());
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_GetImageSource(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_pText = CloneGbkText(u ? u->prop.imageSource : "");
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_ReloadImage(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_IMAGE)
        return;
    UpdateImageChild(u);
    if (u->bridgeId) BridgeSet(u, P_IMAGE_SOURCE, 0, u->prop.imageSource);
}

extern "C" void __cdecl Cmd_GetLinkHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetLinkText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_pText = CloneGbkText(u ? u->prop.text : "");
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_SetLinkText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_LINK)
        return;
    const char* text = CmdTextArg(nArgCount, pArgInf);
    CopyApiText(u->prop.text, sizeof(u->prop.text), text);
    UpdateLinkChild(u);
    if (u->bridgeId) BridgeSet(u, P_LINK_TEXT, 0, u->prop.text);
}

extern "C" void __cdecl Cmd_OpenLink(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u != NULL && u->kind == K_LINK)
        OpenLinkUrl(u);
}

extern "C" void __cdecl Cmd_GetTipHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetSeparatorHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetDateHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetDate(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_pText = CloneGbkText(u && u->kind == K_DATE ? u->prop.dateText : "");
    pRet->m_dtDataType = SDT_TEXT;
}

static INT64 DateTextToUnix(const char* text, int digits)
{
    if (text == NULL) return 0;
    int y = 0, m = 0, d = 0;
    if (sscanf(text, "%d-%d-%d", &y, &m, &d) != 3) return 0;
    SYSTEMTIME st;
    ZeroMemory(&st, sizeof(st));
    st.wYear = (WORD)y; st.wMonth = (WORD)m; st.wDay = (WORD)d;
    SYSTEMTIME utc;
    if (!TzSpecificLocalTimeToSystemTime(NULL, &st, &utc)) return 0;
    FILETIME ft;
    if (!SystemTimeToFileTime(&utc, &ft)) return 0;
    ULARGE_INTEGER v;
    v.LowPart = ft.dwLowDateTime;
    v.HighPart = ft.dwHighDateTime;
    const ULONGLONG epoch = 116444736000000000ULL;
    if (v.QuadPart < epoch) return 0;
    INT64 seconds = (INT64)((v.QuadPart - epoch) / 10000000ULL);
    return digits == 10 ? seconds : seconds * 1000;
}

extern "C" void __cdecl Cmd_GetDateTimestamp(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    // 默认 10 位（秒）；只有显式传 13 才返回毫秒，避免旧工程/空参数拿到 13 位。
    int digits = 10;
    if (nArgCount > 1 && pArgInf != NULL && pArgInf[1].m_int == 13)
        digits = 13;
    pRet->m_int64 = DateTextToUnix(u && u->kind == K_DATE ? u->prop.dateText : "", digits);
    pRet->m_dtDataType = SDT_INT64;
}

extern "C" void __cdecl Cmd_SetDate(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_DATE) return;
    CopyApiText(u->prop.dateText, sizeof(u->prop.dateText), CmdTextArg(nArgCount, pArgInf));
    UpdateDateChild(u);
    if (u->bridgeId) BridgeSet(u, P_DATE_TEXT, 0, u->prop.dateText);
}

extern "C" void __cdecl Cmd_OpenDate(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet; (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u && u->bridgeId) BridgeSet(u, P_DATE_OPEN, 1, "");
}

extern "C" void __cdecl Cmd_GetCalendarHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetCalendarDate(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_pText = CloneGbkText(u && u->kind == K_CALENDAR ? u->prop.calDate : "");
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_SetCalendarDate(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_CALENDAR) return;
    CopyApiText(u->prop.calDate, sizeof(u->prop.calDate), CmdTextArg(nArgCount, pArgInf));
    ClampProps(u);
    SyncCalendarMonth(u);
    if (u->bridgeId) BridgeSet(u, P_CAL_DATE, 0, u->prop.calDate);
}

extern "C" void __cdecl Cmd_GetCalendarTimestamp(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    // 默认 10 位（秒）；只有显式传 13 才返回毫秒。
    int digits = 10;
    if (nArgCount > 1 && pArgInf != NULL && pArgInf[1].m_int == 13)
        digits = 13;
    pRet->m_int64 = DateTextToUnix(u && u->kind == K_CALENDAR ? u->prop.calDate : "", digits);
    pRet->m_dtDataType = SDT_INT64;
}

extern "C" void __cdecl Cmd_GetColorPickerHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetColor(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = (u && u->kind == K_COLORPICKER) ? (INT)u->prop.colorValue : -1;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetColorHex(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    char hex[16] = "";
    if (u && u->kind == K_COLORPICKER)
        ColorToHex(u->prop.colorValue, hex, sizeof(hex));
    pRet->m_pText = CloneGbkText(hex);
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_SetColor(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_COLORPICKER)
        return;
    INT value = (nArgCount > 1 && pArgInf != NULL) ? pArgInf[1].m_int : -1;
    if (value < 0)
        return;
    u->prop.colorValue = (COLORREF)value;
    ClampProps(u);
    InvalidateRect(u->hwnd, NULL, TRUE);
    if (u->bridgeId)
        BridgeSet(u, P_COLOR_VALUE, (INT)u->prop.colorValue, "");
}

extern "C" void __cdecl Cmd_OpenColorPicker(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet; (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_COLORPICKER)
        return;
    if (u->bridgeId)
        BridgeSet(u, P_COLOR_OPEN, 1, "");
    else
        OpenColorPanel(u);
}

extern "C" void __cdecl Cmd_ShowTip(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_TIP)
        return;
    u->prop.tipVisible = 1;
    UpdateTipChild(u);
    if (u->bridgeId) BridgeSet(u, P_TIP_VISIBLE, 1, "");
}

extern "C" void __cdecl Cmd_HideTip(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_TIP)
        return;
    u->prop.tipVisible = 0;
    UpdateTipChild(u);
    if (u->bridgeId) BridgeSet(u, P_TIP_VISIBLE, 0, "");
}

extern "C" void __cdecl Cmd_SetTipText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_TIP)
        return;
    const char* text = CmdTextArg(nArgCount, pArgInf);
    CopyApiText(u->prop.text, sizeof(u->prop.text), text);
    UpdateTipChild(u);
    if (u->bridgeId) BridgeSet(u, P_TIP_TEXT, 0, u->prop.text);
}

extern "C" void __cdecl Cmd_SetUtf8Mode(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    if (nArgCount > 0 && pArgInf != NULL)
        g_utf8Mode = pArgInf[0].m_bool ? TRUE : FALSE;
    pRet->m_dtDataType = _SDT_NULL;
}

extern "C" void __cdecl Cmd_GetUtf8Mode(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    (void)pArgInf;
    pRet->m_bool = g_utf8Mode ? TRUE : FALSE;
    pRet->m_dtDataType = SDT_BOOL;
}

extern "C" void __cdecl Cmd_TextToUtf8(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    const char* gbk = (nArgCount > 0 && pArgInf && pArgInf[0].m_pText) ? pArgInf[0].m_pText : "";
    char* utf8 = g_utf8Mode ? _strdup(gbk) : GbkToUtf8Alloc(gbk);
    pRet->m_pText = CloneGbkText(utf8 ? utf8 : "");
    pRet->m_dtDataType = SDT_TEXT;
    if (utf8)
        free(utf8);
}

extern "C" void __cdecl Cmd_Utf8ToText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    const char* utf8 = (nArgCount > 0 && pArgInf && pArgInf[0].m_pText) ? pArgInf[0].m_pText : "";
    char* gbk = Utf8ToGbkAlloc(utf8);
    pRet->m_pText = CloneGbkText(gbk ? gbk : "");
    pRet->m_dtDataType = SDT_TEXT;
    if (gbk)
        free(gbk);
}

static CUnit* UnitByHwndArg(INT nArgCount, PMDATA_INF pArgInf)
{
    if (nArgCount <= 0 || pArgInf == NULL)
        return NULL;
    HWND hwnd = (HWND)(INT_PTR)pArgInf[0].m_int;
    Lock();
    CUnit* found = NULL;
    for (INT i = 0; i < s_count; i++)
    {
        if (s_units[i]->hwnd == hwnd)
        {
            found = s_units[i];
            break;
        }
    }
    Unlock();
    return found;
}

static LPBYTE MakeBin(const char* data, int len)
{
    if (len < 0)
        len = 0;
    BYTE* p = (BYTE*)SysAlloc(8 + len);
    if (p == NULL)
        return NULL;
    *(INT*)p = 1;
    *(INT*)(p + 4) = len;
    if (len > 0 && data != NULL)
        memcpy(p + 8, data, len);
    return p;
}

static const BYTE* BinDataArg(INT nArgCount, PMDATA_INF pArgInf, int* outLen)
{
    if (outLen)
        *outLen = 0;
    if (nArgCount < 2 || pArgInf == NULL || pArgInf[1].m_pBin == NULL)
        return NULL;
    const BYTE* p = pArgInf[1].m_pBin;
    int len = *(const INT*)(p + 4);
    if (len < 0)
        len = 0;
    if (outLen)
        *outLen = len;
    return p + 8;
}

static char* UnitFieldUtf8(CUnit* u, INT which)
{
    if (u == NULL)
        return NULL;
    const char* field = which == 0 ? u->prop.text :
                        which == 1 ? u->prop.title :
                        which == 2 ? u->prop.menuItems : u->prop.tabItems;
    if (field[0] == 0)
        return NULL;
    return g_utf8Mode ? _strdup(field) : GbkToUtf8Alloc(field);
}

static void SetUnitFieldUtf8(CUnit* u, INT which, const BYTE* data, int len)
{
    if (u == NULL || data == NULL || len <= 0)
        return;
    char* utf8 = (char*)malloc(len + 1);
    if (utf8 == NULL)
        return;
    memcpy(utf8, data, len);
    utf8[len] = 0;

    char* internal = g_utf8Mode ? _strdup(utf8) : Utf8ToGbkAlloc(utf8);
    if (internal != NULL)
    {
        if (which == 0)
        {
            if (g_utf8Mode)
                CopyUtf8(u->prop.text, sizeof(u->prop.text), internal);
            else
                CopyGbk(u->prop.text, sizeof(u->prop.text), internal);
            BridgeSetSync(u, P_TEXT, 0, internal);
            SetWindowTextMode(u->hwnd, u->prop.text);
        }
        else if (which == 1)
        {
            if (g_utf8Mode)
                CopyUtf8(u->prop.title, sizeof(u->prop.title), internal);
            else
                CopyGbk(u->prop.title, sizeof(u->prop.title), internal);
            BridgeSetSync(u, P_TITLE, 0, internal);
            SetWindowTextMode(u->hwnd, u->prop.title);
        }
        else if (which == 2)
        {
            if (g_utf8Mode)
                CopyUtf8(u->prop.menuItems, sizeof(u->prop.menuItems), internal);
            else
                CopyGbk(u->prop.menuItems, sizeof(u->prop.menuItems), internal);
            BridgeSetSync(u, P_MENU_ITEMS, 0, internal);
        }
        else
        {
            if (g_utf8Mode)
                CopyUtf8(u->prop.tabItems, sizeof(u->prop.tabItems), internal);
            else
                CopyGbk(u->prop.tabItems, sizeof(u->prop.tabItems), internal);
            BridgeSetSync(u, P_TAB_ITEMS, 0, internal);
        }
        free(internal);
    }
    free(utf8);
    if (u->hwnd)
        InvalidateRect(u->hwnd, NULL, TRUE);
}

static void Cmd_GetUtf8Field(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf, INT which)
{
    CUnit* u = UnitByHwndArg(nArgCount, pArgInf);
    char* utf8 = UnitFieldUtf8(u, which);
    pRet->m_pBin = MakeBin(utf8, utf8 ? (int)strlen(utf8) : 0);
    pRet->m_dtDataType = SDT_BIN;
    if (utf8)
        free(utf8);
}

static void Cmd_SetUtf8Field(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf, INT which)
{
    CUnit* u = UnitByHwndArg(nArgCount, pArgInf);
    int len = 0;
    const BYTE* data = BinDataArg(nArgCount, pArgInf, &len);
    SetUnitFieldUtf8(u, which, data, len);
    pRet->m_dtDataType = _SDT_NULL;
}

extern "C" void __cdecl Cmd_GetUtf8TextBin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{ Cmd_GetUtf8Field(pRet, nArgCount, pArgInf, 0); }
extern "C" void __cdecl Cmd_SetUtf8TextBin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{ Cmd_SetUtf8Field(pRet, nArgCount, pArgInf, 0); }
extern "C" void __cdecl Cmd_GetUtf8TitleBin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{ Cmd_GetUtf8Field(pRet, nArgCount, pArgInf, 1); }
extern "C" void __cdecl Cmd_SetUtf8TitleBin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{ Cmd_SetUtf8Field(pRet, nArgCount, pArgInf, 1); }
extern "C" void __cdecl Cmd_GetUtf8ItemsBin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{ Cmd_GetUtf8Field(pRet, nArgCount, pArgInf, 2); }
extern "C" void __cdecl Cmd_SetUtf8ItemsBin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{ Cmd_SetUtf8Field(pRet, nArgCount, pArgInf, 2); }
extern "C" void __cdecl Cmd_GetUtf8TabItemsBin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{ Cmd_GetUtf8Field(pRet, nArgCount, pArgInf, 3); }

extern "C" void __cdecl Cmd_TextToUtf8Bin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    const char* gbk = (nArgCount > 0 && pArgInf && pArgInf[0].m_pText) ? pArgInf[0].m_pText : "";
    char* utf8 = g_utf8Mode ? _strdup(gbk) : GbkToUtf8Alloc(gbk);
    pRet->m_pBin = MakeBin(utf8, utf8 ? (int)strlen(utf8) : 0);
    pRet->m_dtDataType = SDT_BIN;
    if (utf8)
        free(utf8);
}
extern "C" void __cdecl Cmd_SetUtf8TabItemsBin(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{ Cmd_SetUtf8Field(pRet, nArgCount, pArgInf, 3); }

extern "C" void __cdecl Cmd_ExportText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* path = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || path[0] == 0)
        return;
    if (BridgeActive() && u->bridgeId != 0)
    {
        BridgeSetSync(u, P_EXPORT_TEXT, 0, path);
        return;
    }
    const char* src = u->prop.text;
    char* utf8 = g_utf8Mode ? _strdup(src) : GbkToUtf8Alloc(src);
    if (utf8 != NULL)
    {
        FILE* f = fopen(path, "wb");
        if (f) { fwrite(utf8, 1, strlen(utf8), f); fclose(f); }
        free(utf8);
    }
}

extern "C" void __cdecl Cmd_ImportText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* path = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || path[0] == 0)
        return;
    if (BridgeActive() && u->bridgeId != 0)
    {
        BridgeSetSync(u, P_IMPORT_TEXT, 0, path);
        return;
    }
    char* utf8 = ReadAllFile(path, NULL);
    if (utf8 == NULL)
        return;
    if (g_utf8Mode)
        CopyUtf8(u->prop.text, sizeof(u->prop.text), utf8);
    else
    {
        char* gbk = Utf8ToGbkAlloc(utf8);
        CopyGbk(u->prop.text, sizeof(u->prop.text), gbk ? gbk : "");
        if (gbk) free(gbk);
    }
    free(utf8);
    if (u->editHwnd)
        SetEditText(u, u->prop.text);
    if (u->hwnd)
        InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_ExportRtf(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* path = CmdTextArg(nArgCount, pArgInf);
    if (u != NULL && u->kind == K_RICHTEXT && u->bridgeId != 0 && BridgeActive() && path[0])
        BridgeSetSync(u, P_EXPORT_RTF, 0, path);
}

extern "C" void __cdecl Cmd_ImportRtf(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* path = CmdTextArg(nArgCount, pArgInf);
    if (u != NULL && u->kind == K_RICHTEXT && u->bridgeId != 0 && BridgeActive() && path[0])
        BridgeSetSync(u, P_IMPORT_RTF, 0, path);
}

extern "C" void __cdecl Cmd_GetPopupHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetTitle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_pText = CloneGbkText(u ? u->prop.title : "");
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_GetText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_pText = CloneGbkText(u ? u->prop.text : "");
    pRet->m_dtDataType = SDT_TEXT;
}

// ---------------------------------------------------------------------------
// DLL 入口

// ---------------------------------------------------------------------------
// 富文本框 / 编辑框成员命令

static char* GbkToUtf8Alloc(const char* gbk)
{
    if (gbk == NULL)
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

static char* Utf8ToGbkAlloc(const char* utf8)
{
    if (utf8 == NULL)
        return NULL;
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    if (wlen <= 0)
        return NULL;
    WCHAR* w = (WCHAR*)malloc(sizeof(WCHAR) * wlen);
    if (w == NULL)
        return NULL;
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, wlen);
    int glen = WideCharToMultiByte(936, 0, w, -1, NULL, 0, NULL, NULL);
    char* gbk = NULL;
    if (glen > 0)
    {
        gbk = (char*)malloc(glen);
        if (gbk)
            WideCharToMultiByte(936, 0, w, -1, gbk, glen, NULL, NULL);
    }
    free(w);
    return gbk;
}

static char* ReadAllFile(const char* path, int* outSize)
{
    if (outSize)
        *outSize = 0;
    FILE* f = fopen(path, "rb");
    if (f == NULL)
        return NULL;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0)
    {
        fclose(f);
        return NULL;
    }
    char* buf = (char*)malloc((size_t)size + 1);
    if (buf == NULL)
    {
        fclose(f);
        return NULL;
    }
    size_t got = fread(buf, 1, (size_t)size, f);
    fclose(f);
    buf[got] = 0;
    if (outSize)
        *outSize = (int)got;
    return buf;
}

static BOOL WriteTempRtf(const char* gbkRtf, char* path, DWORD cap)
{
    char tmp[MAX_PATH] = { 0 };
    if (GetTempPathA(MAX_PATH, tmp) == 0 ||
        GetTempFileNameA(tmp, "elw", 0, path) == 0)
        return FALSE;
    char* utf8 = GbkToUtf8Alloc(gbkRtf ? gbkRtf : "");
    if (g_utf8Mode)
    {
        free(utf8);
        utf8 = _strdup(gbkRtf ? gbkRtf : "");
    }
    if (utf8 == NULL)
        return FALSE;
    FILE* f = fopen(path, "wb");
    BOOL ok = FALSE;
    if (f != NULL)
    {
        size_t len = strlen(utf8);
        ok = fwrite(utf8, 1, len, f) == len;
        fclose(f);
    }
    free(utf8);
    if (!ok)
        DeleteFileA(path);
    return ok;
}

static const char* CmdTextArg(INT nArgCount, PMDATA_INF pArgInf)
{
    // 成员命令的第 0 个参数是组件自身，用户文本/路径是第 1 个。
    if (nArgCount < 2 || pArgInf == NULL || pArgInf[1].m_pText == NULL)
        return "";
    return pArgInf[1].m_pText;
}

extern "C" void __cdecl Cmd_AppendText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* text = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || text[0] == 0)
        return;
    if (u->prop.editReadOnly)
        return;
    if (BridgeActive() && u->bridgeId != 0)
    {
        BridgeSetSync(u, P_APPEND_TEXT, 0, text);
        return;
    }
    if (!IsEditKind(u->kind) || u->editHwnd == NULL)
        return;
    char cur[4096] = { 0 };
    GetEditText(u, cur, sizeof(cur));
    size_t a = strlen(cur), b = strlen(text);
    if (a + b < sizeof(cur))
    {
        memcpy(cur + a, text, b + 1);
        SetEditText(u, cur);
        if (g_utf8Mode)
            CopyUtf8(u->prop.text, sizeof(u->prop.text), cur);
        else
            CopyGbk(u->prop.text, sizeof(u->prop.text), cur);
    }
}

extern "C" void __cdecl Cmd_Clear(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL)
        return;
    if (u->prop.editReadOnly)
        return;
    if (BridgeActive() && u->bridgeId != 0)
    {
        BridgeSetSync(u, P_CLEAR, 0, NULL);
        return;
    }
    if (u->editHwnd != NULL)
        SetEditText(u, "");
    u->prop.text[0] = 0;
}

extern "C" void __cdecl Cmd_AppendRtf(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* rtf = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || u->kind != K_RICHTEXT || u->bridgeId == 0 || !BridgeActive())
        return;
    char path[MAX_PATH] = { 0 };
    if (!WriteTempRtf(rtf, path, MAX_PATH))
        return;
    BridgeSetSync(u, P_APPEND_RTF, 0, path);
}

extern "C" void __cdecl Cmd_SetRtf(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* rtf = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || u->kind != K_RICHTEXT || u->bridgeId == 0 || !BridgeActive())
        return;
    char path[MAX_PATH] = { 0 };
    if (!WriteTempRtf(rtf, path, MAX_PATH))
        return;
    BridgeSetSync(u, P_SET_RTF, 0, path);
}

extern "C" void __cdecl Cmd_AppendImage(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* path = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || u->kind != K_RICHTEXT || u->bridgeId == 0 ||
        !BridgeActive() || path[0] == 0 || !FileExistsMode(path))
        return;
    BridgeSetSync(u, P_APPEND_IMAGE, 0, path);
}

extern "C" void __cdecl Cmd_GetRtf(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_pText = CloneGbkText("");
    pRet->m_dtDataType = SDT_TEXT;
    if (u == NULL || u->kind != K_RICHTEXT || u->bridgeId == 0 || !BridgeActive())
        return;

    char tmp[MAX_PATH] = { 0 };
    char path[MAX_PATH] = { 0 };
    if (GetTempPathA(MAX_PATH, tmp) == 0 ||
        GetTempFileNameA(tmp, "elw", 0, path) == 0)
        return;

    LRESULT len = SendMessageA(BridgeMessageWindow(), ELWP_MSG_GET_RTF,
                               (WPARAM)u->bridgeId, (LPARAM)path);
    if (len > 0)
    {
        char* utf8 = ReadAllFile(path, NULL);
        if (utf8 != NULL)
        {
            if (g_utf8Mode)
            {
                pRet->m_pText = CloneGbkText(utf8);
            }
            else
            {
                char* gbk = Utf8ToGbkAlloc(utf8);
                if (gbk != NULL)
                {
                    pRet->m_pText = CloneGbkText(gbk);
                    free(gbk);
                }
            }
            free(utf8);
        }
    }
    DeleteFileA(path);
}

extern "C" void __cdecl Cmd_GetLoadingHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_StartLoading(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet; (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_LOADING)
        return;
    u->prop.spinPlaying = 1;
    UpdateLoadingTimer(u);
    InvalidateRect(u->hwnd, NULL, FALSE);
    if (u->bridgeId)
        BridgeSet(u, P_SPIN_PLAYING, 1, "");
}

extern "C" void __cdecl Cmd_StopLoading(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet; (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_LOADING)
        return;
    u->prop.spinPlaying = 0;
    UpdateLoadingTimer(u);
    InvalidateRect(u->hwnd, NULL, FALSE);
    if (u->bridgeId)
        BridgeSet(u, P_SPIN_PLAYING, 0, "");
}

extern "C" void __cdecl Cmd_GetLoadingState(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = (u && u->kind == K_LOADING) ? u->prop.spinPlaying : 0;
    pRet->m_dtDataType = SDT_INT;
}

static void ClearVirtualView(CUnit* u);
static BOOL ReadVirtualLine(CUnit* u, INT index, char* out, size_t cap);

extern "C" void __cdecl Cmd_GetListBoxHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf){
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

static BOOL IsListKind(INT kind)
{
    return kind == K_LISTBOX || kind == K_LISTVIEW || kind == K_TABLE || kind == K_TREE;
}

static INT ListCount(CUnit* u)
{
    if (u == NULL || u->prop.listItems[0] == 0)
        return 0;
    INT count = 1;
    for (const char* p = u->prop.listItems; *p; p++)
        if (*p == '\n') count++;
    return count;
}

static INT ListGetLine(CUnit* u, INT index, char* out, size_t cap)
{
    if (out == NULL || cap == 0) return 0;
    out[0] = 0;
    if (u == NULL || index < 0) return 0;
    const char* p = u->prop.listItems;
    INT i = 0;
    while (p != NULL && *p != 0)
    {
        const char* next = strchr(p, '\n');
        size_t n = next ? (size_t)(next - p) : strlen(p);
        if (i == index)
        {
            while (n > 0 && p[n - 1] == '\r') n--;
            if (n >= cap) n = cap - 1;
            memcpy(out, p, n);
            out[n] = 0;
            return 1;
        }
        i++;
        p = next ? next + 1 : NULL;
    }
    return 0;
}

extern "C" void __cdecl Cmd_GetListCount(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u && (u->kind == K_LISTVIEW || u->kind == K_TABLE) && u->viewDataFile[0])
        pRet->m_int = u->viewVirtualRows;
    else
        pRet->m_int = (u && IsListKind(u->kind)) ? ListCount(u) : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetListSelected(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = (u && IsListKind(u->kind)) ? u->prop.listSelected : -1;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_SetListSelected(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || !IsListKind(u->kind) || nArgCount < 2) return;
    INT index = pArgInf[1].m_int;
    INT count = ((u->kind == K_LISTVIEW || u->kind == K_TABLE) && u->viewDataFile[0]) ? u->viewVirtualRows : ListCount(u);
    if (index < -1) index = -1;
    if (index >= count) index = count - 1;
    u->prop.listSelected = index;
    if (u->listHwnd)
    {
        u->suppressEditEvent = TRUE;
        SendMessageA(u->listHwnd, LB_SETCURSEL, index, 0);
        u->suppressEditEvent = FALSE;
    }
    if (u->bridgeId) BridgeSet(u, P_LIST_SELECTED, index, "");
}

static void ListJoin(CUnit* u, char lines[][512], INT count)
{
    u->prop.listItems[0] = 0;
    size_t pos = 0;
    for (INT i = 0; i < count; i++)
    {
        size_t n = strlen(lines[i]);
        if (pos + n + 2 >= sizeof(u->prop.listItems)) break;
        if (i > 0) u->prop.listItems[pos++] = '\n';
        memcpy(u->prop.listItems + pos, lines[i], n);
        pos += n;
        u->prop.listItems[pos] = 0;
    }
}

static INT ListSplit(CUnit* u, char lines[][512], INT max)
{
    INT count = 0;
    const char* p = u->prop.listItems;
    while (p != NULL && *p != 0 && count < max)
    {
        const char* next = strchr(p, '\n');
        size_t n = next ? (size_t)(next - p) : strlen(p);
        while (n > 0 && p[n - 1] == '\r') n--;
        if (n >= 512) n = 511;
        memcpy(lines[count], p, n);
        lines[count][n] = 0;
        count++;
        p = next ? next + 1 : NULL;
    }
    return count;
}

static void ListChanged(CUnit* u)
{
    if (u->listHwnd) UpdateListChild(u);
    if (u->bridgeId) BridgeSet(u, P_LIST_ITEMS, 0, u->prop.listItems);
}

extern "C" void __cdecl Cmd_AddListItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    const char* text = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || !IsListKind(u->kind) || text[0] == 0) return;
    if (BindingActive(u)) return;
    ClearVirtualView(u);
    size_t cur = strlen(u->prop.listItems);
    size_t add = strlen(text);
    if (cur + add + 2 < sizeof(u->prop.listItems))
    {
        if (cur > 0) u->prop.listItems[cur++] = '\n';
        memcpy(u->prop.listItems + cur, text, add + 1);
        ListChanged(u);
    }
}

extern "C" void __cdecl Cmd_InsertListItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || !IsListKind(u->kind) || nArgCount < 3) return;
    if (BindingActive(u)) return;
    ClearVirtualView(u);
    static char lines[256][512];
    INT count = ListSplit(u, lines, 256);
    INT index = pArgInf[1].m_int;
    if (index < 0) index = 0;
    if (index > count) index = count;
    const char* text = pArgInf[2].m_pText ? pArgInf[2].m_pText : "";
    if (count >= 256) return;
    for (INT i = count; i > index; i--)
        memcpy(lines[i], lines[i - 1], sizeof(lines[i]));
    CopyApiText(lines[index], sizeof(lines[index]), text);
    ListJoin(u, lines, count + 1);
    ListChanged(u);
}

extern "C" void __cdecl Cmd_RemoveListItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || !IsListKind(u->kind) || nArgCount < 2) return;
    if (BindingActive(u)) return;
    ClearVirtualView(u);
    static char lines[256][512];
    INT count = ListSplit(u, lines, 256);
    INT index = pArgInf[1].m_int;
    if (index < 0 || index >= count) return;
    for (INT i = index; i < count - 1; i++)
        memcpy(lines[i], lines[i + 1], sizeof(lines[i]));
    ListJoin(u, lines, count - 1);
    if (u->prop.listSelected >= count - 1) u->prop.listSelected = count - 2;
    if (u->prop.listSelected < -1) u->prop.listSelected = -1;
    ListChanged(u);
}

extern "C" void __cdecl Cmd_ClearListItems(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet; (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || !IsListKind(u->kind)) return;
    if (BindingActive(u)) return;
    ClearVirtualView(u);
    u->prop.listItems[0] = 0;
    u->prop.listSelected = -1;
    ListChanged(u);
}

extern "C" void __cdecl Cmd_GetListItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    char text[512] = { 0 };
    INT index = (nArgCount > 1) ? pArgInf[1].m_int : 0;
    if (u != NULL && (u->kind == K_LISTVIEW || u->kind == K_TABLE) && u->viewDataFile[0])
        ReadVirtualLine(u, index, text, sizeof(text));
    else
        ListGetLine(u, index, text, sizeof(text));
    pRet->m_pText = CloneGbkText(text);
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_SetListItem(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || !IsListKind(u->kind) || nArgCount < 3) return;
    if (BindingActive(u)) return;
    ClearVirtualView(u);
    static char lines[256][512];
    INT count = ListSplit(u, lines, 256);
    INT index = pArgInf[1].m_int;
    if (index < 0 || index >= count) return;
    CopyApiText(lines[index], sizeof(lines[index]), pArgInf[2].m_pText ? pArgInf[2].m_pText : "");
    ListJoin(u, lines, count);
    ListChanged(u);
}

typedef struct
{
    char title[128];
    int  width;
} VIEWCOL;

static INT ViewSplitCols(CUnit* u, VIEWCOL* cols, INT max)
{
    INT count = 0;
    char copy[1024];
    CopyUtf8(copy, sizeof(copy), u->prop.viewColumns);
    char* part = copy;
    while (part != NULL && *part != 0 && count < max)
    {
        char* next = part;
        while (*next && *next != ',' && *next != ';' && *next != '\n') next++;
        char sep = *next;
        *next = 0;
        while (*part == ' ' || *part == '\t') part++;
        char* end = part + strlen(part);
        while (end > part && (end[-1] == ' ' || end[-1] == '\t')) *--end = 0;
        if (*part)
        {
            char* colon = strrchr(part, ':');
            int width = 120;
            if (colon != NULL)
            {
                *colon = 0;
                width = atoi(colon + 1);
            }
            if (width < 24) width = 24;
            if (width > 2000) width = 2000;
            CopyApiText(cols[count].title, sizeof(cols[count].title), part);
            cols[count].width = width;
            count++;
        }
        part = (sep != 0) ? next + 1 : NULL;
    }
    return count;
}

static void ViewJoinCols(CUnit* u, VIEWCOL* cols, INT count)
{
    u->prop.viewColumns[0] = 0;
    size_t pos = 0;
    for (INT i = 0; i < count; i++)
    {
        char one[200];
        sprintf_s(one, sizeof(one), "%s:%d", cols[i].title, cols[i].width);
        size_t n = strlen(one);
        if (pos + n + 2 >= sizeof(u->prop.viewColumns)) break;
        if (i > 0) u->prop.viewColumns[pos++] = ',';
        memcpy(u->prop.viewColumns + pos, one, n);
        pos += n;
        u->prop.viewColumns[pos] = 0;
    }
    if (u->bridgeId)
        BridgeSet(u, P_VIEW_COLUMNS, 0, u->prop.viewColumns);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

static INT TableRows(CUnit* u)
{
    if (u == NULL) return 0;
    if (u->viewDataFile[0]) return u->viewVirtualRows;
    return ListCount(u);
}

static void TableCell(CUnit* u, INT row, INT col, char* out, size_t cap)
{
    if (out == NULL || cap == 0) return;
    out[0] = 0;
    char line[4096];
    if (u->viewDataFile[0])
    {
        if (!ReadVirtualLine(u, row, line, sizeof(line))) return;
    }
    else if (!ListGetLine(u, row, line, sizeof(line))) return;

    char* p = line;
    INT index = 0;
    while (p != NULL)
    {
        char* next = strchr(p, u->viewVirtualStructure == 2 ? ',' : '\t');
        if (next != NULL) *next = 0;
        if (index == col)
        {
            CopyGbk(out, cap, p);
            return;
        }
        index++;
        p = next ? next + 1 : NULL;
    }
}

static double TableCellNum(CUnit* u, INT row, INT col)
{
    char cell[256];
    TableCell(u, row, col, cell, sizeof(cell));
    char* end = NULL;
    double v = strtod(cell, &end);
    return (end && end != cell) ? v : 0.0;
}

extern "C" void __cdecl Cmd_TableStat(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    INT col = (nArgCount > 1) ? pArgInf[1].m_int : 0;
    INT mode = (nArgCount > 2) ? pArgInf[2].m_int : 0;
    double sum = 0, mn = 0, mx = 0;
    INT count = 0;
    INT rows = TableRows(u);
    for (INT i = 0; i < rows; i++)
    {
        char cell[256];
        TableCell(u, i, col, cell, sizeof(cell));
        if (cell[0] == 0) continue;
        double v = TableCellNum(u, i, col);
        if (count == 0) { mn = mx = v; }
        if (v < mn) mn = v;
        if (v > mx) mx = v;
        sum += v;
        count++;
    }
    double r = 0;
    if (mode == 0) r = sum;
    else if (mode == 1) r = count ? sum / count : 0;
    else if (mode == 2) r = mx;
    else if (mode == 3) r = mn;
    else r = count;
    pRet->m_double = r;
    pRet->m_dtDataType = (mode == 4) ? SDT_INT : SDT_DOUBLE;
    if (mode == 4) pRet->m_int = count;
}

extern "C" void __cdecl Cmd_TableFilter(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    INT col = (nArgCount > 1) ? pArgInf[1].m_int : 0;
    const char* key = (nArgCount > 2 && pArgInf[2].m_pText) ? pArgInf[2].m_pText : "";
    INT mode = (nArgCount > 3) ? pArgInf[3].m_int : 0;
    INT rows = TableRows(u);
    INT count = 0;
    for (INT i = 0; i < rows; i++)
    {
        char cell[512];
        TableCell(u, i, col, cell, sizeof(cell));
        int hit = 0;
        if (mode == 0) hit = strstr(cell, key) != NULL;
        else if (mode == 1) hit = strcmp(cell, key) == 0;
        else if (mode == 2) hit = strstr(cell, key) == NULL;
        else hit = strstr(cell, key) != NULL;
        if (hit) count++;
    }
    char filter[600];
    sprintf_s(filter, sizeof(filter), "%d|%d|%s", col, mode, key);
    if (u->bridgeId)
        BridgeSet(u, P_TABLE_FILTER, count, filter);
    pRet->m_int = count;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_TableClearFilter(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet; (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    if (u && u->bridgeId)
        BridgeSet(u, P_TABLE_FILTER, 0, "");
}

extern "C" void __cdecl Cmd_TableMatch(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    INT col = (nArgCount > 1) ? pArgInf[1].m_int : 0;
    const char* key = (nArgCount > 2 && pArgInf[2].m_pText) ? pArgInf[2].m_pText : "";
    INT mode = (nArgCount > 3) ? pArgInf[3].m_int : 0;
    INT rows = TableRows(u);
    INT found = -1;
    for (INT i = 0; i < rows; i++)
    {
        char cell[512];
        TableCell(u, i, col, cell, sizeof(cell));
        if ((mode == 1 && strstr(cell, key)) || (mode != 1 && strcmp(cell, key) == 0))
        {
            found = i;
            break;
        }
    }
    pRet->m_int = found;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_TableFind(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    const char* key = (nArgCount > 1 && pArgInf[1].m_pText) ? pArgInf[1].m_pText : "";
    INT start = (nArgCount > 2) ? pArgInf[2].m_int : 0;
    INT col = (nArgCount > 3) ? pArgInf[3].m_int : -1;
    INT rows = TableRows(u);
    INT found = -1;
    for (INT i = start; i < rows; i++)
    {
        if (col >= 0)
        {
            char cell[512];
            TableCell(u, i, col, cell, sizeof(cell));
            if (strstr(cell, key)) { found = i; break; }
        }
        else
        {
            char line[4096];
            if (u->viewDataFile[0] ? ReadVirtualLine(u, i, line, sizeof(line))
                                   : ListGetLine(u, i, line, sizeof(line)))
                if (strstr(line, key)) { found = i; break; }
        }
    }
    pRet->m_int = found;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_TableGetCell(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    INT row = (nArgCount > 1) ? pArgInf[1].m_int : 0;
    INT col = (nArgCount > 2) ? pArgInf[2].m_int : 0;
    char cell[512] = { 0 };
    if (u && u->kind == K_TABLE)
        TableCell(u, row, col, cell, sizeof(cell));
    pRet->m_pText = CloneGbkText(cell);
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_TableSetCell(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_TABLE || nArgCount < 4 || u->viewDataFile[0]) return;
    INT row = pArgInf[1].m_int;
    INT col = pArgInf[2].m_int;
    const char* value = pArgInf[3].m_pText ? pArgInf[3].m_pText : "";
    static char lines[256][512];
    INT count = ListSplit(u, lines, 256);
    if (row < 0 || row >= count) return;
    char cells[64][256];
    INT cellCount = 0;
    char* p = lines[row];
    while (p && *p && cellCount < 64)
    {
        char* next = strchr(p, '\t');
        if (next) *next = 0;
        CopyGbk(cells[cellCount++], sizeof(cells[0]), p);
        p = next ? next + 1 : NULL;
    }
    if (col < 0 || col >= cellCount) return;
    CopyGbk(cells[col], sizeof(cells[0]), value);
    lines[row][0] = 0;
    size_t pos = 0;
    for (INT i = 0; i < cellCount; i++)
    {
        size_t n = strlen(cells[i]);
        if (pos + n + 2 >= sizeof(lines[0])) break;
        if (i > 0) lines[row][pos++] = '\t';
        memcpy(lines[row] + pos, cells[i], n);
        pos += n;
        lines[row][pos] = 0;
    }
    ListJoin(u, lines, count);
    ListChanged(u);
}

extern "C" void __cdecl Cmd_TableSort(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || u->kind != K_TABLE || u->viewDataFile[0]) return;
    INT col = (nArgCount > 1) ? pArgInf[1].m_int : 0;
    BOOL asc = (nArgCount > 2) ? (pArgInf[2].m_bool != 0) : TRUE;
    static char lines[256][512];
    INT count = ListSplit(u, lines, 256);
    std::vector<std::string> v;
    for (INT i = 0; i < count; i++) v.push_back(lines[i]);
    std::stable_sort(v.begin(), v.end(), [u, col, asc](const std::string& a, const std::string& b)
    {
        char ca[256] = { 0 }, cb[256] = { 0 };
        const char* pa = a.c_str();
        const char* pb = b.c_str();
        for (INT i = 0; i < col; i++)
        {
            pa = pa ? strchr(pa, '\t') : NULL;
            pb = pb ? strchr(pb, '\t') : NULL;
            if (pa) pa++;
            if (pb) pb++;
        }
        if (pa) { const char* e = strchr(pa, '\t'); size_t n = e ? (size_t)(e - pa) : strlen(pa); if (n > 255) n = 255; memcpy(ca, pa, n); }
        if (pb) { const char* e = strchr(pb, '\t'); size_t n = e ? (size_t)(e - pb) : strlen(pb); if (n > 255) n = 255; memcpy(cb, pb, n); }
        int r = strcmp(ca, cb);
        return asc ? (r < 0) : (r > 0);
    });
    for (INT i = 0; i < count; i++)
        CopyGbk(lines[i], sizeof(lines[i]), v[i].c_str());
    ListJoin(u, lines, count);
    ListChanged(u);
}

extern "C" void __cdecl Cmd_GetViewColumnCount(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf){
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    VIEWCOL cols[128];
    INT count = (u && (u->kind == K_LISTVIEW || u->kind == K_TABLE)) ? ViewSplitCols(u, cols, 128) : 0;
    pRet->m_int = count;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_InsertViewColumn(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || (u->kind != K_LISTVIEW && u->kind != K_TABLE) || nArgCount < 3) return;
    VIEWCOL cols[128];
    INT count = ViewSplitCols(u, cols, 128);
    INT index = pArgInf[1].m_int;
    if (index < 0) index = 0;
    if (index > count) index = count;
    if (count >= 128) return;
    for (INT i = count; i > index; i--)
        cols[i] = cols[i - 1];
    CopyApiText(cols[index].title, sizeof(cols[index].title),
                pArgInf[2].m_pText ? pArgInf[2].m_pText : "");
    cols[index].width = (nArgCount > 3) ? pArgInf[3].m_int : 120;
    if (cols[index].width < 24) cols[index].width = 24;
    ViewJoinCols(u, cols, count + 1);
}

extern "C" void __cdecl Cmd_SetViewColumnTitle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || (u->kind != K_LISTVIEW && u->kind != K_TABLE) || nArgCount < 3) return;
    VIEWCOL cols[128];
    INT count = ViewSplitCols(u, cols, 128);
    INT index = pArgInf[1].m_int;
    if (index < 0 || index >= count) return;
    CopyApiText(cols[index].title, sizeof(cols[index].title),
                pArgInf[2].m_pText ? pArgInf[2].m_pText : "");
    ViewJoinCols(u, cols, count);
}

extern "C" void __cdecl Cmd_RemoveViewColumn(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || (u->kind != K_LISTVIEW && u->kind != K_TABLE) || nArgCount < 2) return;
    VIEWCOL cols[128];
    INT count = ViewSplitCols(u, cols, 128);
    INT index = pArgInf[1].m_int;
    if (index < 0 || index >= count) return;
    for (INT i = index; i < count - 1; i++)
        cols[i] = cols[i + 1];
    ViewJoinCols(u, cols, count - 1);
}

extern "C" void __cdecl Cmd_GetViewColumnTitle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    char title[128] = { 0 };
    if (u && (u->kind == K_LISTVIEW || u->kind == K_TABLE))
    {
        VIEWCOL cols[128];
        INT count = ViewSplitCols(u, cols, 128);
        INT index = (nArgCount > 1) ? pArgInf[1].m_int : 0;
        if (index >= 0 && index < count)
            CopyGbk(title, sizeof(title), cols[index].title);
    }
    pRet->m_pText = CloneGbkText(title);
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_SetViewColumnWidth(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || (u->kind != K_LISTVIEW && u->kind != K_TABLE) || nArgCount < 3) return;
    VIEWCOL cols[128];
    INT count = ViewSplitCols(u, cols, 128);
    INT index = pArgInf[1].m_int;
    if (index < 0 || index >= count) return;
    int width = pArgInf[2].m_int;
    if (width < 24) width = 24;
    if (width > 2000) width = 2000;
    cols[index].width = width;
    ViewJoinCols(u, cols, count);
}

static void ClearVirtualView(CUnit* u)
{
    if (u == NULL) return;
    if (u->viewDataFile[0])
    {
        DeleteFileA(u->viewDataFile);
        u->viewDataFile[0] = 0;
    }
    u->viewVirtualRows = 0;
    u->viewVirtualHeader = 0;
    u->viewVirtualStructure = 0;
}

static BOOL ReadVirtualLine(CUnit* u, INT index, char* out, size_t cap)
{
    if (out == NULL || cap == 0) return FALSE;
    out[0] = 0;
    if (u == NULL || u->viewDataFile[0] == 0 || index < 0)
        return FALSE;
    FILE* f = fopen(u->viewDataFile, "rb");
    if (!f) return FALSE;
    INT want = index + (u->viewVirtualHeader ? 1 : 0);
    INT line = 0;
    char buf[4096];
    BOOL found = FALSE;
    while (fgets(buf, sizeof(buf), f))
    {
        if (line == want)
        {
            size_t n = strlen(buf);
            while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
            if (g_utf8Mode)
                CopyUtf8(out, cap, buf);
            else
            {
                char* gbk = Utf8ToGbkAlloc(buf);
                CopyGbk(out, cap, gbk ? gbk : "");
                if (gbk) free(gbk);
            }
            found = TRUE;
            break;
        }
        line++;
    }
    fclose(f);
    return found;
}

extern "C" void __cdecl Cmd_ImportVirtualTable(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = UnitFromArg(pArgInf);
    if (u == NULL || (u->kind != K_LISTVIEW && u->kind != K_TABLE))
        return;
    if (BindingActive(u))
        BindingUnbind(u);
    const char* text = CmdTextArg(nArgCount, pArgInf);
    if (text[0] == 0)
        return;
    INT structure = (nArgCount > 2) ? pArgInf[2].m_int : 0;
    if (structure < 0) structure = 0;
    if (structure > 2) structure = 2;

    ClearVirtualView(u);

    char tempPath[MAX_PATH];
    char tempFile[MAX_PATH];
    GetTempPathA(MAX_PATH, tempPath);
    if (!GetTempFileNameA(tempPath, "elwv", 0, tempFile))
        return;

    char* utf8 = g_utf8Mode ? NULL : GbkToUtf8Alloc(text);
    const char* src = utf8 ? utf8 : text;
    FILE* f = fopen(tempFile, "wb");
    if (!f)
    {
        if (utf8) free(utf8);
        return;
    }
    fwrite(src, 1, strlen(src), f);
    fclose(f);
    if (utf8) free(utf8);

    INT total = 0;
    for (const char* p = text; *p; p++) if (*p == '\n') total++;
    if (text[0]) total++;
    size_t textLen = strlen(text);
    if (textLen > 0 && text[textLen - 1] == '\n') total--;
    INT header = (structure == 1 && total > 0) ? 1 : 0;
    INT rows = total - header;
    if (rows < 0) rows = 0;

    CopyGbk(u->viewDataFile, sizeof(u->viewDataFile), tempFile);
    u->viewVirtualRows = rows;
    u->viewVirtualHeader = header;
    u->viewVirtualStructure = structure;
    u->prop.listSelected = rows > 0 ? 0 : -1;

    if (u->bridgeId)
        BridgeSet(u, P_VIEW_IMPORT, structure, u->viewDataFile);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

typedef struct
{
    const char* p;
    CUnit* u;
    INT count;
} JSON_CTX;

static void JsonSkip(JSON_CTX* c)
{
    while (c->p && (*c->p == ' ' || *c->p == '\t' || *c->p == '\r' || *c->p == '\n')) c->p++;
}

static void TreeAddLine(JSON_CTX* c, INT depth, const char* text)
{
    if (c == NULL || c->u == NULL || text == NULL) return;
    char* dst = c->u->prop.listItems;
    size_t len = strlen(dst);
    if (len + depth + strlen(text) + 3 >= sizeof(c->u->prop.listItems)) return;
    for (INT i = 0; i < depth; i++) dst[len++] = '\t';
    size_t n = strlen(text);
    memcpy(dst + len, text, n);
    len += n;
    dst[len++] = '\n';
    dst[len] = 0;
    c->count++;
}

static bool JsonString(JSON_CTX* c, std::string& out)
{
    out.clear();
    if (c->p == NULL || *c->p != '"') return false;
    c->p++;
    while (c->p && *c->p && *c->p != '"')
    {
        char ch = *c->p++;
        if (ch == '\\')
        {
            char e = *c->p++;
            if (e == 'n') ch = '\n';
            else if (e == 't') ch = '\t';
            else if (e == 'r') ch = '\r';
            else ch = e;
        }
        out.push_back(ch);
    }
    if (*c->p == '"') c->p++;
    return true;
}

static void JsonValue(JSON_CTX* c, const char* name, INT depth)
{
    JsonSkip(c);
    if (c->p == NULL || *c->p == 0) return;
    if (*c->p == '{')
    {
        c->p++;
        if (name != NULL && *name) TreeAddLine(c, depth, name);
        INT childDepth = (name != NULL && *name) ? depth + 1 : depth;
        JsonSkip(c);
        while (c->p && *c->p && *c->p != '}')
        {
            std::string key;
            if (!JsonString(c, key)) break;
            JsonSkip(c);
            if (*c->p == ':') c->p++;
            JsonValue(c, key.c_str(), childDepth);
            JsonSkip(c);
            if (*c->p == ',') c->p++;
            JsonSkip(c);
        }
        if (*c->p == '}') c->p++;
        return;
    }
    if (*c->p == '[')
    {
        c->p++;
        if (name != NULL && *name) TreeAddLine(c, depth, name);
        INT childDepth = (name != NULL && *name) ? depth + 1 : depth;
        INT index = 0;
        JsonSkip(c);
        while (c->p && *c->p && *c->p != ']')
        {
            char key[32];
            sprintf_s(key, sizeof(key), "[%d]", index++);
            JsonValue(c, key, childDepth);
            JsonSkip(c);
            if (*c->p == ',') c->p++;
            JsonSkip(c);
        }
        if (*c->p == ']') c->p++;
        return;
    }

    std::string value;
    if (*c->p == '"') JsonString(c, value);
    else
    {
        const char* start = c->p;
        while (*c->p && *c->p != ',' && *c->p != '}' && *c->p != ']' &&
               *c->p != ' ' && *c->p != '\r' && *c->p != '\n' && *c->p != '\t') c->p++;
        value.assign(start, c->p - start);
    }
    std::string line;
    if (name != NULL && *name)
    {
        line = name;
        line += ": ";
    }
    line += value;
    TreeAddLine(c, depth, line.c_str());
}

extern "C" void __cdecl Cmd_TreeParseJson(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* u = UnitFromArg(pArgInf);
    const char* text = CmdTextArg(nArgCount, pArgInf);
    if (u == NULL || u->kind != K_TREE || text[0] == 0) return;
    u->prop.listItems[0] = 0;
    JSON_CTX c;
    c.p = text;
    c.u = u;
    c.count = 0;
    JsonValue(&c, NULL, 0);
    u->prop.listSelected = c.count > 0 ? 0 : -1;
    if (u->listHwnd) UpdateListChild(u);
    if (u->bridgeId) BridgeSet(u, P_LIST_ITEMS, 0, u->prop.listItems);
    InvalidateRect(u->hwnd, NULL, TRUE);
    pRet->m_int = c.count;
    pRet->m_dtDataType = SDT_INT;
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_hInst = hInst;
        DisableThreadLibraryCalls(hInst);
    }
    return TRUE;
}
