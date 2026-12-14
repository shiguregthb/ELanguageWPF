// demo - ELanguageWPF 可视化验证
// 模式：design / native / image / full / menu（默认 WPF）
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lib2.h"
#include "../native/src/elwp.h"

static PLIB_INFO g_lib = NULL;
static UnitBlob g_windowBlob;
static BOOL g_useWindowBlob = FALSE;
static HUNIT     g_units[32];
static int       g_unitCount = 0;

static INT WINAPI StubNotify(INT nMsg, DWORD p1, DWORD p2)
{
    (void)p2;
    switch (nMsg)
    {
    case NRS_MALLOC: return (INT)(INT_PTR)malloc((size_t)p1);
    case NRS_MFREE: free((void*)(INT_PTR)p1); return 1;
    case NAS_CREATE_CWND_OBJECT_FROM_HWND: return (INT)p1;
    case NAS_DELETE_CWND_OBJECT: return 1;
    case NRS_EVENT_NOTIFY2:
    {
        PEVENT_NOTIFY2 ev = (PEVENT_NOTIFY2)(INT_PTR)p1;
        printf("event form=%lu unit=%lu index=%d args=%d\n",
               ev->m_dwFormID, ev->m_dwUnitID, ev->m_nEventIndex, ev->m_nArgCount);
        for (int i = 0; i < ev->m_nArgCount; i++)
        {
            if (ev->m_arg[i].m_inf.m_dtDataType == SDT_TEXT && ev->m_arg[i].m_inf.m_pText)
                printf("  text[%d]=%s\n", i, ev->m_arg[i].m_inf.m_pText);
            else
                printf("  int[%d]=%d\n", i, ev->m_arg[i].m_inf.m_int);
        }
        return 1;
    }
    }
    return 0;
}

static void SetTestClipboardImage()
{
    HDC screen = GetDC(NULL);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, 1200, 900);
    HGDIOBJ old = SelectObject(mem, bmp);
    RECT r = { 0, 0, 1200, 900 };
    HBRUSH blue = CreateSolidBrush(RGB(30, 111, 184));
    FillRect(mem, &r, blue);
    DeleteObject(blue);
    HBRUSH yellow = CreateSolidBrush(RGB(255, 200, 40));
    RECT r2 = { 100, 100, 1100, 800 };
    FillRect(mem, &r2, yellow);
    DeleteObject(yellow);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(NULL, screen);

    if (OpenClipboard(NULL))
    {
        EmptyClipboard();
        SetClipboardData(CF_BITMAP, bmp);   // 剪贴板接管 bitmap
        CloseClipboard();
        printf("clipboard image set\n");
    }
}

static void SetTestClipboardRtf()
{
    const char* rtf =
        "{\\rtf1\\ansi\\deff0{\\fonttbl{\\f0 Microsoft YaHei;}}\\f0\\fs28 "
        "普通文本  \\b 粗体\\b0   \\i 斜体\\i0   \\ul 下划线\\ulnone}";
    if (!OpenClipboard(NULL))
        return;
    EmptyClipboard();
    UINT fmt = RegisterClipboardFormatA("Rich Text Format");
    if (fmt != 0)
    {
        int len = (int)strlen(rtf) + 1;
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, len);
        if (mem != NULL)
        {
            void* dst = GlobalLock(mem);
            if (dst != NULL)
            {
                memcpy(dst, rtf, len);
                GlobalUnlock(mem);
                SetClipboardData(fmt, mem);
            }
        }
    }
    CloseClipboard();
    printf("clipboard rtf set\n");
}

static void Pump(int ms)
{
    DWORD end = GetTickCount() + ms;
    while (GetTickCount() < end)
    {
        MSG msg;
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        Sleep(5);
    }
}

static BOOL SaveWindowBmp(HWND hwnd, const char* path)
{
    RECT rc;
    GetWindowRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0)
        return FALSE;

    HDC screen = GetDC(NULL);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, w, h);
    HGDIOBJ old = SelectObject(mem, bmp);
    BitBlt(mem, 0, 0, w, h, screen, rc.left, rc.top, SRCCOPY);
    SelectObject(mem, old);

    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    ZeroMemory(&fh, sizeof(fh));
    ZeroMemory(&ih, sizeof(ih));
    ih.biSize = sizeof(ih);
    ih.biWidth = w;
    ih.biHeight = h;
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    ih.biCompression = BI_RGB;
    DWORD stride = ((w * 3 + 3) & ~3);
    DWORD imgSize = stride * h;

    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + imgSize;

    BYTE* pixels = (BYTE*)malloc(imgSize);
    GetDIBits(mem, bmp, 0, h, pixels, (BITMAPINFO*)&ih, DIB_RGB_COLORS);

    FILE* f = NULL;
    fopen_s(&f, path, "wb");
    BOOL ok = FALSE;
    if (f)
    {
        fwrite(&fh, sizeof(fh), 1, f);
        fwrite(&ih, sizeof(ih), 1, f);
        fwrite(pixels, imgSize, 1, f);
        fclose(f);
        ok = TRUE;
    }

    free(pixels);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(NULL, screen);
    return ok;
}

static MDATA_INF CallMember(int typeIndex, int unitId, int cmdPos, const char* text)
{
    MDATA_INF ret;
    ZeroMemory(&ret, sizeof(ret));
    PLIB_DATA_TYPE_INFO t = &g_lib->m_pDataType[typeIndex];
    MDATA_INF args[2];
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = unitId;
    if (text != NULL)
    {
        args[1].m_dtDataType = SDT_TEXT;
        args[1].m_pText = (char*)text;
    }
    g_lib->m_pCmdsFunc[t->m_pnCmdsIndex[cmdPos]](&ret, text != NULL ? 2 : 1, args);
    return ret;
}

static HUNIT Make(int kind, HWND parent, int x, int y, int w, int h, int id, BOOL design)
{
    if (kind < 0 || kind >= g_lib->m_nDataTypeCount)
        return NULL;
    PLIB_DATA_TYPE_INFO t = &g_lib->m_pDataType[kind];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    if (!create)
        return NULL;
    HUNIT u = (kind == 0 && g_useWindowBlob)
        ? create((LPBYTE)&g_windowBlob, sizeof(g_windowBlob), 0, parent, id, NULL, x, y, w, h,
                 1, id, NULL, design)
        : create(NULL, 0, 0, parent, id, NULL, x, y, w, h,
                 1, id, NULL, design);
    if (u)
        g_units[g_unitCount++] = u;
    return u;
}

static void SetTextProp(int typeIndex, HUNIT unit, int index, const char* text)
{
    PLIB_DATA_TYPE_INFO t = &g_lib->m_pDataType[typeIndex];
    PFN_NOTIFY_PROPERTY_CHANGED notify =
        (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!notify)
        return;
    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_szText = (LPTSTR)text;
    notify(unit, index, &v, NULL);
}

static void SetIntProp(int typeIndex, HUNIT unit, int index, int value)
{
    PLIB_DATA_TYPE_INFO t = &g_lib->m_pDataType[typeIndex];
    PFN_NOTIFY_PROPERTY_CHANGED notify =
        (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!notify)
        return;
    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_int = value;
    notify(unit, index, &v, NULL);
}

static void SetDblProp(int typeIndex, HUNIT unit, int index, double value)
{
    PLIB_DATA_TYPE_INFO t = &g_lib->m_pDataType[typeIndex];
    PFN_NOTIFY_PROPERTY_CHANGED notify =
        (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!notify)
        return;
    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_double = value;
    notify(unit, index, &v, NULL);
}

static void SetBoolProp(int typeIndex, HUNIT unit, int index, BOOL value)
{
    PLIB_DATA_TYPE_INFO t = &g_lib->m_pDataType[typeIndex];
    PFN_NOTIFY_PROPERTY_CHANGED notify =
        (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!notify)
        return;
    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_bool = value;
    notify(unit, index, &v, NULL);
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        printf("usage: demo <fne> [design|native|image|full|menu]\n");
        return 2;
    }

    const char* mode = argc > 2 ? argv[2] : "";
    BOOL design = (lstrcmpA(mode, "design") == 0);
    BOOL nativeOnly = (lstrcmpA(mode, "native") == 0);
    BOOL imageMode = (lstrcmpA(mode, "image") == 0);
    BOOL fullMode = (lstrcmpA(mode, "full") == 0);
    if (getenv("ELWP_DEMO_OPAQUE") != NULL)
    {
        ZeroMemory(&g_windowBlob, sizeof(g_windowBlob));
        g_windowBlob.magic = ELWP_MAGIC;
        g_windowBlob.version = ELWP_BLOB_VERSION;
        g_windowBlob.kind = K_WINDOW;
        g_windowBlob.winTransparent = 0;
        g_windowBlob.hideHost = 1;
        g_windowBlob.radius = 18;
        g_windowBlob.bg = RGB(255, 255, 255);
        strcpy_s(g_windowBlob.title, sizeof(g_windowBlob.title), "WPF 窗口");
        g_useWindowBlob = TRUE;
    }

    BOOL menuMode = (lstrcmpA(mode, "menu") == 0);
    BOOL menuOpenMode = (lstrcmpA(mode, "menuopen") == 0);
    BOOL contextMode = (lstrcmpA(mode, "context") == 0);
    BOOL statusMode = (lstrcmpA(mode, "status") == 0);
    BOOL notifyMode = (lstrcmpA(mode, "notify") == 0);
    BOOL toolbarMode = (lstrcmpA(mode, "toolbar") == 0);
    BOOL shapeMode = (lstrcmpA(mode, "shape") == 0);
    BOOL mediaMode = (lstrcmpA(mode, "media") == 0);
    BOOL webMode = (lstrcmpA(mode, "web") == 0);
    BOOL aeroMode = (lstrcmpA(mode, "aero") == 0);
    BOOL aero100Mode = (lstrcmpA(mode, "aero100") == 0);
    BOOL aeroBorderMode = (lstrcmpA(mode, "aeroborder") == 0);
    BOOL aeroSolidMode = (lstrcmpA(mode, "aerosolid") == 0);
    BOOL menuTitleMode = (lstrcmpA(mode, "menutitle") == 0);
    BOOL layoutMode = (lstrcmpA(mode, "layout") == 0);
    BOOL layout2Mode = (lstrcmpA(mode, "layout2") == 0);
    BOOL layoutDesignMode = (lstrcmpA(mode, "layoutdesign") == 0);
    BOOL alignMode = (lstrcmpA(mode, "align") == 0);
    BOOL borderMode = (lstrcmpA(mode, "border") == 0);
    BOOL scrollMode = (lstrcmpA(mode, "scroll") == 0);
    BOOL extraMode = (lstrcmpA(mode, "extra") == 0);
    BOOL extraDesignMode = (lstrcmpA(mode, "extradesign") == 0);
    BOOL nestedMode = (lstrcmpA(mode, "nesteddesign") == 0);
    BOOL nestTabsMode = (lstrcmpA(mode, "nesttabs") == 0);
    BOOL tabStyleMode = (lstrcmpA(mode, "tabstyle") == 0);
    BOOL labelMode = (lstrcmpA(mode, "label") == 0);
    BOOL editMode = (lstrcmpA(mode, "edit") == 0);
    BOOL frostMode = (lstrcmpA(mode, "frost") == 0);
    BOOL pwdMode = (lstrcmpA(mode, "pwd") == 0);
    BOOL richMode = (lstrcmpA(mode, "rich") == 0);
    BOOL richDesignMode = (lstrcmpA(mode, "richdesign") == 0);
    BOOL richNativeMode = (lstrcmpA(mode, "richnative") == 0);
    BOOL checkMode = (lstrcmpA(mode, "check") == 0);
    BOOL checkDesignMode = (lstrcmpA(mode, "checkdesign") == 0);
    BOOL checkNativeMode = (lstrcmpA(mode, "checknative") == 0);
    if (richDesignMode) { design = TRUE; richMode = TRUE; }
    if (richNativeMode) { nativeOnly = TRUE; richMode = TRUE; }
    if (checkDesignMode) { design = TRUE; checkMode = TRUE; }
    if (checkNativeMode) { nativeOnly = TRUE; checkMode = TRUE; }
    BOOL radioMode = (lstrcmpA(mode, "radio") == 0);
    BOOL radioDesignMode = (lstrcmpA(mode, "radiodesign") == 0);
    BOOL radioNativeMode = (lstrcmpA(mode, "radionative") == 0);
    if (radioDesignMode) { design = TRUE; radioMode = TRUE; }
    if (radioNativeMode) { nativeOnly = TRUE; radioMode = TRUE; }
    BOOL toggleMode = (lstrcmpA(mode, "toggle") == 0);
    BOOL toggleDesignMode = (lstrcmpA(mode, "toggledesign") == 0);
    BOOL toggleNativeMode = (lstrcmpA(mode, "togglenative") == 0);
    if (toggleDesignMode) { design = TRUE; toggleMode = TRUE; }
    if (toggleNativeMode) { nativeOnly = TRUE; toggleMode = TRUE; }
    BOOL comboMode = (lstrcmpA(mode, "combo") == 0);
    BOOL comboDesignMode = (lstrcmpA(mode, "combodesign") == 0);
    BOOL comboNativeMode = (lstrcmpA(mode, "combonative") == 0);
    if (comboDesignMode) { design = TRUE; comboMode = TRUE; }
    if (comboNativeMode) { nativeOnly = TRUE; comboMode = TRUE; }
    BOOL numberMode = (lstrcmpA(mode, "number") == 0);
    BOOL numberDesignMode = (lstrcmpA(mode, "numberdesign") == 0);
    BOOL numberNativeMode = (lstrcmpA(mode, "numbernative") == 0);
    if (numberDesignMode) { design = TRUE; numberMode = TRUE; }
    if (numberNativeMode) { nativeOnly = TRUE; numberMode = TRUE; }
    BOOL sliderMode = (lstrcmpA(mode, "slider") == 0);
    BOOL sliderDesignMode = (lstrcmpA(mode, "sliderdesign") == 0);
    BOOL sliderNativeMode = (lstrcmpA(mode, "slidernative") == 0);
    if (sliderDesignMode) { design = TRUE; sliderMode = TRUE; }
    if (sliderNativeMode) { nativeOnly = TRUE; sliderMode = TRUE; }
    BOOL progressMode = (lstrcmpA(mode, "progress") == 0);
    BOOL progressDesignMode = (lstrcmpA(mode, "progressdesign") == 0);
    BOOL progressNativeMode = (lstrcmpA(mode, "progressnative") == 0);
    if (progressDesignMode) { design = TRUE; progressMode = TRUE; }
    if (progressNativeMode) { nativeOnly = TRUE; progressMode = TRUE; }
    BOOL imageBoxMode = (lstrcmpA(mode, "image") == 0);
    BOOL imageDesignMode = (lstrcmpA(mode, "imagedesign") == 0);
    BOOL imageNativeMode = (lstrcmpA(mode, "imagenative") == 0);
    if (imageDesignMode) { design = TRUE; imageBoxMode = TRUE; }
    if (imageNativeMode) { nativeOnly = TRUE; imageBoxMode = TRUE; }
    BOOL linkMode = (lstrcmpA(mode, "link") == 0);
    BOOL linkDesignMode = (lstrcmpA(mode, "linkdesign") == 0);
    BOOL linkNativeMode = (lstrcmpA(mode, "linknative") == 0);
    if (linkDesignMode) { design = TRUE; linkMode = TRUE; }
    if (linkNativeMode) { nativeOnly = TRUE; linkMode = TRUE; }
    BOOL tipMode = (lstrcmpA(mode, "tip") == 0);
    BOOL tipDesignMode = (lstrcmpA(mode, "tipdesign") == 0);
    BOOL tipNativeMode = (lstrcmpA(mode, "tipnative") == 0);
    if (tipDesignMode) { design = TRUE; tipMode = TRUE; }
    if (tipNativeMode) { nativeOnly = TRUE; tipMode = TRUE; }
    BOOL sepMode = (lstrcmpA(mode, "separator") == 0);
    BOOL sepDesignMode = (lstrcmpA(mode, "separatordesign") == 0);
    BOOL sepNativeMode = (lstrcmpA(mode, "separatornative") == 0);
    if (sepDesignMode) { design = TRUE; sepMode = TRUE; }
    if (sepNativeMode) { nativeOnly = TRUE; sepMode = TRUE; }
    BOOL dateMode = (lstrcmpA(mode, "date") == 0);
    BOOL dateDesignMode = (lstrcmpA(mode, "datedesign") == 0);
    BOOL dateNativeMode = (lstrcmpA(mode, "datenative") == 0);
    if (dateDesignMode) { design = TRUE; dateMode = TRUE; }
    if (dateNativeMode) { nativeOnly = TRUE; dateMode = TRUE; }
    BOOL calendarMode = (lstrcmpA(mode, "calendar") == 0);
    BOOL calendarDesignMode = (lstrcmpA(mode, "calendardesign") == 0);
    BOOL calendarNativeMode = (lstrcmpA(mode, "calendarnative") == 0);
    if (calendarDesignMode) { design = TRUE; calendarMode = TRUE; }
    if (calendarNativeMode) { nativeOnly = TRUE; calendarMode = TRUE; }
    BOOL colorPickMode = (lstrcmpA(mode, "color") == 0);
    BOOL colorPickDesignMode = (lstrcmpA(mode, "colordesign") == 0);
    BOOL colorPickNativeMode = (lstrcmpA(mode, "colornative") == 0);
    if (colorPickDesignMode) { design = TRUE; colorPickMode = TRUE; }
    if (colorPickNativeMode) { nativeOnly = TRUE; colorPickMode = TRUE; }
    BOOL loadingMode = (lstrcmpA(mode, "loading") == 0);
    BOOL loadingDesignMode = (lstrcmpA(mode, "loadingdesign") == 0);
    BOOL loadingNativeMode = (lstrcmpA(mode, "loadingnative") == 0);
    if (loadingDesignMode) { design = TRUE; loadingMode = TRUE; }
    if (loadingNativeMode) { nativeOnly = TRUE; loadingMode = TRUE; }
    BOOL listMode = (lstrcmpA(mode, "list") == 0);
    BOOL listDesignMode = (lstrcmpA(mode, "listdesign") == 0);
    BOOL listNativeMode = (lstrcmpA(mode, "listnative") == 0);
    if (listDesignMode) { design = TRUE; listMode = TRUE; }
    if (listNativeMode) { nativeOnly = TRUE; listMode = TRUE; }
    BOOL viewMode = (lstrcmpA(mode, "view") == 0);
    BOOL viewDesignMode = (lstrcmpA(mode, "viewdesign") == 0);
    BOOL viewNativeMode = (lstrcmpA(mode, "viewnative") == 0);
    if (viewDesignMode) { design = TRUE; viewMode = TRUE; }
    if (viewNativeMode) { nativeOnly = TRUE; viewMode = TRUE; }
    BOOL tableMode = (lstrcmpA(mode, "table") == 0);
    BOOL tableDesignMode = (lstrcmpA(mode, "tabledesign") == 0);
    BOOL tableNativeMode = (lstrcmpA(mode, "tablenative") == 0);
    if (tableDesignMode) { design = TRUE; tableMode = TRUE; }
    if (tableNativeMode) { nativeOnly = TRUE; tableMode = TRUE; }
    BOOL treeMode = (lstrcmpA(mode, "tree") == 0);
    BOOL treeDesignMode = (lstrcmpA(mode, "treedesign") == 0);
    BOOL treeNativeMode = (lstrcmpA(mode, "treenative") == 0);
    if (treeDesignMode) { design = TRUE; treeMode = TRUE; }
    if (treeNativeMode) { nativeOnly = TRUE; treeMode = TRUE; }
    BOOL dataMode = (lstrcmpA(mode, "data") == 0);
    BOOL bindMode = (lstrcmpA(mode, "bind") == 0);
    BOOL bindNativeMode = (lstrcmpA(mode, "bindnative") == 0);
    if (bindNativeMode) { nativeOnly = TRUE; bindMode = TRUE; }
    BOOL dialogMode = (lstrcmpA(mode, "dialog") == 0);
    BOOL richPasteMode = (lstrcmpA(mode, "richpaste") == 0);
    BOOL richRtfMode = (lstrcmpA(mode, "richrtf") == 0);
    BOOL richCmdMode = (lstrcmpA(mode, "richcmd") == 0);
    BOOL utf8Mode = (lstrcmpA(mode, "utf8") == 0);
    BOOL pwdDesignMode = (lstrcmpA(mode, "pwdesign") == 0);
    BOOL pwdNativeMode = (lstrcmpA(mode, "pwdnative") == 0);
    if (pwdDesignMode) { design = TRUE; pwdMode = TRUE; }
    if (pwdNativeMode) { nativeOnly = TRUE; pwdMode = TRUE; }
    BOOL editDesignMode = (lstrcmpA(mode, "editdesign") == 0);
    BOOL editNativeMode = (lstrcmpA(mode, "editnative") == 0);
    if (editDesignMode) { design = TRUE; editMode = TRUE; }
    if (editNativeMode) { nativeOnly = TRUE; editMode = TRUE; }
    if (nestedMode) design = TRUE;
    if (extraDesignMode) { design = TRUE; extraMode = TRUE; }
    if (layoutDesignMode)
    {
        design = TRUE;
        layoutMode = TRUE;
    }

    if (richPasteMode)
        SetTestClipboardImage();
    if (richRtfMode)
        SetTestClipboardRtf();

    // demo 进程自己感知 DPI，保证屏幕截图坐标与窗口坐标一致。
    {
        HMODULE u32 = GetModuleHandleA("user32.dll");
        typedef BOOL (WINAPI *PFN_SET)(HANDLE);
        PFN_SET set = (PFN_SET)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (set) set((HANDLE)-4);
    }

    if (nativeOnly || design)
    {
        SetEnvironmentVariableA("ELWP_NO_WPF", "1");
    }
    else
    {
        SetEnvironmentVariableA("ELWP_TRACE", "1");
        SetEnvironmentVariableA("ELWP_TOPMOST", "1");
        SetEnvironmentVariableA("ELWP_DEMO_CAPTURE", "1");   // 截图时临时隐藏窗口抓桌面
    }

    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod)
    {
        printf("LoadLibrary failed %lu\n", GetLastError());
        return 3;
    }
    PFN_GET_LIB_INFO fn = (PFN_GET_LIB_INFO)GetProcAddress(mod, "GetNewInf");
    if (!fn) return 4;
    g_lib = fn();
    if (!g_lib) return 5;

    if (utf8Mode)
    {
        MDATA_INF ret, arg;
        ZeroMemory(&ret, sizeof(ret));
        ZeroMemory(&arg, sizeof(arg));
        arg.m_bool = TRUE;
        arg.m_dtDataType = SDT_BOOL;
        g_lib->m_pCmdsFunc[34](&ret, 1, &arg);   // 置UTF8模式
        printf("utf8 mode enabled\n");
    }
    if ((layoutMode || layout2Mode) && g_lib->m_nDataTypeCount < 9)
    {
        printf("layout components are not built into this library (types=%d)\n",
               g_lib->m_nDataTypeCount);
        return 6;
    }
    g_lib->m_pfnNotify(NL_SYS_NOTIFY_FUNCTION, (DWORD)(INT_PTR)&StubNotify, 0);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hbrBackground = aeroSolidMode ? CreateSolidBrush(RGB(64, 120, 200))
                                     : (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = "ELWPDemoHost";
    RegisterClassA(&wc);

    HWND host = CreateWindowExA(0, "ELWPDemoHost", "ELanguageWPF - demo",
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                80, 80, 900, 620, NULL, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(host, SW_SHOW);
    if (aeroSolidMode)
        SetForegroundWindow(host);
    UpdateWindow(host);

    if (tabStyleMode)
    {
        Make(0, host, 40, 40, 700, 460, 101, design);
        Make(12, host, 70, 100, 220, 280, 901, design);
        Make(12, host, 360, 100, 220, 280, 902, design);
        if (!design && g_unitCount >= 3)
        {
            SetTextProp(12, g_units[1], 7, "第一页\n第二页\n第三页\n第四页");
            SetIntProp(12, g_units[1], 8, 2);   // 左
            SetIntProp(12, g_units[1], 9, 0);   // 横排
            SetIntProp(12, g_units[1], 17, 64); // 宽 64
            SetTextProp(12, g_units[2], 7, "第一页\n第二页\n第三页\n第四页");
            SetIntProp(12, g_units[2], 8, 2);   // 左
            SetIntProp(12, g_units[2], 9, 1);   // 竖排
            SetIntProp(12, g_units[2], 18, 120);// 高 120
        }
    }
    else if (nestedMode)
    {
        // 嵌套绑定：分组框里放标签页，标签页里放按钮
        Make(0, host, 40, 40, 620, 440, 101, design);
        Make(11, host, 60, 80, 340, 300, 801, design);
        Make(12, host, 80, 110, 280, 200, 802, design);
        Make(2,  host, 110, 160, 180, 40, 803, design);
        Make(2,  host, 200, 220, 140, 36, 804, design);
        if (!design)
        {
            SetIntProp(2, g_units[3], 29, 0);   // 页 = 0
            SetIntProp(2, g_units[4], 29, 1);   // 页 = 1
        }
        if (design)
        {
            RECT gr;
            GetWindowRect((HWND)g_units[1], &gr);
            POINT gp = { gr.left, gr.top };
            MapWindowPoints(HWND_DESKTOP, GetParent((HWND)g_units[1]), &gp, 1);
            BOOL mok = SetWindowPos((HWND)g_units[1], NULL, gp.x + 30, gp.y + 20, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            printf("move group ok=%d err=%lu parent=%p gp=%ld,%ld\\n", mok, GetLastError(),
                   (void*)GetParent((HWND)g_units[1]), (long)gp.x, (long)gp.y);
            Pump(300);
            {
                RECT gchk;
                GetWindowRect((HWND)g_units[1], &gchk);
                printf("group after move=%ld,%ld\\n", (long)gchk.left, (long)gchk.top);
            }
            char p1[MAX_PATH];
            GetModuleFileNameA(NULL, p1, MAX_PATH);
            char* c1 = strrchr(p1, '\\');
            if (c1) c1[1] = 0;
            lstrcatA(p1, "demo-nested-group.bmp");
            SaveWindowBmp(host, p1);

            RECT tr;
            GetWindowRect((HWND)g_units[2], &tr);
            POINT tp = { tr.left, tr.top };
            MapWindowPoints(HWND_DESKTOP, GetParent((HWND)g_units[2]), &tp, 1);
            SetWindowPos((HWND)g_units[2], NULL, tp.x - 20, tp.y - 10, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            Pump(300);
            char p2[MAX_PATH];
            GetModuleFileNameA(NULL, p2, MAX_PATH);
            char* c2 = strrchr(p2, '\\');
            if (c2) c2[1] = 0;
            lstrcatA(p2, "demo-nested-tab.bmp");
            SaveWindowBmp(host, p2);

            for (int k = 2; k <= 4; k++)
            {
                RECT rr;
                GetWindowRect((HWND)g_units[k], &rr);
                printf("nested unit[%d] rect=%ld,%ld,%ld,%ld\n", k,
                       (long)rr.left, (long)rr.top, (long)rr.right, (long)rr.bottom);
            }
        }
    }
    else if (extraMode)
    {
        // A12-A16：分组框 / 标签页 / 展开面板 / 分割条 / 弹出层
        Make(0, host, 40, 40, 620, 440, 101, design);
        Make(11, host, 60, 90, 240, 140, 701, design);
        Make(2,  host, 80, 130, 180, 40, 702, design);
        Make(12, host, 320, 90, 280, 120, 703, design);
        Make(2,  host, 350, 150, 100, 36, 710, design);
        Make(2,  host, 470, 150, 100, 36, 711, design);
        Make(13, host, 60, 250, 240, 150, 704, design);
        Make(2,  host, 80, 290, 180, 36, 705, design);
        Make(2,  host, 80, 340, 180, 36, 706, design);
        Make(14, host, 320, 250, 8, 150, 707, design);
        Make(15, host, 350, 280, 200, 100, 708, design);
        Make(2,  host, 370, 315, 160, 40, 709, design);
        if (!design && g_unitCount >= 12)
        {
            SetTextProp(11, g_units[1], 0, "分组框");
            SetTextProp(2, g_units[2], 0, "分组内按钮");
            SetTextProp(12, g_units[3], 7, "首页\n设置\n关于");
            SetTextProp(2, g_units[4], 0, "第 1 页");
            SetIntProp(2, g_units[4], 29, 0);    // 页 = 0
            SetTextProp(2, g_units[5], 0, "第 2 页");
            SetIntProp(2, g_units[5], 29, 2);    // 页 = 2
            SetTextProp(13, g_units[6], 0, "展开面板");
            SetTextProp(2, g_units[7], 0, "展开项 1");
            SetTextProp(2, g_units[8], 0, "展开项 2");
            SetTextProp(2, g_units[11], 0, "弹出层按钮");
        }
        if (design && g_unitCount >= 2)
        {
            RECT gr2;
            GetWindowRect((HWND)g_units[1], &gr2);
            POINT gp = { gr2.left, gr2.top };
            MapWindowPoints(HWND_DESKTOP, GetParent((HWND)g_units[1]), &gp, 1);
            SetWindowPos((HWND)g_units[1], NULL, gp.x + 40, gp.y + 30, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            Pump(300);
        }
    }
    else if (scrollMode)
    {
        // 滚动视图：viewport 内放 7 个按钮，运行时滚轮向下滚动
        Make(0, host, 40, 40, 560, 400, 101, design);
        Make(10, host, 70, 110, 360, 220, 601, design);
        for (int i = 0; i < 5; i++)
            Make(2, host, 90, 120 + i * 52, 300, 38, 602 + i, design);
        if (!design && g_unitCount >= 6)
        {
            for (int i = 0; i < 5; i++)
            {
                char text[64];
                wsprintfA(text, "滚动项 %d", i + 1);
                SetTextProp(2, g_units[2 + i], 0, text);
            }
        }
    }
    else if (borderMode)
    {
        // 装饰边框：窗口 + 边框 + 边框内的按钮
        Make(0, host, 40, 40, 560, 400, 101, design);
        Make(9, host, 80, 100, 360, 220, 501, design);
        Make(2, host, 120, 140, 160, 44, 502, design);
        if (!design && g_unitCount >= 3)
            SetTextProp(2, g_units[2], 0, "边框内的按钮");
    }
    else if (editMode)
    {
        // B02 编辑框：单行 / 提示文字 / 多行 / 只读 / 最大长度 / 组件效果
        Make(0, host, 40, 40, 680, 470, 101, design);
        Make(17, host, 70, 100, 420, 36, 401, design);
        Make(17, host, 70, 150, 420, 36, 402, design);
        Make(17, host, 70, 200, 420, 100, 403, design);
        Make(17, host, 70, 315, 200, 36, 404, design);
        Make(17, host, 290, 315, 200, 36, 405, design);
        Make(17, host, 70, 365, 420, 36, 406, design);
        Make(17, host, 70, 415, 200, 36, 407, design);
        if (!design && g_unitCount >= 8)
        {
            SetTextProp(17, g_units[1], 0, "单行编辑框：可以直接输入");
            SetIntProp(17, g_units[1], 3, 15);

            SetTextProp(17, g_units[2], 1, "请输入用户名（提示文字）");
            SetTextProp(17, g_units[2], 0, "");

            SetTextProp(17, g_units[3], 0, "多行编辑框：第一行\r\n第二行，支持换行和滚动。");
            SetBoolProp(17, g_units[3], 9, TRUE);      // 多行

            SetTextProp(17, g_units[4], 0, "只读文本");
            SetBoolProp(17, g_units[4], 10, TRUE);     // 只读
            SetIntProp(17, g_units[4], 12, RGB(244, 244, 244));

            SetTextProp(17, g_units[5], 1, "最多 8 个字");
            SetIntProp(17, g_units[5], 11, 8);         // 最大长度

            SetTextProp(17, g_units[6], 0, "组件效果：投影");
            SetIntProp(17, g_units[6], 12, RGB(255, 255, 255));
            SetIntProp(17, g_units[6], 20, 1);         // 组件效果 = 投影
            SetIntProp(17, g_units[6], 21, RGB(80, 80, 80));
            SetIntProp(17, g_units[6], 22, 12);
            SetIntProp(17, g_units[6], 23, 4);
            SetIntProp(17, g_units[6], 25, 60);

            // 仅背景透明、边框保留
            SetTextProp(17, g_units[7], 0, "透明背景（边框保留）");
            SetBoolProp(17, g_units[7], 32, TRUE);     // 透明背景
            SetIntProp(17, g_units[7], 13, RGB(30, 111, 184));
            SetIntProp(17, g_units[7], 19, 2);         // 边框粗细
        }
    }
    else if (pwdMode)
    {
        // B03 密码框：掩码 / 提示文字 / 只读 / 最大长度 / 透明背景 / 磨砂
        Make(0, host, 40, 40, 660, 470, 101, design);
        Make(18, host, 70, 100, 420, 36, 801, design);
        Make(18, host, 70, 150, 420, 36, 802, design);
        Make(18, host, 70, 200, 200, 36, 803, design);
        Make(18, host, 290, 200, 200, 36, 804, design);
        Make(18, host, 70, 250, 420, 36, 805, design);
        Make(16, host, 70, 300, 420, 70, 806, design);
        Make(18, host, 90, 315, 380, 40, 807, design);
        if (!design && g_unitCount >= 8)
        {
            SetTextProp(18, g_units[1], 0, "abc123");
            SetIntProp(18, g_units[1], 3, 16);

            SetTextProp(18, g_units[2], 1, "请输入密码");

            SetTextProp(18, g_units[3], 0, "不可编辑");
            SetBoolProp(18, g_units[3], 7, TRUE);      // 只读
            SetIntProp(18, g_units[3], 9, RGB(244, 244, 244));

            SetTextProp(18, g_units[4], 1, "最多 6 位");
            SetIntProp(18, g_units[4], 8, 6);          // 最大长度

            SetTextProp(18, g_units[5], 0, "透明背景密码框");
            SetBoolProp(18, g_units[5], 29, TRUE);     // 透明背景
            SetIntProp(18, g_units[5], 10, RGB(30, 111, 184));
            SetIntProp(18, g_units[5], 16, 2);         // 边框粗细

            SetTextProp(16, g_units[6], 0, "磨砂背景 PASSWORD 0123456789");
            SetIntProp(16, g_units[6], 2, 28);
            SetIntProp(16, g_units[6], 6, 1);

            SetTextProp(18, g_units[7], 0, "磨砂密码");
            SetIntProp(18, g_units[7], 3, 18);
            SetBoolProp(18, g_units[7], 30, TRUE);     // 磨砂
            SetIntProp(18, g_units[7], 31, 12);
        }
    }
    else if (richMode)
    {
        // B04 富文本框：多行 / 富文本格式 / 提示文字 / 只读 / 磨砂
        Make(0, host, 40, 40, 660, 500, 101, design);
        Make(19, host, 70, 100, 420, 120, 901, design);
        Make(19, host, 70, 240, 420, 60, 902, design);
        Make(19, host, 70, 320, 200, 60, 903, design);
        Make(16, host, 70, 390, 420, 60, 904, design);
        Make(19, host, 90, 400, 380, 40, 905, design);
        if (!design && g_unitCount >= 6)
        {
            SetTextProp(19, g_units[1], 0, "富文本框第一行\r\n第二行：加粗、斜体、下划线");
            SetIntProp(19, g_units[1], 3, 16);
            SetBoolProp(19, g_units[1], 4, TRUE);
            SetBoolProp(19, g_units[1], 5, TRUE);
            SetBoolProp(19, g_units[1], 6, TRUE);
            SetIntProp(19, g_units[1], 7, 0);
            SetIntProp(19, g_units[1], 8, 0);

            SetTextProp(19, g_units[2], 1, "请输入富文本");

            SetTextProp(19, g_units[3], 0, "只读富文本");
            SetBoolProp(19, g_units[3], 9, TRUE);
            SetIntProp(19, g_units[3], 10, RGB(244, 244, 244));

            SetTextProp(16, g_units[4], 0, "磨砂背景 RICH 0123456789");
            SetIntProp(16, g_units[4], 2, 24);
            SetIntProp(16, g_units[4], 6, 1);

            SetTextProp(19, g_units[5], 0, "磨砂富文本");
            SetIntProp(19, g_units[5], 3, 18);
            SetBoolProp(19, g_units[5], 31, TRUE);
            SetIntProp(19, g_units[5], 32, 12);
        }
    }
    else if (richCmdMode)
    {
        // 成员命令：编辑框/富文本框 加入文本、加入RTF、加入图片、取RTF/置RTF
        Make(0, host, 40, 40, 620, 460, 101, design);
        Make(17, host, 70, 90, 480, 40, 1301, design);
        Make(19, host, 70, 150, 480, 250, 1302, design);
        if (!design && g_unitCount >= 3)
        {
            SetTextProp(17, g_units[1], 0, "编辑框：");
            SetTextProp(19, g_units[2], 0, "富文本：");
            Pump(1000);
            CallMember(17, 1301, 2, " 追加文本");
            CallMember(19, 1302, 2, " 追加TEXT");
            CallMember(19, 1302, 4, "{\\rtf1\\ansi\\b RTF-粗体\\b0}");
            CallMember(19, 1302, 5, "native\\res\\icon_richtext.bmp");
            MDATA_INF rtf = CallMember(19, 1302, 6, NULL);
            printf("GetRtf length=%d\n", rtf.m_pText ? (int)strlen(rtf.m_pText) : -1);
            if (rtf.m_pText)
            {
                // 再置回同一份 RTF，验证 SetRtf 与取RTF 往返
                CallMember(19, 1302, 7, rtf.m_pText);
                free(rtf.m_pText);
            }
            Pump(1200);
        }
    }
    else if (richRtfMode)
    {
        // 富文本 RTF 粘贴：普通/粗体/斜体/下划线
        Make(0, host, 40, 40, 620, 420, 101, design);
        Make(19, host, 70, 100, 420, 200, 1202, design);
        if (!design && g_unitCount >= 2)
            SetTextProp(19, g_units[1], 0, "RTF 粘贴测试：");
    }
    else if (richPasteMode)
    {
        // 复现：富文本框粘贴图片
        Make(0, host, 40, 40, 620, 420, 101, design);
        Make(19, host, 70, 100, 420, 200, 1201, design);
        if (!design && g_unitCount >= 2)
        {
            SetTextProp(19, g_units[1], 0, "粘贴图片测试：");
            SetTextProp(19, g_units[1], 1, "点击这里后按 Ctrl+V 粘贴图片");
        }
    }
    else if (utf8Mode)
    {
        // 全局 UTF-8 模式：编辑框/富文本框直接使用 UTF-8 文本（emoji/生僻字）
        Make(0, host, 40, 40, 620, 420, 101, design);
        Make(17, host, 70, 100, 480, 40, 1501, design);
        Make(19, host, 70, 160, 480, 200, 1502, design);
        Make(2, host, 70, 380, 220, 40, 1503, design);
        Make(16, host, 320, 380, 220, 40, 1504, design);
        Make(23, host, 70, 300, 480, 40, 1505, design);
        if (!design && g_unitCount >= 6)
        {
            const char* u8 = "UTF8: \xF0\x9F\x98\x80 \xE4\xB8\xAD\xE6\x96\x87 \xF0\xA0\x80\x80";
            SetTextProp(17, g_units[1], 0, u8);
            SetTextProp(19, g_units[2], 0, u8);
            SetTextProp(2, g_units[3], 0, "\xE6\x8C\x89\xE9\x92\xAE \xF0\x9F\x98\x80 \xE4\xB8\xAD\xE6\x96\x87");
            SetTextProp(16, g_units[4], 0, "\xE6\xA0\x87\xE7\xAD\xBE \xF0\xA0\x80\x80");
            SetTextProp(23, g_units[5], 0, "A\nB\nC");
            SetIntProp(23, g_units[5], 1, 1);
            Pump(1200);
            MDATA_INF t = CallMember(17, 1501, 1, NULL);
            printf("utf8 edit text bytes=%d [%s]\n", t.m_pText ? (int)strlen(t.m_pText) : -1,
                   t.m_pText ? t.m_pText : "");
            if (t.m_pText) free(t.m_pText);
            MDATA_INF r = CallMember(19, 1502, 1, NULL);
            printf("utf8 rich text bytes=%d [%s]\n", r.m_pText ? (int)strlen(r.m_pText) : -1,
                   r.m_pText ? r.m_pText : "");
            if (r.m_pText) free(r.m_pText);

            // 导出/导入：编辑框纯文本、富文本框 RTF
            CallMember(17, 1501, 4, "build\\tools\\utf8-edit.txt");
            CallMember(19, 1502, 8, "build\\tools\\utf8-rich.txt");
            CallMember(19, 1502, 10, "build\\tools\\utf8-rich.rtf");
            CallMember(17, 1501, 3, NULL);
            CallMember(17, 1501, 5, "build\\tools\\utf8-edit.txt");
            CallMember(19, 1502, 3, NULL);
            CallMember(19, 1502, 9, "build\\tools\\utf8-rich.txt");
            Pump(1200);

            // UTF-8 字节集 API：取文本字节集 / 用字节集设置文本
            MDATA_INF binArg[2];
            MDATA_INF binRet;
            ZeroMemory(binArg, sizeof(binArg));
            ZeroMemory(&binRet, sizeof(binRet));
            MDATA_INF hw = CallMember(17, 1501, 0, NULL);   // 取编辑框句柄
            binArg[0].m_int = hw.m_int;
            binArg[0].m_dtDataType = SDT_INT;
            g_lib->m_pCmdsFunc[39](&binRet, 1, binArg);   // 取UTF8文本字节
            if (binRet.m_pBin)
            {
                int blen = *(int*)(binRet.m_pBin + 4);
                printf("utf8 bin len=%d\n", blen);
                const char* setText = "\xE5\xAD\x97\xE8\x8A\x82\xE9\x9B\x86 \xF0\x9F\x98\x80";
                int setLen = (int)strlen(setText);
                BYTE* bin = (BYTE*)malloc(8 + setLen);
                *(int*)bin = 1;
                *(int*)(bin + 4) = setLen;
                memcpy(bin + 8, setText, setLen);
                binArg[1].m_pBin = bin;
                binArg[1].m_dtDataType = SDT_BIN;
                ZeroMemory(&binRet, sizeof(binRet));
                g_lib->m_pCmdsFunc[40](&binRet, 2, binArg);
                {
                    PLIB_DATA_TYPE_INFO tc = &g_lib->m_pDataType[23];
                    MDATA_INF ca[3];
                    ZeroMemory(ca, sizeof(ca));
                    ca[0].m_unit.m_dwFormID = 1;
                    ca[0].m_unit.m_dwUnitID = 1505;
                    ca[1].m_int = 1;
                    ca[2].m_pBin = bin;
                    ca[2].m_dtDataType = SDT_BIN;
                    ZeroMemory(&binRet, sizeof(binRet));
                    g_lib->m_pCmdsFunc[tc->m_pnCmdsIndex[10]](&binRet, 3, ca);
                }
                free(bin);
                Pump(800);
            }
        }
    }
    else if (dateMode)
    {
        // B16 日期选择：日期 / 最小最大日期 / 格式
        Make(0, host, 40, 40, 520, 300, 101, design);
        Make(31, host, 70, 90, 260, 38, 2401, design);
        Make(31, host, 70, 150, 260, 38, 2402, design);
        Make(16, host, 70, 220, 300, 30, 2403, design);
        if (!design && g_unitCount >= 4)
        {
            SetTextProp(31, g_units[1], 0, "2026-12-09");
            SetTextProp(31, g_units[1], 2, "2020-01-01");
            SetTextProp(31, g_units[1], 3, "2030-12-31");
            SetTextProp(31, g_units[2], 0, "2026-01-01");
            SetBoolProp(31, g_units[2], 18, TRUE);
            SetIntProp(31, g_units[2], 19, 10);
            SetTextProp(16, g_units[3], 0, "日期选择 2026-12-09");
            PLIB_DATA_TYPE_INFO dt = &g_lib->m_pDataType[31];
            MDATA_INF tsArgs[2];
            ZeroMemory(tsArgs, sizeof(tsArgs));
            tsArgs[0].m_unit.m_dwFormID = 1;
            tsArgs[0].m_unit.m_dwUnitID = 2401;
            tsArgs[1].m_int = 10;
            tsArgs[1].m_dtDataType = SDT_INT;
            MDATA_INF tsRet;
            ZeroMemory(&tsRet, sizeof(tsRet));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[4]](&tsRet, 2, tsArgs);
            printf("date timestamp10: %I64d\n", tsRet.m_int64);

            ZeroMemory(&tsRet, sizeof(tsRet));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[4]](&tsRet, 1, tsArgs);   // 不传位数=默认 10 位
            printf("date timestamp(default): %I64d\n", tsRet.m_int64);

            tsArgs[1].m_int = 13;
            ZeroMemory(&tsRet, sizeof(tsRet));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[4]](&tsRet, 2, tsArgs);
            printf("date timestamp13: %I64d\n", tsRet.m_int64);
        }
    }
    else if (dataMode)
    {
        Make(0, host, 40, 40, 520, 300, 101, design);
        Make(39, host, 10, 10, 1, 1, 3201, design);
        Make(16, host, 80, 80, 380, 26, 3202, design);
        if (!design && g_unitCount >= 3)
        {
            PLIB_DATA_TYPE_INFO dt = &g_lib->m_pDataType[39];
            MDATA_INF dargs[3];
            MDATA_INF dret;
            dargs[0].m_unit.m_dwFormID = 1;
            dargs[0].m_unit.m_dwUnitID = 3201;
            dargs[1].m_pText = (LPTSTR)"{\"a\":{\"b\":[10,20,30]},\"name\":\"test\"}";
            ZeroMemory(&dret, sizeof(dret));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[0]](&dret, 2, dargs);
            dargs[1].m_pText = (LPTSTR)"a.b[1]";
            ZeroMemory(&dret, sizeof(dret));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[1]](&dret, 2, dargs);
            printf("data json: %s\n", dret.m_pText ? dret.m_pText : "");
            if (dret.m_pText) free(dret.m_pText);
            dargs[1].m_pText = (LPTSTR)"a.b";
            ZeroMemory(&dret, sizeof(dret));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[2]](&dret, 2, dargs);
            printf("data json array: %d\n", dret.m_int);

            dargs[1].m_pText = (LPTSTR)"<root><item id=\"1\">A</item><item id=\"2\">B</item></root>";
            ZeroMemory(&dret, sizeof(dret));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[4]](&dret, 2, dargs);
            dargs[1].m_pText = (LPTSTR)"root/item[1]";
            ZeroMemory(&dret, sizeof(dret));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[5]](&dret, 2, dargs);
            printf("data xml: %s\n", dret.m_pText ? dret.m_pText : "");
            if (dret.m_pText) free(dret.m_pText);
            dargs[2].m_pText = (LPTSTR)"id";
            ZeroMemory(&dret, sizeof(dret));
            g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[6]](&dret, 3, dargs);
            printf("data xml attr: %s\n", dret.m_pText ? dret.m_pText : "");
            if (dret.m_pText) free(dret.m_pText);
            SetTextProp(16, g_units[2], 0, "数据工具：JSON/XML 路径查询");
        }
    }
    else if (treeMode)
    {
        Make(0, host, 40, 40, 520, 340, 101, design);
        Make(38, host, 80, 80, 360, 220, 3101, design);
        Make(16, host, 80, 320, 380, 26, 3102, design);
        if (!design && g_unitCount >= 3)
        {
            SetTextProp(38, g_units[1], 0, "根节点 1\n\t子节点 1\n\t\t孙节点 1\n\t子节点 2\n根节点 2");
            SetIntProp(38, g_units[1], 1, 1);
            SetTextProp(16, g_units[2], 0, "树型框：缩进文本建树");

            PLIB_DATA_TYPE_INFO trt = &g_lib->m_pDataType[38];
            MDATA_INF targs[2];
            MDATA_INF tret;
            ZeroMemory(targs, sizeof(targs));
            targs[0].m_unit.m_dwFormID = 1;
            targs[0].m_unit.m_dwUnitID = 3101;
            targs[1].m_pText = (LPTSTR)"{\"名字\":\"根\",\"子项\":[{\"编号\":1,\"文本\":\"A\"},{\"编号\":2,\"文本\":\"B\"}],\"启用\":true}";
            ZeroMemory(&tret, sizeof(tret));
            g_lib->m_pCmdsFunc[trt->m_pnCmdsIndex[10]](&tret, 2, targs);   // 解析JSON
            printf("tree json nodes: %d\n", tret.m_int);
        }
    }
    else if (tableMode)
    {
        // C03 数据表格：多列 + 虚表导入
        Make(0, host, 40, 40, 560, 360, 101, design);
        Make(37, host, 80, 80, 460, 250, 3001, design);
        Make(16, host, 80, 340, 430, 26, 3002, design);
        if (!design && g_unitCount >= 3)
        {
            SetTextProp(37, g_units[1], 1, "名称:120,类型:80,说明:220");
            SetIntProp(37, g_units[1], 35, (int)RGB(232, 240, 250));   // 交替背景色
            SetBoolProp(37, g_units[1], 36, TRUE);                     // 可编辑
            SetBoolProp(37, g_units[1], 37, TRUE);                     // 显示行号
            PLIB_DATA_TYPE_INFO tt = &g_lib->m_pDataType[37];
            MDATA_INF targs[3];
            MDATA_INF tret;
            ZeroMemory(targs, sizeof(targs));
            targs[0].m_unit.m_dwFormID = 1;
            targs[0].m_unit.m_dwUnitID = 3001;
            targs[1].m_pText = (LPTSTR)"Alpha,文本,第一项\nBeta,数字,第二项\nGamma,日期,第三项";
            targs[2].m_int = 2;   // CSV
            ZeroMemory(&tret, sizeof(tret));
            g_lib->m_pCmdsFunc[tt->m_pnCmdsIndex[16]](&tret, 3, targs);
            SetTextProp(16, g_units[2], 0, "数据表格：CSV 虚表导入");

            MDATA_INF sargs[4];
            ZeroMemory(sargs, sizeof(sargs));
            sargs[0].m_unit.m_dwFormID = 1;
            sargs[0].m_unit.m_dwUnitID = 3001;
            sargs[1].m_int = 1;
            sargs[2].m_int = 4;   // 计数
            ZeroMemory(&tret, sizeof(tret));
            g_lib->m_pCmdsFunc[tt->m_pnCmdsIndex[17]](&tret, 3, sargs);   // 统计列
            printf("table count: %d\n", tret.m_int);

            sargs[2].m_pText = (LPTSTR)"文本";
            sargs[3].m_int = 1;   // 等于
            ZeroMemory(&tret, sizeof(tret));
            g_lib->m_pCmdsFunc[tt->m_pnCmdsIndex[18]](&tret, 4, sargs);   // 筛选
            printf("table filter: %d\n", tret.m_int);
            ZeroMemory(&tret, sizeof(tret));
            g_lib->m_pCmdsFunc[tt->m_pnCmdsIndex[19]](&tret, 1, sargs);   // 取消筛选
        }
    }
    else if (viewMode)
    {
        // C02 列表视图：详情 / 列表
        Make(0, host, 40, 40, 560, 360, 101, design);
        Make(36, host, 80, 80, 440, 220, 2901, design);
        Make(36, host, 80, 310, 440, 80, 2902, design);
        Make(16, host, 80, 400, 430, 26, 2903, design);
        if (!design && g_unitCount >= 4)
        {
            SetTextProp(36, g_units[1], 0, "Alpha\t文本\t第一项\nBeta\t数字\t第二项\nGamma\t日期\t第三项");
            SetTextProp(36, g_units[1], 1, "名称:120,类型:80,说明:220");
            SetIntProp(36, g_units[1], 5, 1);
            SetIntProp(36, g_units[1], 2, 1);

            SetTextProp(36, g_units[2], 0, "列表模式 1\n列表模式 2\n列表模式 3");
            SetIntProp(36, g_units[2], 5, 0);
            SetTextProp(16, g_units[3], 0, "列表视图：详情 / 列表");

            PLIB_DATA_TYPE_INFO vt = &g_lib->m_pDataType[36];
            MDATA_INF vargs[4];
            MDATA_INF vret;
            ZeroMemory(vargs, sizeof(vargs));
            vargs[0].m_unit.m_dwFormID = 1;
            vargs[0].m_unit.m_dwUnitID = 2901;
            ZeroMemory(&vret, sizeof(vret));
            g_lib->m_pCmdsFunc[vt->m_pnCmdsIndex[10]](&vret, 1, vargs);   // 取列数
            printf("view column count: %d\n", vret.m_int);

            vargs[1].m_int = 3;
            vargs[2].m_pText = (LPTSTR)"备注";
            vargs[3].m_int = 100;
            ZeroMemory(&vret, sizeof(vret));
            g_lib->m_pCmdsFunc[vt->m_pnCmdsIndex[11]](&vret, 4, vargs);   // 插入列
            ZeroMemory(&vret, sizeof(vret));
            g_lib->m_pCmdsFunc[vt->m_pnCmdsIndex[14]](&vret, 2, vargs);   // 取列标题
            printf("view column 3: %s\n", vret.m_pText ? vret.m_pText : "(null)");
            if (vret.m_pText) free(vret.m_pText);

            vargs[2].m_pText = (LPTSTR)"备注X";
            ZeroMemory(&vret, sizeof(vret));
            g_lib->m_pCmdsFunc[vt->m_pnCmdsIndex[12]](&vret, 3, vargs);   // 置列标题
            vargs[2].m_pText = (LPTSTR)"备注";
            ZeroMemory(&vret, sizeof(vret));
            g_lib->m_pCmdsFunc[vt->m_pnCmdsIndex[12]](&vret, 3, vargs);

            MDATA_INF iargs[3];
            ZeroMemory(iargs, sizeof(iargs));
            iargs[0].m_unit.m_dwFormID = 1;
            iargs[0].m_unit.m_dwUnitID = 2901;
            iargs[1].m_int = 0;
            iargs[2].m_pText = (LPTSTR)"Alpha\t文本\t第一项\t备注A";
            ZeroMemory(&vret, sizeof(vret));
            g_lib->m_pCmdsFunc[vt->m_pnCmdsIndex[9]](&vret, 3, iargs);   // 置项目文本

            MDATA_INF imps[3];
            ZeroMemory(imps, sizeof(imps));
            imps[0].m_unit.m_dwFormID = 1;
            imps[0].m_unit.m_dwUnitID = 2901;
            imps[1].m_pText = (LPTSTR)"甲\t乙\t丙\n1\t2\t3\n4\t5\t6";
            imps[2].m_int = 1;                                        // 第一行作表头
            ZeroMemory(&vret, sizeof(vret));
            g_lib->m_pCmdsFunc[vt->m_pnCmdsIndex[16]](&vret, 3, imps);   // 导入虚表
            ZeroMemory(&vret, sizeof(vret));
            g_lib->m_pCmdsFunc[vt->m_pnCmdsIndex[1]](&vret, 1, imps);    // 取项目数
            printf("view virtual rows: %d\n", vret.m_int);
        }
    }
    else if (bindMode)
    {
        // C07 数据绑定：数据集合 -> 数据表格 + 分页条
        Make(0, host, 40, 40, 720, 520, 101, design);
        Make(41, host, 80, 90, 80, 24, 4101, design);      // WPF数据集合（非可视）
        Make(37, host, 80, 80, 620, 360, 4102, design);     // WPF数据表格
        Make(40, host, 80, 450, 620, 32, 4103, design);     // WPF分页条
        Make(16, host, 80, 492, 620, 24, 4104, design);     // 说明
        if (!design && g_unitCount >= 5)
        {
            SetTextProp(41, g_units[1], 0,
                "1\t苹果\t红色水果\n2\t香蕉\t黄色水果\n3\t橙子\t橙色水果\n"
                "4\t葡萄\t紫色水果\n5\t西瓜\t绿色水果\n6\t草莓\t红色浆果\n"
                "7\t柠檬\t黄色水果\n8\t樱桃\t红色小果\n9\t芒果\t热带水果\n"
                "10\t菠萝\t热带水果\n11\t蓝莓\t蓝色浆果\n12\t猕猴桃\t绿色水果");
            SetTextProp(41, g_units[1], 1, "编号:70,名称:160,说明:300");

            // 追加到 1000 行，验证动态行存储 + WPF 虚拟化（属性块本身只有 4096 字节）。
            PLIB_DATA_TYPE_INFO dt = &g_lib->m_pDataType[41];
            for (int i = 13; i <= 1000; i++)
            {
                char row[64];
                sprintf_s(row, sizeof(row), "%d\t项目%d\t说明%d", i, i, i);
                MDATA_INF dargs[2];
                MDATA_INF dret;
                ZeroMemory(dargs, sizeof(dargs));
                dargs[0].m_unit.m_dwFormID = 1;
                dargs[0].m_unit.m_dwUnitID = 4101;
                dargs[1].m_pText = row;
                ZeroMemory(&dret, sizeof(dret));
                g_lib->m_pCmdsFunc[dt->m_pnCmdsIndex[5]](&dret, 2, dargs);   // 加行
            }

            SetIntProp(40, g_units[3], 2, 5);                   // 每页 5 条
            SetIntProp(40, g_units[3], 9, (int)(INT_PTR)g_units[1]);  // 分页条 数据源
            SetIntProp(37, g_units[2], 42, (int)(INT_PTR)g_units[3]); // 表格 分页条

            PLIB_DATA_TYPE_INFO tt = &g_lib->m_pDataType[37];
            MDATA_INF bargs[2];
            MDATA_INF bret;
            ZeroMemory(bargs, sizeof(bargs));
            bargs[0].m_unit.m_dwFormID = 1;
            bargs[0].m_unit.m_dwUnitID = 4102;
            bargs[1].m_int = (int)(INT_PTR)g_units[1];
            ZeroMemory(&bret, sizeof(bret));
            g_lib->m_pCmdsFunc[tt->m_pnCmdsIndex[25]](&bret, 2, bargs);  // 绑定数据集合
            printf("bind table: %d\n", bret.m_bool);

            ZeroMemory(&bret, sizeof(bret));
            g_lib->m_pCmdsFunc[tt->m_pnCmdsIndex[1]](&bret, 1, bargs);   // 取项目数
            printf("bind table rows: %d\n", bret.m_int);

            PLIB_DATA_TYPE_INFO tpt = &g_lib->m_pDataType[40];
            ZeroMemory(&bargs, sizeof(bargs));
            bargs[0].m_unit.m_dwFormID = 1;
            bargs[0].m_unit.m_dwUnitID = 4103;
            ZeroMemory(&bret, sizeof(bret));
            g_lib->m_pCmdsFunc[tpt->m_pnCmdsIndex[7]](&bret, 1, bargs);  // 取总页数
            printf("bind pager pages: %d\n", bret.m_int);

            SetTextProp(16, g_units[4], 0, "数据绑定：WPF数据集合 1000 行 → 数据表格 + 分页条（每页 5 条，虚拟化）");
        }
    }
    else if (dialogMode)
    {
        // D06 消息框：超时 1 秒自动关闭，验证“超时自动取消”返回 2。
        Make(0, host, 40, 40, 520, 320, 101, design);
        Pump(500);

        MDATA_INF dargs[3];
        MDATA_INF dret;
        ZeroMemory(dargs, sizeof(dargs));
        dargs[0].m_pText = (LPTSTR)"这条消息 1 秒后自动关闭";
        dargs[1].m_pText = (LPTSTR)"WPF 超时消息框";
        dargs[2].m_int = 1000;
        ZeroMemory(&dret, sizeof(dret));
        g_lib->m_pCmdsFunc[170](&dret, 3, dargs);          // WPF信息框(超时 1000ms)
        printf("dialog timeout result: %d\n", dret.m_int);
    }
    else if (listMode)
    {
        // C01 列表框：单选 / 多选
        Make(0, host, 40, 40, 560, 360, 101, design);
        Make(35, host, 80, 80, 220, 220, 2801, design);
        Make(35, host, 330, 80, 220, 220, 2802, design);
        Make(16, host, 80, 330, 430, 26, 2803, design);
        if (!design && g_unitCount >= 4)
        {
            SetTextProp(35, g_units[1], 0, "苹果\n香蕉\n橙子\n葡萄\n西瓜");
            SetIntProp(35, g_units[1], 1, 1);
            SetIntProp(35, g_units[1], 5, 15);
            SetIntProp(35, g_units[1], 10, (int)RGB(30, 111, 184));

            SetTextProp(35, g_units[2], 0, "项目 1\n项目 2\n项目 3\n项目 4");
            SetBoolProp(35, g_units[2], 2, TRUE);
            SetBoolProp(35, g_units[2], 3, TRUE);
            SetTextProp(16, g_units[3], 0, "列表框：单选 / 多选");

            PLIB_DATA_TYPE_INFO lt = &g_lib->m_pDataType[35];
            MDATA_INF largs[3];
            ZeroMemory(largs, sizeof(largs));
            largs[0].m_unit.m_dwFormID = 1;
            largs[0].m_unit.m_dwUnitID = 2801;
            MDATA_INF lret;
            ZeroMemory(&lret, sizeof(lret));
            g_lib->m_pCmdsFunc[lt->m_pnCmdsIndex[1]](&lret, 1, largs);   // 取项目数
            printf("list count: %d\n", lret.m_int);
            ZeroMemory(&lret, sizeof(lret));
            g_lib->m_pCmdsFunc[lt->m_pnCmdsIndex[2]](&lret, 1, largs);   // 取选中项
            printf("list selected: %d\n", lret.m_int);
        }
    }
    else if (loadingMode)
    {
        // B19 等待动画：环形 / 圆点 / 脉冲
        Make(0, host, 40, 40, 560, 360, 101, design);
        Make(34, host, 90, 90, 110, 110, 2701, design);
        Make(34, host, 240, 90, 110, 110, 2702, design);
        Make(34, host, 390, 90, 110, 110, 2703, design);
        Make(16, host, 90, 250, 430, 26, 2704, design);
        if (!design && g_unitCount >= 5)
        {
            SetIntProp(34, g_units[1], 0, 0);
            SetIntProp(34, g_units[1], 1, 4);
            SetIntProp(34, g_units[1], 3, 360);
            SetBoolProp(34, g_units[1], 4, TRUE);
            SetIntProp(34, g_units[1], 5, (int)RGB(30, 111, 184));

            SetIntProp(34, g_units[2], 0, 1);
            SetIntProp(34, g_units[2], 1, 5);
            SetIntProp(34, g_units[2], 3, 240);
            SetIntProp(34, g_units[2], 5, (int)RGB(220, 90, 50));

            SetIntProp(34, g_units[3], 0, 2);
            SetIntProp(34, g_units[3], 1, 4);
            SetIntProp(34, g_units[3], 3, 180);
            SetIntProp(34, g_units[3], 5, (int)RGB(76, 175, 80));

            SetTextProp(16, g_units[4], 0, "等待动画：环形 / 圆点 / 脉冲");
            PLIB_DATA_TYPE_INFO lt = &g_lib->m_pDataType[34];
            MDATA_INF largs[1];
            ZeroMemory(largs, sizeof(largs));
            largs[0].m_unit.m_dwFormID = 1;
            largs[0].m_unit.m_dwUnitID = 2702;
            MDATA_INF lret;
            ZeroMemory(&lret, sizeof(lret));
            g_lib->m_pCmdsFunc[lt->m_pnCmdsIndex[2]](&lret, 1, largs);   // 停止
            ZeroMemory(&lret, sizeof(lret));
            g_lib->m_pCmdsFunc[lt->m_pnCmdsIndex[3]](&lret, 1, largs);   // 取状态
            printf("loading state after stop: %d\n", lret.m_int);
            ZeroMemory(&lret, sizeof(lret));
            g_lib->m_pCmdsFunc[lt->m_pnCmdsIndex[1]](&lret, 1, largs);   // 开始
            ZeroMemory(&lret, sizeof(lret));
            g_lib->m_pCmdsFunc[lt->m_pnCmdsIndex[3]](&lret, 1, largs);
            printf("loading state after start: %d\n", lret.m_int);
        }
    }
    else if (colorPickMode)
    {        // B18 颜色选择器：色块 / 预设色板 + 透明度 / 自定义色板
        Make(0, host, 40, 40, 900, 620, 101, design);
        Make(33, host, 170, 70, 260, 40, 2601, design);
        Make(33, host, 170, 130, 260, 40, 2602, design);
        Make(33, host, 170, 190, 260, 40, 2603, design);
        Make(33, host, 560, 70, 300, 300, 2605, design);
        Make(16, host, 170, 490, 560, 26, 2604, design);
        if (!design && g_unitCount >= 6)
        {
            SetIntProp(33, g_units[1], 0, (int)RGB(58, 110, 165));
            SetBoolProp(33, g_units[1], 17, TRUE);              // 磨砂
            SetIntProp(33, g_units[1], 18, 12);
            SetIntProp(33, g_units[2], 0, (int)RGB(244, 67, 54));
            SetIntProp(33, g_units[2], 1, 160);
            SetBoolProp(33, g_units[2], 2, TRUE);              // 显示透明度
            SetTextProp(33, g_units[2], 3, "#123456\n#654321\n#00AAFF\n#FFAA00");
            SetIntProp(33, g_units[3], 0, (int)RGB(76, 175, 80));
            SetIntProp(33, g_units[3], 4, 20);                  // 字号
            SetBoolProp(33, g_units[4], 19, TRUE);              // 面板模式
            SetIntProp(33, g_units[4], 0, (int)RGB(156, 39, 176));
            SetTextProp(16, g_units[5], 0, "颜色选择器：左列弹出面板，右侧为面板模式");

            PLIB_DATA_TYPE_INFO ct = &g_lib->m_pDataType[33];
            MDATA_INF cargs[2];
            ZeroMemory(cargs, sizeof(cargs));
            cargs[0].m_unit.m_dwFormID = 1;
            cargs[0].m_unit.m_dwUnitID = 2601;
            MDATA_INF cret;
            ZeroMemory(&cret, sizeof(cret));
            g_lib->m_pCmdsFunc[ct->m_pnCmdsIndex[1]](&cret, 1, cargs);   // 取颜色
            printf("color picker value: %d (%06X)\n", cret.m_int, (unsigned)cret.m_int);
            ZeroMemory(&cret, sizeof(cret));
            g_lib->m_pCmdsFunc[ct->m_pnCmdsIndex[2]](&cret, 1, cargs);   // 取色值
            printf("color picker hex: %s\n", cret.m_pText ? cret.m_pText : "(null)");
            if (cret.m_pText) free(cret.m_pText);

            // 打开第一个颜色选择器的面板：WPF 是预设色板 Popup，原生是自定义取色面板
            CallMember(33, 2601, 4, NULL);
            Pump(400);
        }
    }
    else if (calendarMode)
    {
        // B17 日历：单日 / 日期范围 / 显示周数 / 显示今天
        Make(0, host, 40, 40, 560, 360, 101, design);
        Make(32, host, 70, 70, 260, 240, 2501, design);
        Make(32, host, 360, 70, 200, 240, 2502, design);
        Make(16, host, 70, 330, 480, 24, 2503, design);
        if (!design && g_unitCount >= 4)
        {
            SetTextProp(32, g_units[1], 0, "2026-12-09");
            SetTextProp(32, g_units[1], 1, "2020-01-01");
            SetTextProp(32, g_units[1], 2, "2030-12-31");
            SetBoolProp(32, g_units[1], 4, TRUE);       // 显示今天

            SetTextProp(32, g_units[2], 0, "2026-12-20");
            SetBoolProp(32, g_units[2], 3, TRUE);        // 显示周数
            SetIntProp(32, g_units[2], 5, 1);            // 日期范围
            SetIntProp(32, g_units[2], 7, (int)RGB(180, 200, 230));

            SetTextProp(16, g_units[3], 0, "日历 2026-12-09");
            PLIB_DATA_TYPE_INFO ct = &g_lib->m_pDataType[32];
            MDATA_INF tsArgs[2];
            ZeroMemory(tsArgs, sizeof(tsArgs));
            tsArgs[0].m_unit.m_dwFormID = 1;
            tsArgs[0].m_unit.m_dwUnitID = 2501;
            tsArgs[1].m_int = 10;
            tsArgs[1].m_dtDataType = SDT_INT;
            MDATA_INF tsRet;
            ZeroMemory(&tsRet, sizeof(tsRet));
            g_lib->m_pCmdsFunc[ct->m_pnCmdsIndex[3]](&tsRet, 2, tsArgs);
            printf("calendar timestamp10: %I64d\n", tsRet.m_int64);

            ZeroMemory(&tsRet, sizeof(tsRet));
            g_lib->m_pCmdsFunc[ct->m_pnCmdsIndex[3]](&tsRet, 1, tsArgs);   // 不传位数=默认 10 位
            printf("calendar timestamp(default): %I64d\n", tsRet.m_int64);

            tsArgs[1].m_int = 13;
            ZeroMemory(&tsRet, sizeof(tsRet));
            g_lib->m_pCmdsFunc[ct->m_pnCmdsIndex[3]](&tsRet, 2, tsArgs);
            printf("calendar timestamp13: %I64d\n", tsRet.m_int64);
        }
    }
    else if (sepMode)
    {
        // B15 分隔线：水平 / 垂直 / 粗线 / 不同颜色
        Make(0, host, 40, 40, 520, 300, 101, design);
        Make(30, host, 70, 80, 420, 2, 2301, design);
        Make(30, host, 70, 110, 420, 1, 2302, design);
        Make(30, host, 70, 130, 1, 150, 2303, design);
        Make(30, host, 90, 140, 300, 8, 2304, design);
        if (!design && g_unitCount >= 5)
        {
            SetIntProp(30, g_units[2], 0, 1);
            SetIntProp(30, g_units[2], 1, 1);
            SetIntProp(30, g_units[3], 1, 8);
        }
    }
    else if (tipMode)
    {
        // B14 提示：显示/隐藏/自动隐藏/磨砂
        Make(0, host, 40, 40, 560, 320, 101, design);
        Make(29, host, 70, 90, 300, 60, 2201, design);
        Make(29, host, 70, 170, 300, 50, 2202, design);
        Make(16, host, 70, 240, 300, 50, 2203, design);
        Make(29, host, 90, 250, 260, 34, 2204, design);
        if (!design && g_unitCount >= 5)
        {
            SetTextProp(29, g_units[1], 0, "这是一条提示气泡，2 秒后自动隐藏。");
            SetIntProp(29, g_units[1], 1, 2000);
            if (!nativeOnly) CallMember(29, 2201, 1, NULL); // 显示提示

            SetTextProp(29, g_units[2], 0, "手动显示的提示");
            SetIntProp(29, g_units[2], 1, 0);
            if (!nativeOnly) CallMember(29, 2202, 1, NULL);

            SetTextProp(16, g_units[3], 0, "磨砂背景 TIP 0123456789");
            SetIntProp(16, g_units[3], 2, 20);
            SetIntProp(16, g_units[3], 6, 1);
            SetTextProp(29, g_units[4], 0, "磨砂提示");
            SetBoolProp(29, g_units[4], 30, TRUE);
            SetIntProp(29, g_units[4], 31, 12);
        }
    }
    else if (linkMode)
    {
        // B13 超链接：普通 / 大字号 / 禁用 / 磨砂
        Make(0, host, 40, 40, 560, 320, 101, design);
        Make(28, host, 70, 90, 400, 32, 2101, design);
        Make(28, host, 70, 140, 400, 44, 2102, design);
        Make(28, host, 70, 200, 400, 32, 2103, design);
        Make(16, host, 70, 250, 400, 50, 2104, design);
        Make(28, host, 90, 260, 360, 30, 2105, design);
        if (!design && g_unitCount >= 6)
        {
            SetTextProp(28, g_units[1], 0, "打开 ELanguageWPF GitHub");
            SetTextProp(28, g_units[1], 1, "https://github.com/shiguregthb/ELanguageWPF");

            SetTextProp(28, g_units[2], 0, "大字号链接");
            SetTextProp(28, g_units[2], 1, "https://github.com/shiguregthb/ELanguageWPF");
            SetIntProp(28, g_units[2], 3, 22);
            SetBoolProp(28, g_units[2], 4, TRUE);

            SetTextProp(28, g_units[3], 0, "禁用链接");
            SetBoolProp(28, g_units[3], 6, FALSE);

            SetTextProp(16, g_units[4], 0, "磨砂背景 LINK 0123456789");
            SetIntProp(16, g_units[4], 2, 20);
            SetIntProp(16, g_units[4], 6, 1);
            SetTextProp(28, g_units[5], 0, "磨砂超链接");
            SetBoolProp(28, g_units[5], 32, TRUE);
            SetIntProp(28, g_units[5], 33, 12);
        }
    }
    else if (imageBoxMode)
    {
        // B12 图片框：本地 PNG / APNG / GAF / 网络 URL / 平铺
        Make(0, host, 40, 40, 620, 430, 101, design);
        Make(27, host, 70, 90, 220, 140, 2001, design);
        Make(27, host, 310, 90, 220, 140, 2002, design);
        Make(27, host, 70, 250, 220, 140, 2003, design);
        Make(27, host, 310, 250, 220, 140, 2004, design);
        if (!design && g_unitCount >= 5)
        {
            char png[260], apng[260], gaf[260], url[260];
            GetFullPathNameA("build\\tools\\D3445.gaf.bin", 260, png, NULL);
            GetFullPathNameA("build\\tools\\progress-fill-apng.png", 260, apng, NULL);
            GetFullPathNameA("build\\tools\\test.gaf", 260, gaf, NULL);
            lstrcpyA(url, "http://127.0.0.1:8877/test.gaf");
            SetTextProp(27, g_units[1], 0, png);
            SetTextProp(27, g_units[1], 25, "IDLE");
            MDATA_INF seq = CallMember(27, 2001, 4, NULL);
            printf("sequences:\n%s\n", seq.m_pText ? seq.m_pText : "(empty)");            SetIntProp(27, g_units[1], 1, 1);
            SetTextProp(27, g_units[2], 0, apng);
            SetIntProp(27, g_units[2], 1, 1);
            SetTextProp(27, g_units[3], 0, gaf);
            SetIntProp(27, g_units[3], 1, 1);
            SetTextProp(27, g_units[4], 0, url);
            SetIntProp(27, g_units[4], 1, 1);
            Pump(2500);
        }
    }
    else if (progressMode)
    {
        // B11 进度条：系统样式 / 自定义图片 / 不确定 / 垂直 / 禁用
        Make(0, host, 40, 40, 560, 430, 101, design);
        Make(26, host, 70, 100, 440, 36, 1901, design);
        Make(26, host, 70, 150, 440, 36, 1902, design);
        Make(26, host, 70, 200, 440, 36, 1903, design);
        Make(26, host, 70, 250, 300, 36, 1904, design);
        Make(26, host, 380, 250, 120, 120, 1905, design);
        if (!design && g_unitCount >= 6)
        {
            SetDblProp(26, g_units[1], 2, 40);

            char bg[260], fill[260], thumb[260], apng[260], gaf[260];
            GetFullPathNameA("build\\tools\\progress-bg.png", 260, bg, NULL);
            GetFullPathNameA("build\\tools\\progress-fill.png", 260, fill, NULL);
            GetFullPathNameA("build\\tools\\progress-thumb.png", 260, thumb, NULL);
            GetFullPathNameA("build\\tools\\progress-fill-apng.png", 260, apng, NULL);
            GetFullPathNameA("build\\tools\\test.gaf", 260, gaf, NULL);
            SetBoolProp(26, g_units[2], 6, FALSE);
            SetDblProp(26, g_units[2], 2, 65);
            SetBoolProp(26, g_units[2], 4, TRUE);
            SetTextProp(26, g_units[2], 7, bg);
            SetTextProp(26, g_units[2], 8, apng);
            SetTextProp(26, g_units[2], 9, thumb);

            SetBoolProp(26, g_units[3], 5, TRUE);
            SetBoolProp(26, g_units[3], 4, TRUE);

            SetDblProp(26, g_units[4], 2, 70);
            SetBoolProp(26, g_units[4], 6, FALSE);
            SetTextProp(26, g_units[4], 8, gaf);

            SetDblProp(26, g_units[5], 2, 55);
            SetBoolProp(26, g_units[5], 6, FALSE);
            SetIntProp(26, g_units[5], 3, 1);
            SetTextProp(26, g_units[5], 8, fill);
        }
    }
    else if (sliderMode)
    {
        // B10 滑块：水平/显示数值/垂直/禁用/磨砂
        Make(0, host, 40, 40, 560, 380, 101, design);
        Make(25, host, 70, 100, 440, 50, 1801, design);
        Make(25, host, 70, 170, 300, 36, 1802, design);
        Make(25, host, 70, 220, 300, 36, 1803, design);
        Make(25, host, 70, 270, 300, 36, 1804, design);
        Make(16, host, 330, 160, 180, 50, 1805, design);
        Make(25, host, 340, 170, 160, 36, 1806, design);
        if (!design && g_unitCount >= 7)
        {
            SetDblProp(25, g_units[1], 0, 0);
            SetDblProp(25, g_units[1], 1, 100);
            SetDblProp(25, g_units[1], 2, 30);
            SetDblProp(25, g_units[1], 3, 1);
            SetBoolProp(25, g_units[1], 5, TRUE);

            SetDblProp(25, g_units[2], 0, 0);
            SetDblProp(25, g_units[2], 1, 10);
            SetDblProp(25, g_units[2], 2, 4);
            SetDblProp(25, g_units[2], 3, 1);
            SetBoolProp(25, g_units[2], 5, TRUE);

            SetDblProp(25, g_units[3], 0, 0);
            SetDblProp(25, g_units[3], 1, 100);
            SetDblProp(25, g_units[3], 2, 60);
            SetIntProp(25, g_units[3], 4, 1);

            SetBoolProp(25, g_units[4], 6, FALSE);

            SetTextProp(16, g_units[5], 0, "磨砂背景 SLIDER 0123456789");
            SetIntProp(16, g_units[5], 2, 20);
            SetIntProp(16, g_units[5], 6, 1);
            SetDblProp(25, g_units[6], 2, 75);
            SetBoolProp(25, g_units[6], 34, TRUE);
            SetIntProp(25, g_units[6], 35, 12);
        }
    }
    else if (numberMode)
    {
        // B09 数值框：整数/小数/禁用/磨砂
        Make(0, host, 40, 40, 560, 360, 101, design);
        Make(24, host, 70, 100, 240, 40, 1701, design);
        Make(24, host, 70, 160, 240, 40, 1702, design);
        Make(24, host, 70, 220, 240, 40, 1703, design);
        Make(16, host, 330, 100, 180, 50, 1704, design);
        Make(24, host, 340, 110, 160, 36, 1705, design);
        if (!design && g_unitCount >= 6)
        {
            SetDblProp(24, g_units[1], 0, 42);
            SetDblProp(24, g_units[1], 1, 0);
            SetDblProp(24, g_units[1], 2, 100);
            SetDblProp(24, g_units[1], 3, 1);

            SetDblProp(24, g_units[2], 0, 12);
            SetIntProp(24, g_units[2], 4, 2);
            SetDblProp(24, g_units[2], 3, 0.5);

            SetBoolProp(24, g_units[3], 6, FALSE);

            SetTextProp(16, g_units[4], 0, "磨砂背景 NUMBER 0123456789");
            SetIntProp(16, g_units[4], 2, 20);
            SetIntProp(16, g_units[4], 6, 1);
            SetDblProp(24, g_units[5], 0, 7);
            SetBoolProp(24, g_units[5], 33, TRUE);
            SetIntProp(24, g_units[5], 34, 12);
        }
    }
    else if (comboMode)
    {
        // B08 组合框：普通/可编辑/禁用/磨砂
        Make(0, host, 40, 40, 560, 430, 101, design);
        Make(23, host, 70, 100, 300, 40, 1601, design);
        Make(23, host, 70, 170, 300, 40, 1602, design);
        Make(23, host, 70, 240, 300, 40, 1603, design);
        Make(16, host, 70, 330, 300, 40, 1604, design);
        Make(23, host, 90, 340, 260, 36, 1605, design);
        if (!design && g_unitCount >= 6)
        {
            SetTextProp(23, g_units[1], 0, "选项 A\n选项 B\n选项 C");
            SetIntProp(23, g_units[1], 1, 1);

            SetTextProp(23, g_units[2], 0, "红色\n绿色\n蓝色");
            SetBoolProp(23, g_units[2], 2, TRUE);
            SetTextProp(23, g_units[2], 3, "可直接输入");
            SetIntProp(23, g_units[2], 1, 0);

            SetTextProp(23, g_units[3], 0, "禁用组合");
            SetBoolProp(23, g_units[3], 6, FALSE);

            SetTextProp(16, g_units[4], 0, "磨砂背景 COMBO 0123456789");
            SetIntProp(16, g_units[4], 2, 20);
            SetIntProp(16, g_units[4], 6, 1);
            SetTextProp(23, g_units[5], 0, "磨砂组合");
            SetBoolProp(23, g_units[5], 32, TRUE);
            SetIntProp(23, g_units[5], 33, 12);
        }
    }
    else if (toggleMode)
    {
        // B07 切换按钮：普通/选中/禁用/自定义选中色/磨砂
        Make(0, host, 40, 40, 560, 430, 101, design);
        Make(22, host, 70, 100, 200, 40, 1401, design);
        Make(22, host, 70, 160, 200, 40, 1402, design);
        Make(22, host, 70, 220, 200, 40, 1403, design);
        Make(22, host, 70, 280, 200, 40, 1404, design);
        Make(16, host, 320, 100, 200, 50, 1405, design);
        Make(22, host, 330, 110, 180, 36, 1406, design);
        if (!design && g_unitCount >= 7)
        {
            SetTextProp(22, g_units[1], 0, "切换按钮（点击）");
            SetTextProp(22, g_units[2], 0, "已选中");
            SetBoolProp(22, g_units[2], 1, TRUE);
            SetIntProp(22, g_units[2], 16, RGB(30, 160, 90));
            SetTextProp(22, g_units[3], 0, "禁用");
            SetBoolProp(22, g_units[3], 6, FALSE);        // 固定属性：启用 = 假
            SetTextProp(22, g_units[4], 0, "自定义选中色");
            SetBoolProp(22, g_units[4], 1, TRUE);
            SetIntProp(22, g_units[4], 9, RGB(255, 255, 255));
            SetIntProp(22, g_units[4], 16, RGB(200, 90, 30));

            SetTextProp(16, g_units[5], 0, "磨砂背景 TOGGLE 0123456789");
            SetIntProp(16, g_units[5], 2, 20);
            SetIntProp(16, g_units[5], 6, 1);
            SetTextProp(22, g_units[6], 0, "磨砂切换");
            SetBoolProp(22, g_units[6], 32, TRUE);
            SetIntProp(22, g_units[6], 33, 12);
        }
    }
    else if (radioMode)
    {
        // B06 单选按钮：两个分组框内各自互斥 + 磨砂
        Make(0, host, 40, 40, 620, 460, 101, design);
        Make(11, host, 60, 85, 260, 150, 1100, design);
        Make(21, host, 75, 120, 220, 28, 1101, design);
        Make(21, host, 75, 160, 220, 28, 1102, design);
        Make(21, host, 75, 200, 220, 28, 1103, design);
        Make(11, host, 60, 250, 260, 120, 1104, design);
        Make(21, host, 75, 285, 220, 28, 1105, design);
        Make(21, host, 75, 325, 220, 28, 1106, design);
        Make(16, host, 350, 100, 220, 60, 1107, design);
        Make(21, host, 360, 115, 200, 30, 1108, design);
        Make(21, host, 350, 200, 220, 28, 1109, design);
        Make(21, host, 350, 240, 220, 28, 1110, design);
        if (!design && g_unitCount >= 12)
        {
            SetTextProp(11, g_units[1], 0, "组1");

            SetTextProp(21, g_units[2], 0, "选项 A");

            SetTextProp(21, g_units[3], 0, "选项 B（默认选中）");
            SetBoolProp(21, g_units[3], 1, TRUE);

            SetTextProp(21, g_units[4], 0, "选项 C");

            SetTextProp(11, g_units[5], 0, "组2");

            SetTextProp(21, g_units[6], 0, "选项 X");

            SetTextProp(21, g_units[7], 0, "选项 Y（默认选中）");
            SetBoolProp(21, g_units[7], 1, TRUE);

            SetTextProp(16, g_units[8], 0, "磨砂背景 RADIO 0123456789");
            SetIntProp(16, g_units[8], 2, 20);
            SetIntProp(16, g_units[8], 6, 1);

            SetTextProp(21, g_units[9], 0, "磨砂单选");
            SetIntProp(21, g_units[9], 4, 16);
            SetBoolProp(21, g_units[9], 32, TRUE);
            SetIntProp(21, g_units[9], 33, 12);

            // 同一路径（都在窗口上、没有分组框）的两个单选按钮：只能选中一个
            SetTextProp(21, g_units[10], 0, "同路径 A");
            SetTextProp(21, g_units[11], 0, "同路径 B（默认选中）");
            SetBoolProp(21, g_units[11], 1, TRUE);
        }
    }
    else if (checkMode)
    {
        // B05 复选框：未选中 / 已选中 / 禁用 / 背景边框 / 磨砂
        Make(0, host, 40, 40, 620, 430, 101, design);
        Make(20, host, 70, 100, 240, 30, 1001, design);
        Make(20, host, 70, 150, 240, 30, 1002, design);
        Make(20, host, 70, 200, 240, 30, 1003, design);
        Make(20, host, 70, 250, 240, 30, 1004, design);
        Make(16, host, 70, 300, 420, 50, 1005, design);
        Make(20, host, 90, 310, 380, 30, 1006, design);
        if (!design && g_unitCount >= 7)
        {
            SetTextProp(20, g_units[1], 0, "未选中（点击我）");
            SetIntProp(20, g_units[1], 3, 15);

            SetTextProp(20, g_units[2], 0, "已选中");
            SetBoolProp(20, g_units[2], 1, TRUE);

            SetTextProp(20, g_units[3], 0, "禁用");
            SetBoolProp(20, g_units[3], 9, FALSE);

            SetTextProp(20, g_units[4], 0, "带背景/边框");
            SetBoolProp(20, g_units[4], 30, FALSE);    // 不透明背景
            SetIntProp(20, g_units[4], 10, RGB(232, 242, 255));
            SetIntProp(20, g_units[4], 11, RGB(120, 170, 230));
            SetIntProp(20, g_units[4], 12, 6);

            SetTextProp(16, g_units[5], 0, "磨砂背景 CHECK 0123456789");
            SetIntProp(16, g_units[5], 2, 24);
            SetIntProp(16, g_units[5], 6, 1);

            SetTextProp(20, g_units[6], 0, "磨砂复选框");
            SetIntProp(20, g_units[6], 3, 16);
            SetBoolProp(20, g_units[6], 31, TRUE);     // 磨砂
            SetIntProp(20, g_units[6], 32, 12);
        }
    }
    else if (frostMode)    {
        // 磨砂：先铺大号文字作为背景，再在文字上叠磨砂组件
        Make(0, host, 40, 40, 700, 480, 101, design);
        Make(16, host, 70, 80, 560, 90, 701, design);
        Make(16, host, 70, 180, 560, 60, 702, design);
        Make(17, host, 110, 95, 300, 90, 703, design);
        Make(9,  host, 440, 90, 170, 120, 704, design);
        Make(11, host, 110, 270, 240, 150, 705, design);
        Make(12, host, 400, 240, 230, 180, 706, design);
        Make(2,  host, 70, 225, 120, 36, 707, design);
        Make(3,  host, 70, 440, 560, 30, 708, design);
        if (!design && g_unitCount >= 9)
        {
            SetTextProp(16, g_units[1], 0, "磨砂 FROST 背景文字 0123456789");
            SetIntProp(16, g_units[1], 2, 34);
            SetIntProp(16, g_units[1], 6, 1);

            SetTextProp(16, g_units[2], 0, "abcdefghijklmnopqrstuvwxyz 第二行背景");
            SetIntProp(16, g_units[2], 2, 26);
            SetIntProp(16, g_units[2], 6, 1);

            SetTextProp(17, g_units[3], 0, "磨砂编辑框");
            SetIntProp(17, g_units[3], 3, 20);
            SetIntProp(17, g_units[3], 14, 10);
            SetIntProp(17, g_units[3], 13, RGB(120, 170, 230));
            SetBoolProp(17, g_units[3], 33, TRUE);     // 磨砂
            SetIntProp(17, g_units[3], 34, 12);        // 模糊半径

            SetIntProp(9, g_units[4], 0, RGB(255, 255, 255));
            SetIntProp(9, g_units[4], 1, RGB(160, 160, 160));
            SetIntProp(9, g_units[4], 2, 12);
            SetBoolProp(9, g_units[4], 12, TRUE);      // 磨砂
            SetIntProp(9, g_units[4], 13, 14);

            SetTextProp(11, g_units[5], 0, "磨砂分组框");
            SetIntProp(11, g_units[5], 3, RGB(255, 255, 255));
            SetBoolProp(11, g_units[5], 21, TRUE);     // 磨砂
            SetIntProp(11, g_units[5], 22, 12);

            SetTextProp(12, g_units[6], 7, "磨砂\n标签页\n第三页");
            SetBoolProp(12, g_units[6], 33, TRUE);     // 磨砂
            SetIntProp(12, g_units[6], 34, 12);

            SetTextProp(2, g_units[7], 0, "磨砂按钮");
            SetBoolProp(2, g_units[7], 16, TRUE);      // 磨砂（按钮的旧开关）
            SetIntProp(2, g_units[7], 30, 10);

            SetTextProp(3, g_units[8], 0, "文件\n编辑\n帮助");
            SetBoolProp(3, g_units[8], 9, TRUE);       // 磨砂（菜单的旧开关）
            SetIntProp(3, g_units[8], 23, 10);
        }
    }
    else if (labelMode)
    {
        // B01 标签：透明 / 背景边框 / 投影 / 外发光 / 对齐
        Make(0, host, 40, 40, 660, 440, 101, design);
        Make(16, host, 70, 100, 420, 34, 301, design);
        Make(16, host, 70, 150, 420, 52, 302, design);
        Make(16, host, 70, 218, 200, 56, 303, design);
        Make(16, host, 290, 218, 200, 56, 304, design);
        Make(16, host, 70, 292, 420, 34, 305, design);
        Make(16, host, 70, 340, 420, 34, 306, design);
        if (!design && g_unitCount >= 7)
        {
            SetTextProp(16, g_units[1], 0, "透明标签：普通文字");
            SetIntProp(16, g_units[1], 2, 16);

            SetTextProp(16, g_units[2], 0, "带背景 / 边框 / 圆角的标签");
            SetIntProp(16, g_units[2], 2, 15);
            SetIntProp(16, g_units[2], 6, 1);
            SetIntProp(16, g_units[2], 8, RGB(232, 242, 255));
            SetIntProp(16, g_units[2], 9, RGB(120, 170, 230));
            SetIntProp(16, g_units[2], 10, 10);
            SetIntProp(16, g_units[2], 11, 10);
            SetBoolProp(16, g_units[2], 14, FALSE);   // 不透明背景
            SetBoolProp(16, g_units[2], 15, FALSE);   // 显示边框

            SetTextProp(16, g_units[3], 0, "投影");
            SetIntProp(16, g_units[3], 6, 1);
            SetIntProp(16, g_units[3], 8, RGB(255, 255, 255));
            SetBoolProp(16, g_units[3], 14, FALSE);
            SetBoolProp(16, g_units[3], 15, FALSE);
            SetIntProp(16, g_units[3], 21, 1);        // 组件效果 = 投影
            SetIntProp(16, g_units[3], 22, RGB(80, 80, 80));
            SetIntProp(16, g_units[3], 23, 12);
            SetIntProp(16, g_units[3], 24, 4);
            SetIntProp(16, g_units[3], 26, 60);

            SetTextProp(16, g_units[4], 0, "外发光");
            SetIntProp(16, g_units[4], 6, 1);
            SetIntProp(16, g_units[4], 8, RGB(255, 250, 236));
            SetBoolProp(16, g_units[4], 14, FALSE);
            SetBoolProp(16, g_units[4], 15, FALSE);
            SetIntProp(16, g_units[4], 21, 2);        // 组件效果 = 外发光
            SetIntProp(16, g_units[4], 22, RGB(255, 170, 40));
            SetIntProp(16, g_units[4], 23, 14);
            SetIntProp(16, g_units[4], 26, 80);

            SetTextProp(16, g_units[5], 0, "右对齐 / 底部");
            SetIntProp(16, g_units[5], 6, 2);
            SetIntProp(16, g_units[5], 7, 2);

            SetTextProp(16, g_units[6], 0, "运行期改文本：OK");
            SetIntProp(16, g_units[6], 6, 1);
            SetIntProp(16, g_units[6], 8, RGB(240, 255, 240));
            SetBoolProp(16, g_units[6], 14, FALSE);
            SetBoolProp(16, g_units[6], 15, FALSE);
        }
    }
    else if (alignMode)
    {
        // 字体 / 文本对齐验证：窗口标题 + 三个按钮（左/中/右 + 上/中/下）
        Make(0, host, 40, 40, 560, 400, 101, design);
        Make(2, host, 80, 100, 360, 56, 401, design);
        Make(2, host, 80, 176, 360, 56, 402, design);
        Make(2, host, 80, 252, 360, 56, 403, design);

        if (!design && g_unitCount >= 4)
        {
            SetTextProp(0, g_units[0], 0, "字体与对齐测试");
            SetIntProp(0, g_units[0], 24, 18);          // 窗口字号
            SetTextProp(0, g_units[0], 25, "Segoe UI"); // 窗口字体
            SetBoolProp(0, g_units[0], 26, TRUE);       // 粗体

            SetTextProp(2, g_units[1], 0, "左对齐 / 顶部");
            SetIntProp(2, g_units[1], 22, 0);           // 文本对齐 = 靠左
            SetIntProp(2, g_units[1], 23, 0);           // 垂直对齐 = 顶部

            SetTextProp(2, g_units[2], 0, "居中 / 居中（微软雅黑斜体）");
            SetTextProp(2, g_units[2], 18, "Microsoft YaHei");
            SetBoolProp(2, g_units[2], 20, TRUE);       // 斜体

            SetTextProp(2, g_units[3], 0, "右对齐 / 底部");
            SetIntProp(2, g_units[3], 22, 2);           // 文本对齐 = 靠右
            SetIntProp(2, g_units[3], 23, 2);           // 垂直对齐 = 底部
        }
    }
    else if (layout2Mode)
    {
        // 嵌套布局：网格单元格里放一个堆叠布局
        Make(0, host, 40, 40, 560, 400, 101, design);
        Make(4, host, 70, 120, 300, 200, 301, design);   // 网格
        Make(2, host, 80, 130, 100, 40, 302, design);    // 网格 (0,0)
        Make(5, host, 230, 130, 120, 80, 303, design);   // 网格 (0,1) 里的堆叠
        Make(2, host, 240, 140, 100, 30, 304, design);   // 堆叠里
        Make(2, host, 240, 180, 100, 30, 305, design);
        Make(2, host, 80, 240, 100, 40, 306, design);    // 网格 (1,0)
        Make(2, host, 230, 240, 100, 40, 307, design);   // 网格 (1,1)

        if (!design && g_unitCount >= 6)
        {
            SetTextProp(2, g_units[2], 0, "单元格");
            SetTextProp(2, g_units[4], 0, "嵌套一");
            SetTextProp(2, g_units[5], 0, "嵌套二");
            SetTextProp(2, g_units[6], 0, "下左");
            SetTextProp(2, g_units[7], 0, "下右");
        }
    }
    else if (layoutMode)
    {
        // 布局组件：窗口 + 网格 / 堆叠 / 停靠 / 换行
        Make(0, host, 40, 40, 620, 460, 101, design);
        Make(4, host, 60, 90, 340, 200, 201, design);    // 网格
        Make(2, host, 80, 110, 120, 44, 202, design);    // 网格内按钮
        Make(2, host, 250, 110, 120, 44, 203, design);
        Make(2, host, 80, 200, 120, 44, 204, design);
        Make(2, host, 250, 200, 120, 44, 205, design);
        Make(5, host, 420, 90, 160, 200, 210, design);   // 堆叠
        Make(2, host, 430, 100, 120, 40, 211, design);
        Make(2, host, 430, 160, 120, 40, 212, design);
        Make(6, host, 60, 310, 340, 140, 220, design);   // 停靠
        Make(2, host, 70, 320, 80, 40, 221, design);     // 停靠=左
        Make(2, host, 160, 320, 100, 30, 222, design);   // 停靠=上
        Make(2, host, 170, 360, 100, 60, 223, design);   // 停靠=填充
        Make(7, host, 420, 310, 220, 140, 230, design);  // 换行
        Make(2, host, 430, 320, 70, 40, 231, design);
        Make(2, host, 510, 320, 70, 40, 232, design);
        Make(2, host, 430, 380, 70, 40, 233, design);

        if (!design && g_unitCount >= 17)
        {
            const char* gridText[4] = { "指定1,1", "右上", "左下", "右下" };
            for (int i = 0; i < 4; i++)
                SetTextProp(2, g_units[2 + i], 0, gridText[i]);
            SetIntProp(2, g_units[2], 24, 1);    // 行 = 1
            SetIntProp(2, g_units[2], 25, 1);    // 列 = 1
            SetTextProp(2, g_units[7], 0, "第一个");
            SetTextProp(2, g_units[8], 0, "第二个");
            SetTextProp(2, g_units[10], 0, "左侧");
            SetTextProp(2, g_units[11], 0, "顶部");
            SetTextProp(2, g_units[12], 0, "填充");
            SetIntProp(2, g_units[10], 28, 1);   // 停靠 = 左
            SetIntProp(2, g_units[11], 28, 2);   // 停靠 = 上
            SetIntProp(2, g_units[12], 28, 0);   // 停靠 = 填充
            SetIntProp(2, g_units[10], 1, RGB(15, 108, 189));
            SetIntProp(2, g_units[11], 1, RGB(46, 139, 87));
            SetIntProp(2, g_units[12], 1, RGB(120, 90, 160));
            for (int i = 14; i <= 16; i++)
                SetTextProp(2, g_units[i], 0, "换行");
        }
    }
    else
    {
        Make(0, host, 40, 40, 560, 400, 101, design);   // 窗口
        if (statusMode)
        {
            Make(42, host, 60, 330, 360, 28, 105, design);  // 状态栏
        }
        else if (notifyMode)
        {
            Make(43, host, 60, 100, 380, 90, 106, design);  // 通知条
        }
        else if (toolbarMode)
        {
            Make(45, host, 60, 100, 420, 54, 107, design);  // 工具栏
        }
        else if (shapeMode)
        {
            Make(46, host, 60, 70, 140, 90, 108, design);   // 矩形
            Make(46, host, 230, 70, 120, 90, 109, design);  // 椭圆
            Make(46, host, 60, 190, 300, 20, 110, design);  // 线
            Make(46, host, 60, 230, 180, 100, 111, design); // 路径
        }
        else if (mediaMode)
        {
            Make(47, host, 60, 70, 420, 280, 112, design);  // 媒体播放器
        }
        else if (webMode)
        {
            Make(48, host, 60, 70, 480, 300, 113, design);  // 网页
        }
        else if (contextMode)
        {
            Make(2, host, 120, 180, 180, 48, 104, design);  // 右键目标按钮
            Make(3, host, 300, 300, 10, 10, 102, design);   // 右键菜单（不显示）
        }
        else
        {
            if (menuOpenMode)
                Make(3, host, 60, 90, 300, 230, 102, design);   // 垂直菜单：展示勾选/禁用/分隔线/图标
            else
                Make(3, host, 60, 90, 360, 36, 102, design);    // 菜单
            Make(1, host, 70, 150, 300, 180, 103, design);  // 容器
            Make(2, host, 100, 200, 140, 44, 104, design);  // 按钮
        }
    }

    char img[MAX_PATH];
    GetModuleFileNameA(NULL, img, MAX_PATH);
    char* s = strrchr(img, '\\');
    if (s) s[1] = 0;
    lstrcatA(img, "..\\demo-bg.png");

    if (imageMode && !design && g_unitCount >= 4)
    {
        SetTextProp(0, g_units[0], 14, img);   // 窗口底图
        SetTextProp(2, g_units[3], 13, img);   // 按钮底图
    }

    if (menuMode && !design && g_unitCount >= 2)
    {
        SetTextProp(3, g_units[1], 0,
                    "文件\n  *新建\n  打开\n  #删除\n  -\n  退出\n"
                    "编辑\n  @native\\res\\icon_menu.bmp|复制\n  粘贴\n帮助\n  关于");
        SetIntProp(3, g_units[1], 1, 26);        // 菜单字号
        SetTextProp(3, g_units[1], 6, img);       // 菜单底图
        SetIntProp(3, g_units[1], 8, 70);         // 背景不透明度
        SetIntProp(3, g_units[1], 9, 1);          // 磨砂
    }

    if (menuOpenMode && !design && g_unitCount >= 2)
    {
        SetTextProp(3, g_units[1], 0,
                    "*新建\n打开\n#删除\n-\n@native\\res\\icon_menu.bmp|帮助");
        SetIntProp(3, g_units[1], 1, 18);        // 字号
        SetIntProp(3, g_units[1], 5, 1);         // 垂直
        SetIntProp(3, g_units[1], 8, 100);       // 背景不透明度
    }

    if (statusMode && !design && g_unitCount >= 2)
    {
        SetTextProp(42, g_units[1], 0, "就绪  |  100%");
        SetTextProp(42, g_units[1], 1, "第 1 行，第 1 列");
        SetIntProp(42, g_units[1], 3, 13);                         // 字号
        SetIntProp(42, g_units[1], 9, (int)RGB(247, 247, 247));    // 背景色
        SetIntProp(42, g_units[1], 8, (int)RGB(64, 64, 64));       // 前景色
        SetIntProp(42, g_units[1], 15, (int)RGB(214, 214, 214));   // 边框色
    }

    if (notifyMode && !design && g_unitCount >= 2)
    {
        SetTextProp(43, g_units[1], 0, "导入完成");
        SetTextProp(43, g_units[1], 1, "共导入 128 条记录，耗时 0.8 秒。");
        SetIntProp(43, g_units[1], 2, 1);                         // 类型=成功
        SetBoolProp(43, g_units[1], 4, TRUE);                     // 可关闭
        SetIntProp(43, g_units[1], 5, 0);                         // 不自动关闭
        SetIntProp(43, g_units[1], 7, 14);                        // 字号
        SetIntProp(43, g_units[1], 12, (int)RGB(31, 31, 31));     // 前景色
        SetIntProp(43, g_units[1], 13, (int)RGB(255, 255, 255));  // 背景色
    }

    if (toolbarMode && !design && g_unitCount >= 2)
    {
        SetTextProp(45, g_units[1], 0,
                    "新建\n*打开\n#删除\n-\n@native\\res\\icon_menu.bmp|设置");
        SetIntProp(45, g_units[1], 1, 20);        // 图标大小
        SetBoolProp(45, g_units[1], 2, TRUE);     // 显示文字
        SetIntProp(45, g_units[1], 3, 0);         // 水平
        SetIntProp(45, g_units[1], 4, 6);         // 间距
        SetIntProp(45, g_units[1], 6, 13);        // 字号
    }

    if (shapeMode && !design && g_unitCount >= 5)
    {
        // 矩形
        SetIntProp(46, g_units[1], 0, 0);
        SetIntProp(46, g_units[1], 1, (int)RGB(58, 110, 165));
        SetIntProp(46, g_units[1], 2, (int)RGB(31, 31, 31));
        SetIntProp(46, g_units[1], 3, 2);
        SetIntProp(46, g_units[1], 4, 10);
        // 椭圆
        SetIntProp(46, g_units[2], 0, 1);
        SetIntProp(46, g_units[2], 1, (int)RGB(230, 150, 30));
        SetIntProp(46, g_units[2], 2, (int)RGB(180, 100, 10));
        SetIntProp(46, g_units[2], 3, 2);
        // 线
        SetIntProp(46, g_units[3], 0, 2);
        SetIntProp(46, g_units[3], 2, (int)RGB(210, 60, 60));
        SetIntProp(46, g_units[3], 3, 3);
        SetIntProp(46, g_units[3], 7, 0);
        // 路径
        SetIntProp(46, g_units[4], 0, 3);
        SetTextProp(46, g_units[4], 5,
                    "M 10,80 L 40,10 L 70,80 L 100,10 L 130,80");
        SetIntProp(46, g_units[4], 2, (int)RGB(46, 139, 87));
        SetIntProp(46, g_units[4], 3, 3);
        SetIntProp(46, g_units[4], 6, 0);
    }

    if (mediaMode && !design && g_unitCount >= 2)
    {
        SetTextProp(47, g_units[1], 0, "build\\tools\\media\\alpha.mov");
        SetBoolProp(47, g_units[1], 1, TRUE);    // 自动播放
        SetBoolProp(47, g_units[1], 5, TRUE);    // 显示控件
        SetBoolProp(47, g_units[1], 12, TRUE);   // 透明背景
        SetIntProp(47, g_units[1], 7, 0);        // 适应
    }

    if (webMode && !design && g_unitCount >= 2)
    {
        const char* url = getenv("ELWP_WEB_URL");
        if (url == NULL || url[0] == 0) url = "https://example.com";
        SetTextProp(48, g_units[1], 0, url);
        SetBoolProp(48, g_units[1], 1, TRUE);   // 开发者工具
        SetBoolProp(48, g_units[1], 3, TRUE);   // 抓包
        SetTextProp(48, g_units[1], 4, "*");    // 过滤
        SetIntProp(48, g_units[1], 8, 18);      // 圆角（WebView2 显示区裁剪）
    }

    if (contextMode && !design && g_unitCount >= 3)
    {
        SetTextProp(3, g_units[2], 0,
                    "刷新\n*复制\n#删除\n-\n@native\\res\\icon_menu.bmp|属性");
        SetIntProp(3, g_units[2], 1, 16);        // 字号
        SetIntProp(3, g_units[2], 24, 1);        // 菜单模式 = 右键菜单
        SetIntProp(3, g_units[2], 25, (int)(INT_PTR)g_units[1]);  // 目标组件句柄

        Pump(600);
        PLIB_DATA_TYPE_INFO mt = &g_lib->m_pDataType[3];
        MDATA_INF cargs[1];
        MDATA_INF cret;
        ZeroMemory(cargs, sizeof(cargs));
        cargs[0].m_unit.m_dwFormID = 1;
        cargs[0].m_unit.m_dwUnitID = 102;
        ZeroMemory(&cret, sizeof(cret));
        g_lib->m_pCmdsFunc[mt->m_pnCmdsIndex[2]](&cret, 1, cargs);   // 弹出右键菜单
        printf("context popup: %d\n", cret.m_bool);
        Pump(800);
    }

    // 默认保留宿主，便于截图；full 模式测试“铺满宿主客户区”。
    if (!design && !nativeOnly && !fullMode && !aeroMode && !aero100Mode && !aeroBorderMode && !aeroSolidMode && g_units[0])
        SetBoolProp(0, g_units[0], 6, FALSE);   // 隐藏宿主窗体 = 假

    if (aeroMode && !design && g_units[0])
    {
        SetIntProp(0, g_units[0], 7, 1);        // 窗口效果 = 投影
        SetIntProp(0, g_units[0], 21, 45);      // 背景不透明度
        SetBoolProp(0, g_units[0], 22, TRUE);   // 磨砂
    }

    if (aero100Mode && !design && g_units[0])
    {
        SetIntProp(0, g_units[0], 7, 1);        // 窗口效果 = 投影
        SetIntProp(0, g_units[0], 21, 100);     // 背景不透明度 = 100
        SetBoolProp(0, g_units[0], 22, TRUE);   // 磨砂
    }

    if (aeroBorderMode && !design && g_units[0])
    {
        SetIntProp(0, g_units[0], 7, 1);        // 窗口效果 = 投影
        SetIntProp(0, g_units[0], 21, 45);
        SetBoolProp(0, g_units[0], 22, TRUE);
        SetBoolProp(0, g_units[0], 29, TRUE);   // 实体区域 = 仅边框磨砂
        SetIntProp(0, g_units[0], 23, 18);      // 磨砂边宽
    }

    if (aeroSolidMode && !design && g_units[0])
    {
        SetIntProp(0, g_units[0], 7, 1);        // 窗口效果 = 投影
        SetIntProp(0, g_units[0], 21, 45);
        SetBoolProp(0, g_units[0], 22, TRUE);
        SetBoolProp(0, g_units[0], 29, TRUE);   // 实体区域：内容区不磨砂，只磨边框
        SetIntProp(0, g_units[0], 23, 18);      // 磨砂边宽 = 实体区域到窗口边的距离
        SetIntProp(0, g_units[0], 30, 24);      // 实体区域圆角
    }

    if (menuTitleMode && !design && g_unitCount >= 2)
    {
        SetBoolProp(3, g_units[1], 10, TRUE);   // 置入标题栏
    }

    if (!design && !nativeOnly && g_units[0])
    {
        const char* fx = getenv("ELWP_DEMO_EFFECT");
        if (fx && *fx)
            SetIntProp(0, g_units[0], 7, atoi(fx));   // 0 无 / 1 投影 / 2 外发光 / 3 模糊
        const char* hh = getenv("ELWP_DEMO_HIDEHOST");
        if (hh && *hh == '1')
            SetBoolProp(0, g_units[0], 6, TRUE);      // 隐藏宿主窗体（易语言默认）
        const char* d0 = getenv("ELWP_DEMO_DPI0");
        if (d0 && *d0 == '1')
            SetBoolProp(0, g_units[0], 20, FALSE);    // 跟随DPI = 假（按原生像素）
        const char* sm = getenv("ELWP_DEMO_SMALL");
        if (sm && *sm == '1')
            SetWindowPos((HWND)g_units[0], NULL, 0, 0, 220, 160,
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        const char* ic = getenv("ELWP_DEMO_ICON");
        if (ic && *ic == '1')
            SetTextProp(0, g_units[0], 31, "..\\..\\native\\res\\icon_window.bmp");
    }

    Pump(800);
    // 磨砂有 2 秒淡入保护，截图前多等一会，确保快照已经贴上。
    if (aeroSolidMode || aeroBorderMode)
        Pump(2400);

    if (editMode && !design && g_unitCount >= 3)
    {
        // 点中「提示文字」编辑框并输入英文，验证 WPF TextBox 输入与「文本被改变」事件。
        RECT er;
        GetWindowRect((HWND)g_units[2], &er);
        SetCursorPos((er.left + er.right) / 2, (er.top + er.bottom) / 2);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        // 第一次点击可能只用于激活窗口，再点一次确保 TextBox 获得焦点。
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(250);
        const char* keys = "Hello";
        for (const char* k = keys; *k; k++)
        {
            INPUT in;
            ZeroMemory(&in, sizeof(in));
            in.type = INPUT_KEYBOARD;
            in.ki.wVk = 0;
            in.ki.wScan = (WORD)(unsigned char)*k;
            in.ki.dwFlags = KEYEVENTF_UNICODE;
            SendInput(1, &in, sizeof(in));
            in.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
            SendInput(1, &in, sizeof(in));
            Pump(40);
        }
        Pump(300);
    }

    if (pwdMode && !design && g_unitCount >= 3)
    {
        RECT er;
        GetWindowRect((HWND)g_units[2], &er);
        SetCursorPos((er.left + er.right) / 2, (er.top + er.bottom) / 2);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(250);
        const char* keys = "123456";
        for (const char* k = keys; *k; k++)
        {
            INPUT in;
            ZeroMemory(&in, sizeof(in));
            in.type = INPUT_KEYBOARD;
            in.ki.wVk = 0;
            in.ki.wScan = (WORD)(unsigned char)*k;
            in.ki.dwFlags = KEYEVENTF_UNICODE;
            SendInput(1, &in, sizeof(in));
            in.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
            SendInput(1, &in, sizeof(in));
            Pump(40);
        }
        Pump(300);
    }

    if (richMode && !design && g_unitCount >= 3)
    {
        RECT er;
        GetWindowRect((HWND)g_units[2], &er);
        SetCursorPos((er.left + er.right) / 2, (er.top + er.bottom) / 2);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(250);
        const char* keys = "HelloRich";
        for (const char* k = keys; *k; k++)
        {
            INPUT in;
            ZeroMemory(&in, sizeof(in));
            in.type = INPUT_KEYBOARD;
            in.ki.wVk = 0;
            in.ki.wScan = (WORD)(unsigned char)*k;
            in.ki.dwFlags = KEYEVENTF_UNICODE;
            SendInput(1, &in, sizeof(in));
            in.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
            SendInput(1, &in, sizeof(in));
            Pump(35);
        }
        Pump(300);
    }

    if (checkMode && !design && g_unitCount >= 2)
    {
        RECT cr;
        GetWindowRect((HWND)g_units[1], &cr);
        SetCursorPos((cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(400);
    }

    if (toggleMode && !design && g_unitCount >= 2)
    {
        RECT cr;
        GetWindowRect((HWND)g_units[1], &cr);
        SetCursorPos((cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(400);
    }

    if (radioMode && !design && g_unitCount >= 3)
    {
        RECT cr;
        GetWindowRect((HWND)g_units[2], &cr);
        SetCursorPos(cr.left + 14, (cr.top + cr.bottom) / 2);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(400);

        // 再点同路径的两个按钮，验证窗口级互斥
        GetWindowRect((HWND)g_units[10], &cr);
        SetCursorPos(cr.left + 14, (cr.top + cr.bottom) / 2);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(400);
    }

    if ((richPasteMode || richRtfMode) && !design && g_unitCount >= 2)
    {
        RECT cr;
        GetWindowRect((HWND)g_units[1], &cr);
        POINT pt = { (cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2 };
        HWND hit = WindowFromPoint(pt);
        HWND root = hit ? GetAncestor(hit, GA_ROOT) : NULL;
        if (root)
            SetForegroundWindow(root);
        SetCursorPos(pt.x, pt.y);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(300);
        printf("waiting for Ctrl+V paste\n");
        keybd_event(VK_CONTROL, 0, 0, 0);
        keybd_event('V', 0, 0, 0);
        keybd_event('V', 0, KEYEVENTF_KEYUP, 0);
        keybd_event(VK_CONTROL, 0, KEYEVENTF_KEYUP, 0);
        Pump(2000);
        // 改提示文字会重建富文本框，用来验证 RTF/图片在重建后仍保留
        SetTextProp(19, g_units[1], 1, richRtfMode ? "RTF 重建" : "重建后图片应保留");
        Pump(1500);
        printf("paste pump done\n");
    }

    if (!design && !nativeOnly && !layoutMode && !layout2Mode && !alignMode && !borderMode && !scrollMode && !extraMode && !labelMode && !editMode && !frostMode && !pwdMode && !richMode && !checkMode && !radioMode && !richPasteMode && !richRtfMode && !richCmdMode && !toggleMode && !comboMode && !numberMode && !sliderMode && !progressMode && !imageBoxMode && !linkMode && !tipMode && !sepMode && !dateMode && !calendarMode && !colorPickMode && !utf8Mode && !loadingMode && !listMode && !viewMode && !tableMode && !treeMode && !dataMode && !bindMode && !dialogMode && !menuOpenMode && !contextMode && !statusMode && !notifyMode && !toolbarMode && !shapeMode && !mediaMode && !webMode)
    {
        // 自动点按钮与菜单，验证事件链
        SetCursorPos(263, 360);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(250);

        SetCursorPos(173, 246);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(250);
    }

    for (HWND c = GetWindow(host, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT))
    {
        RECT r;
        GetWindowRect(c, &r);
        char cls[64] = { 0 };
        GetClassNameA(c, cls, sizeof(cls));
        printf("child %p class=%s rect=%d,%d,%d,%d visible=%d\n",
               (void*)c, cls, (int)r.left, (int)r.top,
               (int)(r.right - r.left), (int)(r.bottom - r.top),
               IsWindowVisible(c) ? 1 : 0);
    }

    if (scrollMode && !design && !nativeOnly && g_unitCount >= 3)
    {
        RECT br;
        GetWindowRect((HWND)g_units[2], &br);
        SetCursorPos((br.left + br.right) / 2, (br.top + br.bottom) / 2);
        mouse_event(0x0002, 0, 0, 0, 0);
        mouse_event(0x0004, 0, 0, 0, 0);
        Pump(200);
        mouse_event(0x0800, 0, 0, -120 * 2, 0);   // 滚轮向下 2 格
        Pump(400);
    }

    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    s = strrchr(path, '\\');
    if (s) s[1] = 0;
    const char* file = nestTabsMode ? "demo-nesttabs.bmp" :
                       tabStyleMode ? "demo-tabstyle.bmp" :
                       nestedMode ? "demo-nested.bmp" :
                       extraDesignMode ? "demo-extradesign.bmp" :
                       extraMode ? "demo-extra.bmp" :
                       labelMode ? "demo-label.bmp" :
                       editMode && design ? "demo-edit-design.bmp" :
                       editMode && nativeOnly ? "demo-edit-native.bmp" :
                       editMode ? "demo-edit.bmp" :
                       frostMode ? "demo-frost.bmp" :
                       radioMode && design ? "demo-radio-design.bmp" :
                       radioMode && nativeOnly ? "demo-radio-native.bmp" :
                       radioMode ? "demo-radio.bmp" :
                       toggleMode && design ? "demo-toggle-design.bmp" :
                       toggleMode && nativeOnly ? "demo-toggle-native.bmp" :
                       comboMode && design ? "demo-combo-design.bmp" :
                       comboMode && nativeOnly ? "demo-combo-native.bmp" :
                       comboMode ? "demo-combo.bmp" :
                       numberMode && design ? "demo-number-design.bmp" :
                       numberMode && nativeOnly ? "demo-number-native.bmp" :
                       numberMode ? "demo-number.bmp" :
                       sliderMode && design ? "demo-slider-design.bmp" :
                       sliderMode && nativeOnly ? "demo-slider-native.bmp" :
                       sliderMode ? "demo-slider.bmp" :
                       progressMode && design ? "demo-progress-design.bmp" :
                       progressMode && nativeOnly ? "demo-progress-native.bmp" :
                       progressMode ? "demo-progress.bmp" :
                       imageBoxMode && design ? "demo-image-design.bmp" :
                       imageBoxMode && nativeOnly ? "demo-image-native.bmp" :
                       imageBoxMode ? "demo-image.bmp" :
                       linkMode && design ? "demo-link-design.bmp" :
                       linkMode && nativeOnly ? "demo-link-native.bmp" :
                       linkMode ? "demo-link.bmp" :
                       tipMode && design ? "demo-tip-design.bmp" :
                       tipMode && nativeOnly ? "demo-tip-native.bmp" :
                       tipMode ? "demo-tip.bmp" :
                       sepMode && design ? "demo-separator-design.bmp" :
                       sepMode && nativeOnly ? "demo-separator-native.bmp" :
                       sepMode ? "demo-separator.bmp" :
                       dateMode && design ? "demo-date-design.bmp" :
                       dateMode && nativeOnly ? "demo-date-native.bmp" :
                       dateMode ? "demo-date.bmp" :
                       calendarMode && design ? "demo-calendar-design.bmp" :
                       calendarMode && nativeOnly ? "demo-calendar-native.bmp" :
                       calendarMode ? "demo-calendar.bmp" :
                       colorPickMode && design ? "demo-color-design.bmp" :
                       colorPickMode && nativeOnly ? "demo-color-native.bmp" :
                       colorPickMode ? "demo-color.bmp" :
                       bindMode && nativeOnly ? "demo-bind-native.bmp" :
                       bindMode ? "demo-bind.bmp" :
                       toggleMode ? "demo-toggle.bmp" :
                       utf8Mode ? "demo-utf8.bmp" :
                       checkMode && design ? "demo-check-design.bmp" :
                       checkMode && nativeOnly ? "demo-check-native.bmp" :
                       checkMode ? "demo-check.bmp" :
                       richMode && design ? "demo-rich-design.bmp" :
                       richMode && nativeOnly ? "demo-rich-native.bmp" :
                       richMode ? "demo-rich.bmp" :
                       richPasteMode ? "demo-richpaste.bmp" :
                       richRtfMode ? "demo-richrtf.bmp" :
                       richCmdMode ? "demo-richcmd.bmp" :
                       pwdMode && design ? "demo-pwd-design.bmp" :
                       pwdMode && nativeOnly ? "demo-pwd-native.bmp" :
                       pwdMode ? "demo-pwd.bmp" :
                       scrollMode ? "demo-scroll.bmp" :
                       borderMode ? "demo-border.bmp" :
                       alignMode ? "demo-align.bmp" :
                       layoutDesignMode ? "demo-layoutdesign.bmp" :
                       design ? "demo-design.bmp" :
                       nativeOnly ? "demo-native.bmp" :
                       imageMode ? "demo-image.bmp" :
                       layoutMode ? "demo-layout.bmp" :
                       layout2Mode ? "demo-layout2.bmp" :
                       fullMode ? "demo-full.bmp" :
                       aeroMode ? "demo-aero.bmp" :
                       aero100Mode ? "demo-aero100.bmp" :
                       aeroBorderMode ? "demo-aeroborder.bmp" :
                       aeroSolidMode ? "demo-aerosolid.bmp" :
                       menuTitleMode ? "demo-menutitle.bmp" :
                       statusMode ? "demo-status.bmp" :
                       notifyMode ? "demo-notify.bmp" :
                       toolbarMode ? "demo-toolbar.bmp" :
                       shapeMode ? "demo-shape.bmp" :
                       mediaMode ? "demo-media.bmp" :
                       webMode ? "demo-web.bmp" :
                       contextMode ? "demo-context.bmp" :
                       menuOpenMode ? "demo-menuopen.bmp" :
                       menuMode ? "demo-menu.bmp" : "demo-wpf.bmp";
    lstrcatA(path, file);
    if (mediaMode) Pump(1800);   // 等 WPF 窗口/首帧就绪
    if (webMode) Pump(12000);     // 等 WebView2 初始化/导航
    if (SaveWindowBmp(host, path))
        printf("screenshot: %s\n", path);
    else
        printf("screenshot failed\n");

    if (mediaMode && !design && g_unitCount >= 2)
    {
        MDATA_INF ea[2];
        MDATA_INF eret;
        ZeroMemory(ea, sizeof(ea));
        ea[0].m_unit.m_dwFormID = 1;
        ea[0].m_unit.m_dwUnitID = 112;
        ea[1].m_pText = (LPTSTR)"build\\tools\\media\\export-current.png";
        ZeroMemory(&eret, sizeof(eret));
        g_lib->m_pCmdsFunc[215](&eret, 2, ea);   // 导出当前帧
        Pump(1200);
        printf("media export png: %s\n",
               GetFileAttributesA("build\\tools\\media\\export-current.png") != INVALID_FILE_ATTRIBUTES
               ? "ok" : "missing");

        MDATA_INF fa[3];
        ZeroMemory(fa, sizeof(fa));
        fa[0].m_unit.m_dwFormID = 1;
        fa[0].m_unit.m_dwUnitID = 112;
        fa[1].m_pText = (LPTSTR)"build\\tools\\media\\export-frame45.png";
        fa[2].m_int = 45;
        ZeroMemory(&eret, sizeof(eret));
        g_lib->m_pCmdsFunc[216](&eret, 3, fa);   // 精确导出第 45 帧
        Pump(1500);
        printf("media export frame45: %s\n",
               GetFileAttributesA("build\\tools\\media\\export-frame45.png") != INVALID_FILE_ATTRIBUTES
               ? "ok" : "missing");
    }

    if (webMode && !design && g_unitCount >= 2)
    {
        MDATA_INF wa[2];
        MDATA_INF wr;
        ZeroMemory(wa, sizeof(wa));
        wa[0].m_unit.m_dwFormID = 1;
        wa[0].m_unit.m_dwUnitID = 113;
        wa[1].m_pText = (LPTSTR)"build\\tools\\web-capture.jsonl";
        ZeroMemory(&wr, sizeof(wr));
        g_lib->m_pCmdsFunc[229](&wr, 2, wa);   // 导出抓包
        printf("web capture exported\n");
    }

    if (bindMode && !design && g_unitCount >= 5)
    {
        // 原生置当前页 = 1，验证 分页条 -> 数据表格 的联动（第 2 页 5 行）
        PLIB_DATA_TYPE_INFO pt = &g_lib->m_pDataType[40];
        MDATA_INF pargs[2];
        MDATA_INF pret;
        ZeroMemory(pargs, sizeof(pargs));
        pargs[0].m_unit.m_dwFormID = 1;
        pargs[0].m_unit.m_dwUnitID = 4103;
        pargs[1].m_int = 1;
        ZeroMemory(&pret, sizeof(pret));
        g_lib->m_pCmdsFunc[pt->m_pnCmdsIndex[2]](&pret, 2, pargs);   // 置当前页
        Pump(700);

        PLIB_DATA_TYPE_INFO tt = &g_lib->m_pDataType[37];
        ZeroMemory(pargs, sizeof(pargs));
        pargs[0].m_unit.m_dwFormID = 1;
        pargs[0].m_unit.m_dwUnitID = 4102;
        ZeroMemory(&pret, sizeof(pret));
        g_lib->m_pCmdsFunc[tt->m_pnCmdsIndex[1]](&pret, 1, pargs);   // 取项目数
        printf("bind page2 rows: %d\n", pret.m_int);

        char path2[MAX_PATH];
        GetModuleFileNameA(NULL, path2, MAX_PATH);
        char* s2 = strrchr(path2, '\\');
        if (s2) s2[1] = 0;
        lstrcatA(path2, nativeOnly ? "demo-bind-native-page2.bmp" : "demo-bind-page2.bmp");
        if (SaveWindowBmp(host, path2))
            printf("screenshot: %s\n", path2);

        if (!nativeOnly)
        {
            // 点 WPF「下一页」：验证 WPF 点击 -> 原生页码 -> 表格刷新 的完整链路。
            RECT pr;
            GetWindowRect((HWND)g_units[3], &pr);
            printf("pager rect=%d,%d,%d,%d\n", (int)pr.left, (int)pr.top,
                   (int)(pr.right - pr.left), (int)(pr.bottom - pr.top));

            int pageBefore = -1;
            ZeroMemory(pargs, sizeof(pargs));
            pargs[0].m_unit.m_dwFormID = 1;
            pargs[0].m_unit.m_dwUnitID = 4103;
            ZeroMemory(&pret, sizeof(pret));
            g_lib->m_pCmdsFunc[pt->m_pnCmdsIndex[1]](&pret, 1, pargs);
            pageBefore = pret.m_int;

            // 按钮在 pager 左侧内容区，按横向扫描点击，避免依赖 DPI 换算。
            for (int x = (int)pr.left + 120;
                 x < pr.left + (pr.right - pr.left) * 3 / 4; x += 16)
            {
                SetCursorPos(x, pr.bottom - 8);
                mouse_event(0x0002, 0, 0, 0, 0);
                mouse_event(0x0004, 0, 0, 0, 0);
                Pump(250);

                ZeroMemory(pargs, sizeof(pargs));
                pargs[0].m_unit.m_dwFormID = 1;
                pargs[0].m_unit.m_dwUnitID = 4103;
                ZeroMemory(&pret, sizeof(pret));
                g_lib->m_pCmdsFunc[pt->m_pnCmdsIndex[1]](&pret, 1, pargs);   // 取当前页
                if (pret.m_int != pageBefore)
                {
                    printf("bind clicked x=%d page: %d\n", x, pret.m_int);
                    break;
                }
            }
            Pump(500);
            ZeroMemory(pargs, sizeof(pargs));
            pargs[0].m_unit.m_dwFormID = 1;
            pargs[0].m_unit.m_dwUnitID = 4103;
            ZeroMemory(&pret, sizeof(pret));
            g_lib->m_pCmdsFunc[pt->m_pnCmdsIndex[1]](&pret, 1, pargs);   // 取当前页
            printf("bind clicked page: %d\n", pret.m_int);

            ZeroMemory(pargs, sizeof(pargs));
            pargs[0].m_unit.m_dwFormID = 1;
            pargs[0].m_unit.m_dwUnitID = 4102;
            pargs[1].m_int = 0;
            ZeroMemory(&pret, sizeof(pret));
            g_lib->m_pCmdsFunc[tt->m_pnCmdsIndex[8]](&pret, 2, pargs);   // 取项目文本
            printf("bind clicked first row: %s\n", pret.m_pText ? pret.m_pText : "(null)");
            if (pret.m_pText) free(pret.m_pText);

            char path3[MAX_PATH];
            GetModuleFileNameA(NULL, path3, MAX_PATH);
            char* s3 = strrchr(path3, '\\');
            if (s3) s3[1] = 0;
            lstrcatA(path3, "demo-bind-click.bmp");
            if (SaveWindowBmp(host, path3))
                printf("screenshot: %s\n", path3);
        }
    }

    if (extraMode && !design && g_unitCount >= 5)
    {
        SetBoolProp(13, g_units[6], 9, FALSE);   // 展开 = 假
        Pump(300);
        char path2[MAX_PATH];
        GetModuleFileNameA(NULL, path2, MAX_PATH);
        char* s2 = strrchr(path2, '\\');
        if (s2) s2[1] = 0;
        lstrcatA(path2, "demo-extra-collapsed.bmp");
        if (SaveWindowBmp(host, path2))
            printf("screenshot: %s\n", path2);
        SetBoolProp(13, g_units[6], 9, TRUE);

        // 切到第 2 页：第 1 页按钮隐藏、第 2 页按钮显示
        SetIntProp(12, g_units[3], 6, 1);
        Pump(300);
        char path3[MAX_PATH];
        GetModuleFileNameA(NULL, path3, MAX_PATH);
        char* s3 = strrchr(path3, '\\');
        if (s3) s3[1] = 0;
        lstrcatA(path3, "demo-extra-tab2.bmp");
        if (SaveWindowBmp(host, path3))
            printf("screenshot: %s\n", path3);

    }

    printf("components: %d\n", g_unitCount);
    Pump(2500);

    for (int i = 0; i < g_unitCount; i++)
        if (IsWindow((HWND)g_units[i]))
            DestroyWindow((HWND)g_units[i]);
    Pump(100);
    DestroyWindow(host);
    FreeLibrary(mod);
    return 0;
}
