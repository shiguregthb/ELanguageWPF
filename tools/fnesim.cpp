// fnesim - 不依赖易语言 IDE 的完整组件协议模拟
//
// 覆盖：GetNewInf -> 通知函数 -> 设计期创建 -> 属性往返 -> 属性块保存/重建
//       -> 旧属性块兼容 -> 成员命令 -> 运行期创建 -> 事件 -> 销毁
#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "ws2_32.lib")
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lib2.h"

#define MAX_UNITS 32

struct MapEntry
{
    DWORD formId;
    DWORD unitId;
    HUNIT hUnit;
};

static PLIB_INFO g_lib = NULL;
static MapEntry g_map[MAX_UNITS];
static int      g_mapCount = 0;
static BOOL     g_packetRewriteOnce = FALSE;
static DWORD    g_packetFormId = 1;
static DWORD    g_packetUnitId = 961;
static int      g_events = 0;
static int      g_fail = 0;
static DWORD    g_lastForm = 0, g_lastUnit = 0;
static int      g_lastIndex = -1;
static int      g_lastArgs = 0;
static int      g_lastArg0 = -1;
static char     g_lastText[256];

static void Fail(const char* what)
{
    printf("  [FAIL] %s\n", what);
    g_fail++;
}

static INT WINAPI StubNotify(INT nMsg, DWORD p1, DWORD p2)
{
    (void)p2;
    switch (nMsg)
    {
    case NRS_MALLOC:
        return (INT)(INT_PTR)malloc((size_t)p1);
    case NRS_MFREE:
        free((void*)(INT_PTR)p1);
        return 1;
    case NRS_GET_AND_CHECK_UNIT_PTR:
        for (int i = 0; i < g_mapCount; i++)
            if (g_map[i].formId == p1 && g_map[i].unitId == p2)
                return (INT)(INT_PTR)g_map[i].hUnit;
        return 0;
    case NRS_EVENT_NOTIFY2:
    {
        PEVENT_NOTIFY2 ev = (PEVENT_NOTIFY2)(INT_PTR)p1;
        g_events++;
        g_lastForm = ev->m_dwFormID;
        g_lastUnit = ev->m_dwUnitID;
        g_lastIndex = ev->m_nEventIndex;
        g_lastArgs = ev->m_nArgCount;
        g_lastArg0 = ev->m_nArgCount > 0 ? ev->m_arg[0].m_inf.m_int : -1;
        g_lastText[0] = 0;
        BOOL packetAbc = FALSE;
        for (int i = 0; i < ev->m_nArgCount && i < MAX_EVENT2_ARG_COUNT; i++)
        {
            if (ev->m_arg[i].m_inf.m_dtDataType == SDT_TEXT && ev->m_arg[i].m_inf.m_pText)
                lstrcpynA(g_lastText, ev->m_arg[i].m_inf.m_pText, sizeof(g_lastText));
            if (ev->m_arg[i].m_inf.m_dtDataType == SDT_BIN && ev->m_arg[i].m_inf.m_pBin)
            {
                const BYTE* b = ev->m_arg[i].m_inf.m_pBin;
                int len = *(const int*)(b + 4);
                const BYTE* d = b + 8;
                if (len == 3 && memcmp(d, "ABC", 3) == 0)
                    packetAbc = TRUE;
            }
        }
        if (g_packetRewriteOnce && ev->m_dwUnitID == g_packetUnitId &&
            packetAbc && g_lib != NULL)
        {
            MDATA_INF args[2];
            MDATA_INF ret;
            ZeroMemory(args, sizeof(args));
            ZeroMemory(&ret, sizeof(ret));
            args[0].m_unit.m_dwFormID = g_packetFormId;
            args[0].m_unit.m_dwUnitID = g_packetUnitId;
            args[1].m_pText = (LPTSTR)"515151";
            g_lib->m_pCmdsFunc[295](&ret, 2, args);   // PacketRewrite
            g_packetRewriteOnce = FALSE;
        }
        return 1;
    }
    case NAS_CREATE_CWND_OBJECT_FROM_HWND:
        return (INT)p1;
    case NAS_DELETE_CWND_OBJECT:
        return 1;
    }
    return 0;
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

static int CountChildren(HWND parent)
{
    int n = 0;
    EnumChildWindows(parent, [](HWND, LPARAM p) -> BOOL
    {
        (*(int*)p)++;
        return TRUE;
    }, (LPARAM)&n);
    return n;
}

static void DestroyChildren(HWND parent)
{
    for (;;)
    {
        HWND child = GetWindow(parent, GW_CHILD);
        if (!child)
            break;
        DestroyWindow(child);
    }
    g_mapCount = 0;
}

// v5 属性块（build 102 保存的工程）：用于确认升级到 build 103 后
// 菜单内容 / 窗口特效 / 磨砂 / 字体等旧设置不会丢失。
#pragma pack(push, 1)
struct V5Blob
{
    DWORD magic; INT version; INT kind;
    COLORREF bg, fg, border;
    INT radius, enabled, borderless, padding, fontSize;
    char tag[64];
    char title[128];
    char text[256];
    char menuItems[512];
    INT effect; COLORREF effectColor; INT effectAlpha;
    INT effectBlur, effectDepth, effectDir, effectOpacity, animate, hideHost;
    INT menuFontSize; COLORREF menuBg, menuFg; INT menuRadius;
    char imageFile[260];
    INT imageMode, movable, btnMin, btnMax, btnClose, dpiScale;
    INT menuOrient; char menuImage[260];
    INT menuImageMode, menuOpacity, menuBlur;
    char fontName[64];
    INT fontBold, fontItalic, fontUnderline, textAlign, textValign;
};
#pragma pack(pop)

static void TestV5Blob(PLIB_INFO li, HWND parent)
{
    printf("== v5 property blob compatibility ==\n");

    // 窗口：标题 + 外发光 + 磨砂 + 背景不透明度 + 字体
    V5Blob w;
    ZeroMemory(&w, sizeof(w));
    w.magic = 0x50574C45;
    w.version = 5;
    w.kind = 0;
    w.bg = RGB(240, 248, 255);
    w.radius = 18;
    lstrcpynA(w.title, "旧工程窗口", sizeof(w.title));
    w.effect = 2;                 // 外发光
    w.effectBlur = 30;
    w.effectOpacity = 80;
    w.menuOrient = 8;             // 旧「磨砂范围=仅边框」→ 应迁移为实体区域
    w.menuOpacity = 45;           // 窗口的背景不透明度
    w.menuBlur = 1;               // 磨砂
    w.fontSize = 18;
    lstrcpynA(w.fontName, "Segoe UI", sizeof(w.fontName));
    w.fontBold = 1;

    PLIB_DATA_TYPE_INFO tw = &li->m_pDataType[0];
    PFN_CREATE_UNIT cw = (PFN_CREATE_UNIT)tw->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_GET_PROPERTY_DATA gw = (PFN_GET_PROPERTY_DATA)tw->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    HUNIT hw = cw((LPBYTE)&w, (INT)sizeof(w), 0, parent, 501, NULL, 10, 10, 300, 200,
                  1, 501, NULL, TRUE);
    if (!hw)
    {
        Fail("v5 window create");
    }
    else
    {
        UNIT_PROPERTY_VALUE r;
        ZeroMemory(&r, sizeof(r));
        if (!gw(hw, 0, &r) || !r.m_szText || strcmp(r.m_szText, "旧工程窗口") != 0)
            Fail("v5 window title kept");
        ZeroMemory(&r, sizeof(r));
        if (!gw(hw, 7, &r) || r.m_int != 2) Fail("v5 window effect kept");
        ZeroMemory(&r, sizeof(r));
        if (!gw(hw, 22, &r) || r.m_bool != TRUE) Fail("v5 window frosted kept");
        ZeroMemory(&r, sizeof(r));
        if (!gw(hw, 21, &r) || r.m_int != 45) Fail("v5 window bg opacity kept");
        ZeroMemory(&r, sizeof(r));
        if (!gw(hw, 29, &r) || r.m_bool != TRUE) Fail("v5 frost scope migrated to solid region");
        ZeroMemory(&r, sizeof(r));
        if (!gw(hw, 24, &r) || r.m_int != 18) Fail("v5 window font size kept");
        ZeroMemory(&r, sizeof(r));
        if (!gw(hw, 25, &r) || !r.m_szText || strcmp(r.m_szText, "Segoe UI") != 0)
            Fail("v5 window font name kept");
    }

    // 菜单：菜单项 + 背景不透明度 + 磨砂 + 对齐 + 字体
    V5Blob m;
    ZeroMemory(&m, sizeof(m));
    m.magic = 0x50574C45;
    m.version = 5;
    m.kind = 3;
    lstrcpynA(m.menuItems, "文件\n  新建\n  打开\n视图", sizeof(m.menuItems));
    m.menuFontSize = 20;
    m.menuBg = RGB(250, 250, 252);
    m.menuFg = RGB(32, 32, 32);
    m.menuOrient = 1 | 0x20;      // 垂直 + 靠右对齐
    m.menuOpacity = 70;
    m.menuBlur = 1;
    lstrcpynA(m.fontName, "Microsoft YaHei", sizeof(m.fontName));
    m.fontBold = 1;
    m.fontItalic = 1;

    PLIB_DATA_TYPE_INFO tm = &li->m_pDataType[3];
    PFN_CREATE_UNIT cm = (PFN_CREATE_UNIT)tm->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_GET_PROPERTY_DATA gm = (PFN_GET_PROPERTY_DATA)tm->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    HUNIT hm = cm((LPBYTE)&m, (INT)sizeof(m), 0, parent, 502, NULL, 10, 60, 300, 40,
                  1, 502, NULL, TRUE);
    if (!hm)
    {
        Fail("v5 menu create");
    }
    else
    {
        UNIT_PROPERTY_VALUE r;
        ZeroMemory(&r, sizeof(r));
        if (!gm(hm, 0, &r) || !r.m_szText || strstr(r.m_szText, "新建") == NULL)
            Fail("v5 menu items kept");
        ZeroMemory(&r, sizeof(r));
        if (!gm(hm, 8, &r) || r.m_int != 70) Fail("v5 menu bg opacity kept");
        ZeroMemory(&r, sizeof(r));
        if (!gm(hm, 9, &r) || r.m_bool != TRUE) Fail("v5 menu frosted kept");
        ZeroMemory(&r, sizeof(r));
        if (!gm(hm, 12, &r) || r.m_int != 2) Fail("v5 menu align kept");
        ZeroMemory(&r, sizeof(r));
        if (!gm(hm, 13, &r) || !r.m_szText || strcmp(r.m_szText, "Microsoft YaHei") != 0)
            Fail("v5 menu font name kept");
        ZeroMemory(&r, sizeof(r));
        if (!gm(hm, 14, &r) || r.m_bool != TRUE) Fail("v5 menu bold kept");

        // 旧工程里也可能存 v4 块（build 100/101 保存）：v4 = v5 去掉字体字段（1700-84=1616）
        V5Blob m4 = m;
        m4.version = 4;
        HUNIT hm4 = cm((LPBYTE)&m4, 1616, 0, parent, 503, NULL, 10, 110, 300, 40,
                       1, 503, NULL, TRUE);
        if (!hm4)
        {
            Fail("v4 menu create");
        }
        else
        {
            UNIT_PROPERTY_VALUE r4;
            ZeroMemory(&r4, sizeof(r4));
            if (!gm(hm4, 0, &r4) || !r4.m_szText || strstr(r4.m_szText, "新建") == NULL)
                Fail("v4 menu items kept");
            ZeroMemory(&r4, sizeof(r4));
            if (!gm(hm4, 9, &r4) || r4.m_bool != TRUE) Fail("v4 menu frosted kept");
        }
    }

    DestroyChildren(parent);
    Pump(30);
    printf("  v5 blob roundtrip done\n");
}

static void TestTabPages(PLIB_INFO li, HWND parent)
{
    printf("== tab page filtering ==\n");
    PLIB_DATA_TYPE_INFO tt = &li->m_pDataType[12];
    PLIB_DATA_TYPE_INFO tb = &li->m_pDataType[2];
    PFN_CREATE_UNIT ct = (PFN_CREATE_UNIT)tt->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_CREATE_UNIT cb = (PFN_CREATE_UNIT)tb->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED nt = (PFN_NOTIFY_PROPERTY_CHANGED)tt->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_NOTIFY_PROPERTY_CHANGED nb = (PFN_NOTIFY_PROPERTY_CHANGED)tb->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA gb = (PFN_GET_PROPERTY_DATA)tb->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);

    HUNIT ht = ct(NULL, 0, 0, parent, 601, NULL, 20, 20, 300, 200, 1, 601, NULL, TRUE);
    HUNIT b0 = cb(NULL, 0, 0, parent, 602, NULL, 40, 70, 120, 36, 1, 602, NULL, TRUE);
    HUNIT b1 = cb(NULL, 0, 0, parent, 603, NULL, 180, 70, 120, 36, 1, 603, NULL, TRUE);
    if (!ht || !b0 || !b1) { Fail("tab page create"); return; }

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_int = 2;
    nb(b1, 29, &v, NULL);              // 按钮「页」= 2（1 基）
    UNIT_PROPERTY_VALUE r;
    ZeroMemory(&r, sizeof(r));
    if (!gb(b1, 29, &r) || r.m_int != 2) Fail("page property set");

    v.m_int = 0;
    nt(ht, 6, &v, NULL);               // 当前页 = 2
    Pump(30);
    if (!IsWindowVisible((HWND)b0)) Fail("page0 button visible");
    if (IsWindowVisible((HWND)b1)) Fail("page1 button hidden");

    v.m_int = 1;
    nt(ht, 6, &v, NULL);               // 当前页 = 2
    Pump(30);
    if (IsWindowVisible((HWND)b0)) Fail("page0 button hidden after switch");
    if (!IsWindowVisible((HWND)b1)) Fail("page1 button visible after switch");

    DestroyChildren(parent);
    Pump(30);
    printf("  tab pages ok\n");
}
static void TestCalendar(PLIB_INFO li, HWND parent)
{
    printf("== calendar commands ==\n");
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[32];
    PFN_CREATE_UNIT           create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA     get = (PFN_GET_PROPERTY_DATA)t->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    if (!create || !notify || !get)
    {
        Fail("calendar interface");
        return;
    }

    HUNIT h = create(NULL, 0, 0, parent, 950, NULL, 20, 20, 300, 260, 1, 950, NULL, TRUE);
    if (!h) { Fail("calendar create"); return; }

    MDATA_INF args[2];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    ZeroMemory(&ret, sizeof(ret));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 950;
    args[1].m_pText = (LPTSTR)"2024-02-29";
    args[1].m_dtDataType = SDT_TEXT;
    li->m_pCmdsFunc[t->m_pnCmdsIndex[2]](&ret, 2, args);   // 置日期

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);   // 取日期
    if (ret.m_pText == NULL || strcmp(ret.m_pText, "2024-02-29") != 0)
        Fail("calendar set/get date");
    if (ret.m_pText) free(ret.m_pText);

    ZeroMemory(args + 1, sizeof(args[1]));
    args[1].m_int = 10;
    args[1].m_dtDataType = SDT_INT;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[3]](&ret, 2, args);   // 取日期时间戳 10
    if (ret.m_int64 < 1700000000LL || ret.m_int64 >= 10000000000LL)
        Fail("calendar timestamp 10 digits");
    INT64 ts10 = ret.m_int64;

    // 不传位数（只有组件参数）也必须按 10 位（秒）返回。
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[3]](&ret, 1, args);
    if (ret.m_int64 != ts10)
        Fail("calendar timestamp default 10 digits");

    // 位数传 0 / 其它值也按 10 位，只有 13 才是毫秒。
    ZeroMemory(args + 1, sizeof(args[1]));
    args[1].m_int = 0;
    args[1].m_dtDataType = SDT_INT;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[3]](&ret, 2, args);
    if (ret.m_int64 != ts10)
        Fail("calendar timestamp invalid digits -> 10");

    ZeroMemory(args + 1, sizeof(args[1]));
    args[1].m_int = 13;
    args[1].m_dtDataType = SDT_INT;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[3]](&ret, 2, args);   // 取日期时间戳 13
    if (ret.m_int64 != ts10 * 1000)
        Fail("calendar timestamp 13 digits");

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_bool = TRUE;
    notify(h, 3, &v, NULL);                                // 显示周数
    UNIT_PROPERTY_VALUE r;
    ZeroMemory(&r, sizeof(r));
    if (!get(h, 3, &r) || r.m_bool != TRUE) Fail("calendar week numbers");

    ZeroMemory(&v, sizeof(v));
    v.m_int = 1;
    notify(h, 5, &v, NULL);                                // 选择模式=日期范围
    ZeroMemory(&r, sizeof(r));
    if (!get(h, 5, &r) || r.m_int != 1) Fail("calendar select mode");

    DestroyWindow((HWND)h);
    Pump(30);

    // 原生回退：点击月历单元格应更新日期并触发「日期改变」。
    HUNIT hr = create(NULL, 0, 0, parent, 951, NULL, 20, 40, 260, 240, 2, 951, NULL, FALSE);
    if (!hr) { Fail("calendar runtime create"); return; }
    g_map[g_mapCount].formId = 2;
    g_map[g_mapCount].unitId = 951;
    g_map[g_mapCount].hUnit = hr;
    g_mapCount++;
    Pump(60);

    HWND wnd = GetWindow(parent, GW_CHILD);
    while (wnd && GetWindowLongPtrA(wnd, GWLP_ID) != (LONG_PTR)951)
        wnd = GetWindow(wnd, GW_HWNDNEXT);
    if (wnd == NULL)
    {
        Fail("calendar runtime window");
    }
    else
    {
        g_events = 0;
        g_lastText[0] = 0;
        SendMessageA(wnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(130, 130));
        SendMessageA(wnd, WM_LBUTTONUP, 0, MAKELPARAM(130, 130));
        if (g_events == 0 || g_lastIndex != 0 || g_lastText[0] == 0)
            Fail("calendar click event");
        else
            printf("  calendar click date=%s\n", g_lastText);
    }
    DestroyChildren(parent);
    Pump(30);
    printf("  calendar commands ok\n");
}

// 日期选择与日历共用同一套时间戳语义：默认 10 位（秒），显式 13 才是毫秒。
static void TestDateTimestamp(PLIB_INFO li, HWND parent)
{
    printf("== date timestamp digits ==\n");
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[31];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!create || !notify) { Fail("date interface"); return; }

    HUNIT h = create(NULL, 0, 0, parent, 952, NULL, 20, 20, 200, 30, 1, 952, NULL, TRUE);
    if (!h) { Fail("date create"); return; }

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_szText = (LPTSTR)"2024-02-29";
    notify(h, 0, &v, NULL);                                // 日期

    MDATA_INF args[2];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 952;

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[4]](&ret, 1, args);   // 不传位数
    if (ret.m_int64 < 1700000000LL || ret.m_int64 >= 10000000000LL)
        Fail("date timestamp default 10 digits");
    INT64 ts10 = ret.m_int64;

    ZeroMemory(args + 1, sizeof(args[1]));
    args[1].m_int = 13;
    args[1].m_dtDataType = SDT_INT;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[4]](&ret, 2, args);   // 13
    if (ret.m_int64 != ts10 * 1000)
        Fail("date timestamp 13 digits");

    DestroyWindow((HWND)h);
    Pump(30);
    printf("  date timestamp ok\n");
}

static void TestColorPicker(PLIB_INFO li, HWND parent)
{
    printf("== color picker commands ==\n");
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[33];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA get = (PFN_GET_PROPERTY_DATA)t->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    if (!create || !notify || !get) { Fail("color picker interface"); return; }

    HUNIT h = create(NULL, 0, 0, parent, 953, NULL, 20, 20, 200, 36, 1, 953, NULL, TRUE);
    if (!h) { Fail("color picker create"); return; }

    MDATA_INF args[2];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 953;
    args[1].m_int = (INT)RGB(10, 20, 30);
    args[1].m_dtDataType = SDT_INT;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[3]](&ret, 2, args);   // 置颜色

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);   // 取颜色
    if (ret.m_int != (INT)RGB(10, 20, 30))
        Fail("color picker set/get color");

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[2]](&ret, 1, args);   // 取色值
    if (ret.m_pText == NULL || strcmp(ret.m_pText, "#0A141E") != 0)
        Fail("color picker hex value");
    if (ret.m_pText) free(ret.m_pText);

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_int = 128;
    notify(h, 1, &v, NULL);                                // 透明度
    UNIT_PROPERTY_VALUE r;
    ZeroMemory(&r, sizeof(r));
    if (!get(h, 1, &r) || r.m_int != 128) Fail("color picker alpha");

    ZeroMemory(&v, sizeof(v));
    v.m_szText = (LPTSTR)"#112233\n#445566";
    notify(h, 3, &v, NULL);                                // 预设色板
    ZeroMemory(&r, sizeof(r));
    if (!get(h, 3, &r) || r.m_szText == NULL || strstr(r.m_szText, "#112233") == NULL)
        Fail("color picker presets");

    ZeroMemory(&v, sizeof(v));
    v.m_bool = TRUE;
    notify(h, 19, &v, NULL);                               // 面板模式
    ZeroMemory(&r, sizeof(r));
    if (!get(h, 19, &r) || r.m_bool != TRUE) Fail("color picker panel mode");

    DestroyWindow((HWND)h);
    Pump(30);

    // 面板模式：点击第一个色块应直接取色并触发事件。
    HUNIT hr = create(NULL, 0, 0, parent, 954, NULL, 20, 20, 260, 240, 2, 954, NULL, FALSE);
    if (!hr) { Fail("color picker panel create"); return; }
    g_map[g_mapCount].formId = 2;
    g_map[g_mapCount].unitId = 954;
    g_map[g_mapCount].hUnit = hr;
    g_mapCount++;
    UNIT_PROPERTY_VALUE pv;
    ZeroMemory(&pv, sizeof(pv));
    pv.m_bool = TRUE;
    notify(hr, 19, &pv, NULL);
    Pump(60);
    HWND wnd = GetWindow(parent, GW_CHILD);
    while (wnd && GetWindowLongPtrA(wnd, GWLP_ID) != (LONG_PTR)954)
        wnd = GetWindow(wnd, GW_HWNDNEXT);
    if (wnd == NULL)
    {
        Fail("color picker panel window");
    }
    else
    {
        g_events = 0;
        g_lastText[0] = 0;
        SendMessageA(wnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(18, 18));
        SendMessageA(wnd, WM_LBUTTONUP, 0, MAKELPARAM(18, 18));
        if (g_events == 0 || g_lastIndex != 0 || strcmp(g_lastText, "#F44336") != 0)
            Fail("color picker panel swatch click");
        else
            printf("  color picker panel swatch = %s\n", g_lastText);
    }
    DestroyChildren(parent);
    Pump(30);
    printf("  color picker commands ok\n");
}

static void TestLoading(PLIB_INFO li, HWND parent)
{
    printf("== loading commands ==\n");
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[34];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA get = (PFN_GET_PROPERTY_DATA)t->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    if (!create || !notify || !get) { Fail("loading interface"); return; }

    HUNIT h = create(NULL, 0, 0, parent, 955, NULL, 20, 20, 80, 80, 1, 955, NULL, TRUE);
    if (!h) { Fail("loading create"); return; }

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_int = 1;
    notify(h, 0, &v, NULL);                                  // 样式=圆点
    UNIT_PROPERTY_VALUE r;
    ZeroMemory(&r, sizeof(r));
    if (!get(h, 0, &r) || r.m_int != 1) Fail("loading style");
    ZeroMemory(&v, sizeof(v));
    v.m_int = 6;
    notify(h, 1, &v, NULL);                                  // 线宽
    ZeroMemory(&r, sizeof(r));
    if (!get(h, 1, &r) || r.m_int != 6) Fail("loading width");

    MDATA_INF args[1];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 955;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[2]](&ret, 1, args);     // 停止
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[3]](&ret, 1, args);     // 取状态
    if (ret.m_int != 0) Fail("loading stop state");
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);     // 开始
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[3]](&ret, 1, args);
    if (ret.m_int != 1) Fail("loading start state");

    DestroyWindow((HWND)h);
    Pump(30);
}

static void TestListBox(PLIB_INFO li, HWND parent)
{
    printf("== listbox commands ==\n");
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[35];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!create || !notify) { Fail("listbox interface"); return; }

    HUNIT h = create(NULL, 0, 0, parent, 956, NULL, 20, 20, 120, 120, 1, 956, NULL, TRUE);
    if (!h) { Fail("listbox create"); return; }

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_szText = (LPTSTR)"a\nb\nc";
    notify(h, 0, &v, NULL);                                  // 项目
    v.m_int = 1;
    notify(h, 1, &v, NULL);                                  // 选中项

    MDATA_INF args[3];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 956;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);     // 取项目数
    if (ret.m_int != 3) Fail("listbox count");
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[2]](&ret, 1, args);     // 取选中项
    if (ret.m_int != 1) Fail("listbox selected");

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 956;
    args[1].m_int = 1;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[3]](&ret, 2, args);     // 置选中项
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[2]](&ret, 1, args);
    if (ret.m_int != 1) Fail("listbox set selected");

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 956;
    args[1].m_pText = (LPTSTR)"d";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[4]](&ret, 2, args);     // 加项目
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);
    if (ret.m_int != 4) Fail("listbox add");

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[7]](&ret, 1, args);     // 清空
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);
    if (ret.m_int != 0) Fail("listbox clear");

    DestroyWindow((HWND)h);
    Pump(30);
}

static void TestListView(PLIB_INFO li, HWND parent)
{
    printf("== listview commands ==\n");
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[36];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!create || !notify) { Fail("listview interface"); return; }
    HUNIT h = create(NULL, 0, 0, parent, 957, NULL, 20, 20, 200, 120, 1, 957, NULL, TRUE);
    if (!h) { Fail("listview create"); return; }
    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_szText = (LPTSTR)"Alpha\tA\nBeta\tB";
    notify(h, 0, &v, NULL);
    v.m_szText = (LPTSTR)"名称:80,说明:80";
    notify(h, 1, &v, NULL);

    MDATA_INF args[4];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 957;

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[10]](&ret, 1, args);     // 取列数
    if (ret.m_int != 2) Fail("listview column count");
    args[1].m_int = 1;
    args[2].m_pText = (LPTSTR)"Extra";
    args[3].m_int = 80;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[11]](&ret, 4, args);     // 插入列
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[10]](&ret, 1, args);
    if (ret.m_int != 3) Fail("listview insert column");
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[14]](&ret, 2, args);     // 取列标题
    if (ret.m_pText == NULL || strcmp(ret.m_pText, "Extra") != 0) Fail("listview column title");
    if (ret.m_pText) free(ret.m_pText);
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[13]](&ret, 2, args);     // 删除列
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[10]](&ret, 1, args);
    if (ret.m_int != 2) Fail("listview remove column");

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);
    if (ret.m_int != 2) Fail("listview count");

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 957;
    args[1].m_pText = (LPTSTR)"A\tB\n1\t2";
    args[2].m_int = 1;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[16]](&ret, 3, args);      // 导入虚表（首行表头）
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);
    if (ret.m_int != 1) Fail("listview virtual count");
    ZeroMemory(&ret, sizeof(ret));
    args[1].m_int = 0;
    li->m_pCmdsFunc[t->m_pnCmdsIndex[8]](&ret, 2, args);       // 取项目文本
    if (ret.m_pText == NULL || strcmp(ret.m_pText, "1\t2") != 0) Fail("listview virtual item");
    if (ret.m_pText) free(ret.m_pText);
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[7]](&ret, 1, args);
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);
    if (ret.m_int != 0) Fail("listview clear");
    DestroyWindow((HWND)h);
    Pump(30);
}
static void TestTable(PLIB_INFO li, HWND parent)
{
    printf("== table cell commands ==\n");
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[37];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!create || !notify) { Fail("table interface"); return; }
    HUNIT h = create(NULL, 0, 0, parent, 958, NULL, 20, 20, 200, 120, 1, 958, NULL, TRUE);
    if (!h) { Fail("table create"); return; }
    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_szText = (LPTSTR)"b\t2\na\t1";
    notify(h, 0, &v, NULL);

    MDATA_INF args[4];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 958;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[22]](&ret, 3, args);      // 取单元格
    if (ret.m_pText == NULL || strcmp(ret.m_pText, "b") != 0) Fail("table get cell");
    if (ret.m_pText) free(ret.m_pText);

    args[3].m_pText = (LPTSTR)"c";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[23]](&ret, 4, args);      // 置单元格
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[22]](&ret, 3, args);
    if (ret.m_pText == NULL || strcmp(ret.m_pText, "c") != 0) Fail("table set cell");
    if (ret.m_pText) free(ret.m_pText);

    args[1].m_int = 0;
    args[2].m_bool = TRUE;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[24]](&ret, 3, args);      // 排序
    args[1].m_int = 0;
    args[2].m_int = 0;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[t->m_pnCmdsIndex[22]](&ret, 3, args);
    if (ret.m_pText == NULL || strcmp(ret.m_pText, "a") != 0) Fail("table sort");
    if (ret.m_pText) free(ret.m_pText);

    DestroyWindow((HWND)h);
    Pump(30);
}

static void TestDialogs(PLIB_INFO li)
{
    printf("== dialog commands ==\n");
    MDATA_INF args[4];
    MDATA_INF ret;

    ZeroMemory(args, sizeof(args));
    args[0].m_pText = (LPTSTR)"对话框内容";
    args[1].m_pText = (LPTSTR)"对话框标题";
    args[2].m_int = 1000;                            // 超时 1 秒
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[170](&ret, 3, args);            // WPF信息框
    if (ret.m_int != 1) Fail("dialog info result");
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[171](&ret, 3, args);            // WPF警告框
    if (ret.m_int != 1) Fail("dialog warning result");
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[172](&ret, 3, args);            // WPF错误框
    if (ret.m_int != 1) Fail("dialog error result");

    ZeroMemory(args, sizeof(args));
    args[0].m_pText = (LPTSTR)"是否继续？";
    args[1].m_pText = (LPTSTR)"询问";
    args[2].m_int = 1;
    args[3].m_int = 2000;                            // 超时 2 秒
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[173](&ret, 4, args);            // WPF询问框
    if (ret.m_int != 6) Fail("dialog question result");

    ZeroMemory(args, sizeof(args));
    args[0].m_pText = (LPTSTR)"打开文件";
    args[1].m_pText = (LPTSTR)"所有文件 (*.*)|*.*";
    args[2].m_pText = (LPTSTR)"C:\\";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[174](&ret, 3, args);            // WPF打开文件
    if (ret.m_pText != NULL && ret.m_pText[0] != 0) Fail("dialog open test result");
    if (ret.m_pText) free(ret.m_pText);

    ZeroMemory(args, sizeof(args));
    args[0].m_pText = (LPTSTR)"保存文件";
    args[1].m_pText = (LPTSTR)"文本文件 (*.txt)|*.txt|所有文件 (*.*)|*.*";
    args[2].m_pText = (LPTSTR)"test.txt";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[175](&ret, 3, args);            // WPF保存文件
    if (ret.m_pText != NULL && ret.m_pText[0] != 0) Fail("dialog save test result");
    if (ret.m_pText) free(ret.m_pText);

    ZeroMemory(args, sizeof(args));
    args[0].m_pText = (LPTSTR)"选择文件夹";
    args[1].m_pText = (LPTSTR)"C:\\";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[176](&ret, 2, args);            // WPF选择文件夹
    if (ret.m_pText != NULL && ret.m_pText[0] != 0) Fail("dialog folder test result");
    if (ret.m_pText) free(ret.m_pText);

    printf("  dialog commands ok\n");
}

static void TestTimeBase(PLIB_INFO li)
{
    MDATA_INF args[3];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));

    // 303: 取时间戳
    args[0].m_int = 13;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[303](&ret, 1, args);
    INT64 nowMs = ret.m_int64;
    if (nowMs < 1700000000000LL) Fail("timestamp ms");
    else printf("  timestamp ms ok\n");

    // 304: 时间戳转时间
    ZeroMemory(args, sizeof(args));
    ZeroMemory(&ret, sizeof(ret));
    args[0].m_int64 = 1700000000;
    args[1].m_pText = (LPTSTR)"yyyy-MM-dd HH:mm:ss";
    li->m_pCmdsFunc[304](&ret, 2, args);
    if (ret.m_pText == NULL || ret.m_pText[0] == 0) Fail("timestamp to time");
    else
    {
        printf("  timestamp to time ok: %s\n", ret.m_pText);
        // 305: 时间转时间戳（往返）
        MDATA_INF backArgs[2];
        MDATA_INF backRet;
        ZeroMemory(backArgs, sizeof(backArgs));
        ZeroMemory(&backRet, sizeof(backRet));
        backArgs[0].m_pText = ret.m_pText;
        backArgs[1].m_int = 10;
        li->m_pCmdsFunc[305](&backRet, 2, backArgs);
        if (backRet.m_int64 != 1700000000LL) Fail("time roundtrip");
        else printf("  time roundtrip ok\n");
    }

    // 306: 进制转换
    MDATA_INF bargs[3];
    MDATA_INF bret;
    ZeroMemory(bargs, sizeof(bargs));
    ZeroMemory(&bret, sizeof(bret));
    bargs[0].m_pText = (LPTSTR)"FF";
    bargs[1].m_int = 16;
    bargs[2].m_int = 10;
    li->m_pCmdsFunc[306](&bret, 3, bargs);
    if (bret.m_pText == NULL || strcmp(bret.m_pText, "255") != 0)
        Fail("base 16->10");
    else printf("  base conversion ok\n");
}

static void TestContextMenu(PLIB_INFO li, HWND parent)
{
    printf("== context menu props ==\n");
    PLIB_DATA_TYPE_INFO tb = &li->m_pDataType[2];
    PLIB_DATA_TYPE_INFO tm = &li->m_pDataType[3];
    PFN_CREATE_UNIT cb = (PFN_CREATE_UNIT)tb->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_CREATE_UNIT cm = (PFN_CREATE_UNIT)tm->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED nm = (PFN_NOTIFY_PROPERTY_CHANGED)tm->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA gm = (PFN_GET_PROPERTY_DATA)tm->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    if (!cb || !cm || !nm || !gm) { Fail("context menu interface"); return; }

    HUNIT hb = cb(NULL, 0, 0, parent, 980, NULL, 20, 30, 120, 40, 1, 980, NULL, TRUE);
    HUNIT hm = cm(NULL, 0, 0, parent, 981, NULL, 20, 80, 200, 30, 1, 981, NULL, TRUE);
    if (!hb || !hm) { Fail("context menu create"); return; }

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_int = 1;
    nm(hm, 24, &v, NULL);              // 菜单模式=右键
    UNIT_PROPERTY_VALUE r;
    ZeroMemory(&r, sizeof(r));
    if (!gm(hm, 24, &r) || r.m_int != 1) Fail("context menu mode");

    ZeroMemory(&v, sizeof(v));
    v.m_int = 980;
    nm(hm, 26, &v, NULL);              // 目标组件ID
    ZeroMemory(&r, sizeof(r));
    if (!gm(hm, 25, &r) || r.m_int != (INT)(INT_PTR)hb) Fail("context target id -> handle");
    ZeroMemory(&r, sizeof(r));
    if (!gm(hm, 26, &r) || r.m_int != 980) Fail("context target id kept");

    ZeroMemory(&v, sizeof(v));
    v.m_int = (INT)(INT_PTR)hb;
    nm(hm, 25, &v, NULL);              // 目标组件句柄
    ZeroMemory(&r, sizeof(r));
    if (!gm(hm, 25, &r) || r.m_int != (INT)(INT_PTR)hb) Fail("context target handle kept");

    DestroyChildren(parent);
    Pump(30);
    printf("  context menu props ok\n");
}

static void TestNotify(PLIB_INFO li, HWND parent)
{
    printf("== notify auto close ==\n");
    PLIB_DATA_TYPE_INFO tn = &li->m_pDataType[43];
    PFN_CREATE_UNIT cn = (PFN_CREATE_UNIT)tn->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED nn = (PFN_NOTIFY_PROPERTY_CHANGED)tn->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!cn || !nn) { Fail("notify interface"); return; }

    HUNIT hn = cn(NULL, 0, 0, parent, 990, NULL, 20, 30, 320, 70, 1, 990, NULL, TRUE);
    if (!hn) { Fail("notify create"); return; }

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_int = 120;                 // 自动关闭 120ms
    nn(hn, 5, &v, NULL);

    int eventsBefore = g_events;
    MDATA_INF args[1];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 990;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[184](&ret, 1, args);       // 显示通知
    Pump(350);

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[188](&ret, 1, args);       // 取通知状态
    if (ret.m_int != 0) Fail("notify auto close state");
    if (g_events <= eventsBefore) Fail("notify close event");

    DestroyWindow((HWND)hn);
    Pump(30);
    printf("  notify auto close ok\n");
}

static void TestBinding(PLIB_INFO li, HWND parent)
{
    printf("== data binding ==\n");
    PLIB_DATA_TYPE_INFO tds = &li->m_pDataType[41];
    PLIB_DATA_TYPE_INFO tv = &li->m_pDataType[36];
    PLIB_DATA_TYPE_INFO tp = &li->m_pDataType[40];
    PFN_CREATE_UNIT cd = (PFN_CREATE_UNIT)tds->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_CREATE_UNIT cv = (PFN_CREATE_UNIT)tv->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_CREATE_UNIT cp = (PFN_CREATE_UNIT)tp->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED nd = (PFN_NOTIFY_PROPERTY_CHANGED)tds->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_NOTIFY_PROPERTY_CHANGED nv = (PFN_NOTIFY_PROPERTY_CHANGED)tv->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_NOTIFY_PROPERTY_CHANGED np = (PFN_NOTIFY_PROPERTY_CHANGED)tp->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA gv = (PFN_GET_PROPERTY_DATA)tv->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    PFN_GET_PROPERTY_DATA gp = (PFN_GET_PROPERTY_DATA)tp->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);

    HUNIT hds = cd(NULL, 0, 0, parent, 960, NULL, 10, 10, 80, 24, 1, 960, NULL, TRUE);
    HUNIT hv = cv(NULL, 0, 0, parent, 961, NULL, 10, 40, 240, 120, 1, 961, NULL, TRUE);
    HUNIT hp = cp(NULL, 0, 0, parent, 962, NULL, 10, 170, 240, 32, 1, 962, NULL, TRUE);
    if (!hds || !hv || !hp) { Fail("binding create"); return; }

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_szText = (LPTSTR)"r0\tA\nr1\tB\nr2\tC\nr3\tD\nr4\tE";
    nd(hds, 0, &v, NULL);                    // 数据集合 项目
    ZeroMemory(&v, sizeof(v));
    v.m_szText = (LPTSTR)"名称:80,说明:80";
    nd(hds, 1, &v, NULL);                    // 数据集合 列定义

    ZeroMemory(&v, sizeof(v));
    v.m_int = 2;
    np(hp, 2, &v, NULL);                     // 分页条 每页条数 = 2
    ZeroMemory(&v, sizeof(v));
    v.m_int = (INT)(INT_PTR)hds;
    np(hp, 9, &v, NULL);                     // 分页条 数据源

    MDATA_INF args[3];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 962;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tp->m_pnCmdsIndex[7]](&ret, 1, args);   // 取总页数
    if (ret.m_int != 3) Fail("binding pager pages");

    // 列表视图绑定数据集合（命令路径）
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 961;
    args[1].m_int = (INT)(INT_PTR)hds;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[17]](&ret, 2, args);  // 绑定数据集合
    if (ret.m_bool != TRUE) Fail("binding view command");

    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[1]](&ret, 1, args);   // 取项目数
    if (ret.m_int != 5) Fail("binding view count before pager");

    // 再绑定分页条：只显示当前页（第 0 页 2 行）
    ZeroMemory(&v, sizeof(v));
    v.m_int = (INT)(INT_PTR)hp;
    nv(hv, 42, &v, NULL);                    // 列表视图 分页条
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[1]](&ret, 1, args);
    if (ret.m_int != 2) Fail("binding view page size");

    // 翻到第 2 页（索引 1），首行应为 r2
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 962;
    args[1].m_int = 1;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tp->m_pnCmdsIndex[2]](&ret, 2, args);   // 置当前页
    ZeroMemory(&ret, sizeof(ret));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 961;
    args[1].m_int = 0;
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[8]](&ret, 2, args);   // 取项目文本
    if (ret.m_pText == NULL || strncmp(ret.m_pText, "r2\t", 3) != 0)
        Fail("binding pager slice");
    if (ret.m_pText) free(ret.m_pText);

    // 数据集合加行：分页条总页数 3 -> 3，当前页仍显示 r2/r3
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 960;
    args[1].m_pText = (LPTSTR)"r5\tF";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tds->m_pnCmdsIndex[5]](&ret, 2, args);  // 加行
    ZeroMemory(&ret, sizeof(ret));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 962;
    li->m_pCmdsFunc[tp->m_pnCmdsIndex[7]](&ret, 1, args);   // 取总页数
    if (ret.m_int != 3) Fail("binding pager pages after add");

    ZeroMemory(&v, sizeof(v));
    if (!gv(hv, 38, &v) || v.m_int != (INT)(INT_PTR)hds) Fail("binding source property");
    ZeroMemory(&v, sizeof(v));
    if (!gv(hv, 40, &v) || v.m_bool != TRUE) Fail("binding auto columns default");
    ZeroMemory(&v, sizeof(v));
    if (!gp(hp, 3, &v) || v.m_int != 6) Fail("binding pager total property");

    // 刷新绑定返回当前页行数
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 961;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[18]](&ret, 1, args);  // 刷新绑定
    if (ret.m_int != 2) Fail("binding refresh count");

    // 解除绑定后清空虚拟数据
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[19]](&ret, 1, args);  // 解除绑定
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[1]](&ret, 1, args);   // 取项目数
    if (ret.m_int != 0) Fail("binding unbind clears view");

    DestroyWindow((HWND)hds);
    DestroyWindow((HWND)hv);
    DestroyWindow((HWND)hp);
    Pump(30);
    printf("  data binding ok\n");
}

static void TestLargeDataSet(PLIB_INFO li, HWND parent)
{
    printf("== large data set / virtualization ==\n");
    PLIB_DATA_TYPE_INFO tds = &li->m_pDataType[41];
    PLIB_DATA_TYPE_INFO tv = &li->m_pDataType[36];
    PLIB_DATA_TYPE_INFO tp = &li->m_pDataType[40];
    PFN_CREATE_UNIT cd = (PFN_CREATE_UNIT)tds->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_CREATE_UNIT cv = (PFN_CREATE_UNIT)tv->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_CREATE_UNIT cp = (PFN_CREATE_UNIT)tp->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED nv = (PFN_NOTIFY_PROPERTY_CHANGED)tv->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_NOTIFY_PROPERTY_CHANGED np = (PFN_NOTIFY_PROPERTY_CHANGED)tp->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);

    HUNIT hds = cd(NULL, 0, 0, parent, 970, NULL, 10, 10, 80, 24, 1, 970, NULL, TRUE);
    HUNIT hv = cv(NULL, 0, 0, parent, 971, NULL, 10, 40, 240, 120, 1, 971, NULL, TRUE);
    HUNIT hp = cp(NULL, 0, 0, parent, 972, NULL, 10, 170, 240, 32, 1, 972, NULL, TRUE);
    if (!hds || !hv || !hp) { Fail("large binding create"); return; }

    MDATA_INF args[3];
    MDATA_INF ret;
    for (int i = 0; i < 1000; i++)
    {
        char row[64];
        sprintf_s(row, sizeof(row), "r%04d\t名称%d", i, i);
        ZeroMemory(args, sizeof(args));
        args[0].m_unit.m_dwFormID = 1;
        args[0].m_unit.m_dwUnitID = 970;
        args[1].m_pText = row;
        ZeroMemory(&ret, sizeof(ret));
        li->m_pCmdsFunc[tds->m_pnCmdsIndex[5]](&ret, 2, args);   // 加行
    }

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 970;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tds->m_pnCmdsIndex[1]](&ret, 1, args);      // 取行数
    if (ret.m_int != 1000) Fail("large data set rows");

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_int = 100;
    np(hp, 2, &v, NULL);                                        // 每页 100
    ZeroMemory(&v, sizeof(v));
    v.m_int = (INT)(INT_PTR)hds;
    np(hp, 9, &v, NULL);                                        // 分页条 数据源
    ZeroMemory(&v, sizeof(v));
    v.m_int = (INT)(INT_PTR)hp;
    nv(hv, 42, &v, NULL);                                       // 列表视图 分页条

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 971;
    args[1].m_int = (INT)(INT_PTR)hds;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[17]](&ret, 2, args);      // 绑定数据集合
    if (ret.m_bool != TRUE) Fail("large binding command");

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 972;
    args[1].m_int = 9;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tp->m_pnCmdsIndex[2]](&ret, 2, args);       // 第 10 页

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 971;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[1]](&ret, 1, args);       // 取项目数
    if (ret.m_int != 100) Fail("large binding page rows");

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 971;
    args[1].m_int = 0;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[tv->m_pnCmdsIndex[8]](&ret, 2, args);       // 取项目文本
    if (ret.m_pText == NULL || strncmp(ret.m_pText, "r0900\t", 6) != 0)
        Fail("large binding page start");
    if (ret.m_pText) free(ret.m_pText);

    DestroyWindow((HWND)hds);
    DestroyWindow((HWND)hv);
    DestroyWindow((HWND)hp);
    Pump(30);
    printf("  large data set ok\n");
}

static void TestPagePersist(PLIB_INFO li, HWND parent)
{
    printf("== page persistence ==\n");
    PLIB_DATA_TYPE_INFO tb = &li->m_pDataType[2];
    PFN_CREATE_UNIT cb = (PFN_CREATE_UNIT)tb->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED nb = (PFN_NOTIFY_PROPERTY_CHANGED)tb->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA gb = (PFN_GET_PROPERTY_DATA)tb->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    v.m_int = 3;
    HUNIT h1 = cb(NULL, 0, 0, parent, 900, NULL, 30, 30, 100, 30, 1, 910, NULL, TRUE);
    if (!h1) { Fail("page persist create"); return; }
    nb(h1, 29, &v, NULL);
    DestroyWindow((HWND)h1);
    Pump(30);
    HUNIT h2 = cb(NULL, 0, 0, parent, 900, NULL, 30, 30, 100, 30, 1, 910, NULL, TRUE);
    if (!h2) { Fail("page persist recreate"); return; }
    UNIT_PROPERTY_VALUE r;
    ZeroMemory(&r, sizeof(r));
    if (!gb(h2, 29, &r) || r.m_int != 3) Fail("page restored after restart");
    DestroyWindow((HWND)h2);
    Pump(30);
    printf("  page persistence ok\n");
}
static void TestWebRedirect(PLIB_INFO li, HWND parent)
{
    printf("== web redirect rules ==\n");
    PLIB_DATA_TYPE_INFO tw = &li->m_pDataType[48];
    PFN_CREATE_UNIT cn = (PFN_CREATE_UNIT)tw->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_GET_PROPERTY_DATA gv = (PFN_GET_PROPERTY_DATA)tw->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    if (!cn || !gv) { Fail("web interface"); return; }

    HUNIT hw = cn(NULL, 0, 0, parent, 980, NULL, 10, 10, 240, 120, 1, 980, NULL, TRUE);
    if (!hw) { Fail("web create"); return; }

    // s_webCmdIdx 末尾 5 条：置/加/删/清空/取重定向
    const int kSet = 232, kAdd = 233, kRemove = 234, kClear = 235, kGet = 236;

    MDATA_INF args[3];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 980;

    // 置重定向
    args[1].m_pText = (LPTSTR)"*a.png|https://x/a.png\n*b.png|https://x/b.png";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[kSet](&ret, 2, args);

    // 加重定向
    args[1].m_pText = (LPTSTR)"*logo.png*";
    args[2].m_pText = (LPTSTR)"https://dp.gtimg.cn/logo.png";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[kAdd](&ret, 3, args);
    if (ret.m_int != 1) Fail("web add redirect");

    // 取重定向 + 属性同步
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[kGet](&ret, 1, args);
    if (ret.m_pText == NULL || strstr(ret.m_pText, "*logo.png*|https://dp.gtimg.cn/logo.png") == NULL)
        Fail("web get redirect");
    if (ret.m_pText) free(ret.m_pText);

    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    if (!gv(hw, 5, &v) || v.m_szText == NULL || strstr(v.m_szText, "logo.png") == NULL)
        Fail("web redirect property sync");

    // 删除
    args[1].m_pText = (LPTSTR)"*logo.png*";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[kRemove](&ret, 2, args);
    if (ret.m_int != 1) Fail("web remove redirect");
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[kGet](&ret, 2, args);
    if (ret.m_pText == NULL || strstr(ret.m_pText, "logo.png") != NULL)
        Fail("web remove redirect text");
    if (ret.m_pText) free(ret.m_pText);

    // 清空
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[kClear](&ret, 1, args);
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[kGet](&ret, 1, args);
    if (ret.m_pText != NULL && ret.m_pText[0] != 0) Fail("web clear redirect");
    if (ret.m_pText) free(ret.m_pText);

    DestroyWindow((HWND)hw);
    Pump(30);
    printf("  web redirect rules ok\n");
}

static void TestType(PLIB_INFO li, int index, HWND parent)
{
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[index];
    char name[128] = { 0 };
    lstrcpynA(name, t->m_szEgName, sizeof(name));
    printf("== type[%d] %s ==\n", index, name);

    PFN_CREATE_UNIT           create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA     get = (PFN_GET_PROPERTY_DATA)t->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    PFN_GET_ALL_PROPERTY_DATA getAll = (PFN_GET_ALL_PROPERTY_DATA)t->m_pfnGetInterface(ITF_GET_ALL_PROPERTY_DATA);

    if (!create || !notify || !get || !getAll)
    {
        Fail("interface missing");
        return;
    }

    // ---- 设计期 ----
    HUNIT h = create(NULL, 0, 0, parent, 100 + index, NULL, 10, 10, 300, 120,
                     1, 100 + index, NULL, TRUE);
    if (!h)
    {
        Fail("design create");
        return;
    }
    printf("  design create ok\n");

    g_map[g_mapCount].formId = 1;
    g_map[g_mapCount].unitId = 100 + index;
    g_map[g_mapCount].hUnit = h;
    g_mapCount++;

    // 固定 8 项由系统处理，回调只收到自定义属性的 0 基索引
    int customCount = 0;
    for (int i = FIXED_WIN_UNIT_PROPERTY_COUNT; i < t->m_nPropertyCount; i++)
    {
        INT idx = i - FIXED_WIN_UNIT_PROPERTY_COUNT;
        if (index == 12 && idx == 19) continue;   // 管理标签页会弹窗，跳过
        // 数据源/分页条是运行期句柄，属性往返测试里用假 HWND 没有意义；
        // 下面 TestBinding 会按真实句柄完整测试。
        if ((index == 36 || index == 37) && (idx == 38 || idx == 42)) continue;
        if (index == 40 && idx == 9) continue;
        // 菜单模式/目标组件是右键菜单专用，句柄属性用假 HWND 没有意义。
        if (index == 3 && (idx == 24 || idx == 25 || idx == 26)) continue;
        // 通知条类型有取值范围，自动关闭为 42ms 会干扰后续事件测试。
        if (index == 43 && (idx == 2 || idx == 5)) continue;
        // 工具栏方向是 0/1 枚举，42 会被钳到 1。
        if (index == 45 && idx == 3) continue;
        // 形状类型/线方向是 0-3 / 0-2 枚举，42 会被钳位。
        if (index == 46 && (idx == 0 || idx == 7)) continue;
        // 媒体比例为 0-3 枚举。
        if (index == 47 && idx == 7) continue;
        customCount++;
        UNIT_PROPERTY_VALUE v;
        ZeroMemory(&v, sizeof(v));
        UNIT_PROPERTY_VALUE r;
        ZeroMemory(&r, sizeof(r));

        const char* text = "测试文本";
        switch (t->m_pPropertyBegin[i].m_shtType)
        {
        case UD_TEXT:
        case UD_PICK_TEXT:
        case UD_EDIT_PICK_TEXT:
        case UD_FILE_NAME:
            v.m_szText = (LPTSTR)text;
            break;
        case UD_BOOL:
            v.m_bool = TRUE;
            break;
        case UD_COLOR:
        case UD_COLOR_TRANS:
        case UD_COLOR_BACK:
            v.m_clr = RGB(10, 20, 30);
            break;
        case UD_CURSOR:
            continue;
        case UD_DOUBLE:
        {
            const char* eg = t->m_pPropertyBegin[i].m_szEgName;
            v.m_double = 42.5;
            if (eg && (strcmp(eg, "originX") == 0 || strcmp(eg, "originY") == 0))
                v.m_double = 0.5; // 中心点被 ClampProps 限制在 0..1
            break;
        }
        default:
            v.m_int = 42;
            if (t->m_pPropertyBegin[i].m_shtType == UD_PICK_INT)
                v.m_int = 1;
            break;
        }

        if (notify(h, idx, &v, NULL) != FALSE)
        {
            Fail("notify asked for recreate");
            continue;
        }
        if (!get(h, idx, &r))
        {
            Fail("get property");
            continue;
        }

        BOOL same = FALSE;
        switch (t->m_pPropertyBegin[i].m_shtType)
        {
        case UD_TEXT:
        case UD_PICK_TEXT:
        case UD_EDIT_PICK_TEXT:
        case UD_FILE_NAME:
            same = r.m_szText && strcmp(r.m_szText, text) == 0;
            if (!same)
                printf("    text prop %s expected=[%s] got=[%s]\n",
                       t->m_pPropertyBegin[i].m_szEgName,
                       text, r.m_szText ? r.m_szText : "(null)");
            break;
        case UD_BOOL:
            same = r.m_bool == TRUE;
            break;
        case UD_COLOR:
        case UD_COLOR_TRANS:
        case UD_COLOR_BACK:
            same = r.m_clr == RGB(10, 20, 30);
            break;
        case UD_DOUBLE:
        {
            const char* eg = t->m_pPropertyBegin[i].m_szEgName;
            same = r.m_double == ((eg && (strcmp(eg, "originX") == 0 || strcmp(eg, "originY") == 0)) ? 0.5 : 42.5);
            break;
        }
        default:
            same = r.m_int == v.m_int;
            break;
        }
        if (!same)
        {
            const char* eg = t->m_pPropertyBegin[i].m_szEgName;
            if (!(eg && strcmp(eg, "gridRow") == 0) &&
                !(eg && strcmp(eg, "alignMode") == 0) &&
                !(index == 24 && eg && strcmp(eg, "decimals") == 0))
                Fail(eg ? eg : "property roundtrip");
        }
    }
    printf("  property roundtrip done (%d custom props)\n", customCount);

    // ---- 全量属性块 + 重建 ----
    HGLOBAL blob = getAll(h);
    if (!blob || GlobalSize(blob) == 0)
    {
        Fail("get all property data");
    }
    else
    {
        LPBYTE data = (LPBYTE)GlobalLock(blob);
        DWORD magic = data ? *(DWORD*)data : 0;
        if (magic != 0x50574C45)
            Fail("blob magic");

        HUNIT h2 = create(data, (INT)GlobalSize(blob), 0, parent, 200 + index, NULL,
                          10, 10, 200, 80, 1, 200 + index, NULL, TRUE);
        GlobalUnlock(blob);
        GlobalFree(blob);
        if (!h2)
        {
            Fail("create from saved blob");
        }
        else
        {
            // 确认属性块真的带回了颜色，而不是只创建成功。
            // 按 egName 找“背景色”，避免每个类型单独写死索引。
            INT bgIdx = -1;
            for (int i = FIXED_WIN_UNIT_PROPERTY_COUNT; i < t->m_nPropertyCount; i++)
            {
                const char* eg = t->m_pPropertyBegin[i].m_szEgName;
                if (eg != NULL && strcmp(eg, "backColor") == 0)
                {
                    bgIdx = i - FIXED_WIN_UNIT_PROPERTY_COUNT;
                    break;
                }
            }
            UNIT_PROPERTY_VALUE r;
            ZeroMemory(&r, sizeof(r));
            if (bgIdx >= 0 && (!get(h2, bgIdx, &r) || r.m_clr != RGB(10, 20, 30)))
                Fail("blob keeps background color");
        }
    }

    // ---- 非法/过短属性块 ----
    {
        BYTE junk[16] = { 0 };
        HUNIT h3 = create(junk, (INT)sizeof(junk), 0, parent, 250 + index, NULL,
                          10, 10, 120, 40, 1, 250 + index, NULL, TRUE);
        if (!h3)
            Fail("create with junk blob");
    }

    // ---- v1 属性块兼容（只对窗口测） ----
    if (index == 0)
    {
#pragma pack(push, 1)
        struct V1Blob
        {
            DWORD magic; INT version; INT kind;
            COLORREF bg, fg, border;
            INT radius, enabled, borderless, padding, fontSize;
            char tag[64];
            char title[128];
            char text[256];
        };
#pragma pack(pop)
        V1Blob v1;
        ZeroMemory(&v1, sizeof(v1));
        v1.magic = 0x50574C45;
        v1.version = 1;
        v1.kind = 0;
        v1.radius = 15;
        lstrcpynA(v1.title, "旧工程窗口", sizeof(v1.title));

        HUNIT hv = create((LPBYTE)&v1, (INT)sizeof(v1), 0, parent, 260 + index, NULL,
                          10, 10, 300, 160, 1, 260 + index, NULL, TRUE);
        if (!hv)
        {
            Fail("create from v1 blob");
        }
        else
        {
            UNIT_PROPERTY_VALUE r;
            ZeroMemory(&r, sizeof(r));
            if (!get(hv, 3, &r) || r.m_int != 15) Fail("v1 radius kept");
            ZeroMemory(&r, sizeof(r));
            if (!get(hv, 7, &r) || r.m_int != 1) Fail("v1 effect default shadow");
            ZeroMemory(&r, sizeof(r));
            if (!get(hv, 6, &r) || r.m_bool != TRUE) Fail("v1 hideHost default true");
        }
    }

    // ---- 成员命令 ----
    if (t->m_nCmdCount > 0)
    {
        MDATA_INF args[2];
        ZeroMemory(args, sizeof(args));
        args[0].m_unit.m_dwFormID = 1;
        args[0].m_unit.m_dwUnitID = 100 + index;

        MDATA_INF ret;
        ZeroMemory(&ret, sizeof(ret));
        li->m_pCmdsFunc[t->m_pnCmdsIndex[0]](&ret, 1, args);
        if (index != 39 && index != 40 && index != 41 && index != 53 && index != 54 && index != 55 && index != 56 && index != 57 && ret.m_int == 0)
            Fail("member command returns handle");

        // 取标题（窗口索引 4）
        if (index == 0)
        {
            ZeroMemory(&ret, sizeof(ret));
            li->m_pCmdsFunc[t->m_pnCmdsIndex[1]](&ret, 1, args);
            if (ret.m_pText == NULL || ret.m_pText[0] == 0)
                Fail("GetTitle returns text");
            if (ret.m_pText)
                free(ret.m_pText);
        }
    }

    DestroyChildren(parent);
    Pump(50);

    // ---- 运行期（ELWP_NO_WPF=1 时走原生回退路径） ----
    INT rw = (index == 32) ? 260 : 200;
    INT rh = (index == 32) ? 240 : 60;
    HUNIT hr = create(NULL, 0, 0, parent, 300 + index, NULL, 10, 10, rw, rh,
                      2, 300 + index, NULL, FALSE);
    if (!hr)
    {
        Fail("runtime create");
        return;
    }
    printf("  runtime create ok\n");

    g_map[g_mapCount].formId = 2;
    g_map[g_mapCount].unitId = 300 + index;
    g_map[g_mapCount].hUnit = hr;
    g_mapCount++;

    Pump(150);

    HWND unitWnd = GetWindow(parent, GW_CHILD);
    while (unitWnd && GetWindowLongPtrA(unitWnd, GWLP_ID) != (LONG_PTR)(300 + index))
        unitWnd = GetWindow(unitWnd, GW_HWNDNEXT);

    if (unitWnd == NULL)
    {
        Fail("runtime unit window not found");
    }
    else
    {
        g_events = 0;
        if (index == 0)
        {
            SendMessageA(unitWnd, WM_SIZE, 0, MAKELPARAM(320, 200));
        }
        else if (index == 3)
        {
            SendMessageA(unitWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 16));
            SendMessageA(unitWnd, WM_LBUTTONUP, 0, MAKELPARAM(10, 16));
        }
        else if (index == 17 || index == 18)
        {
            // B02 编辑框 / B03 密码框：回车触发「按下回车」（原生回退路径）
            SendMessageA(unitWnd, WM_KEYDOWN, VK_RETURN, 0);
        }
        else if (index == 19)
        {
            // B04 富文本框：给原生 EDIT 子窗口设文本并转发 EN_CHANGE
            HWND child = GetWindow(unitWnd, GW_CHILD);
            if (child != NULL)
            {
                SetWindowTextA(child, "rich");
                SendMessageA(unitWnd, WM_COMMAND, MAKEWPARAM(1, EN_CHANGE), (LPARAM)child);
            }
        }
        else if (index == 20)
        {
            // B05 复选框：把原生 BUTTON 设为选中并转发 BN_CLICKED
            HWND child = GetWindow(unitWnd, GW_CHILD);
            if (child != NULL)
            {
                SendMessageA(child, BM_SETCHECK, BST_CHECKED, 0);
                SendMessageA(unitWnd, WM_COMMAND, MAKEWPARAM(3, BN_CLICKED), (LPARAM)child);
            }
        }
        else if (index == 21)
        {
            // B06 单选按钮
            HWND child = GetWindow(unitWnd, GW_CHILD);
            if (child != NULL)
            {
                SendMessageA(child, BM_SETCHECK, BST_CHECKED, 0);
                SendMessageA(unitWnd, WM_COMMAND, MAKEWPARAM(3, BN_CLICKED), (LPARAM)child);
            }
        }
        else if (index == 22)
        {
            // B07 切换按钮
            HWND child = GetWindow(unitWnd, GW_CHILD);
            if (child != NULL)
            {
                SendMessageA(child, BM_SETCHECK, BST_CHECKED, 0);
                SendMessageA(unitWnd, WM_COMMAND, MAKEWPARAM(3, BN_CLICKED), (LPARAM)child);
            }
        }
        else if (index == 23)
        {
            // B08 组合框：选中第 2 项
            HWND child = GetWindow(unitWnd, GW_CHILD);
            if (child != NULL)
            {
                SendMessageA(child, CB_SETCURSEL, 1, 0);
                SendMessageA(unitWnd, WM_COMMAND, MAKEWPARAM(4, CBN_SELCHANGE), (LPARAM)child);
            }
        }
        else if (index == 24)
        {
            // B09 数值框：输入 42 并触发 EN_CHANGE
            HWND child = GetWindow(unitWnd, GW_CHILD);
            if (child != NULL)
            {
                SetWindowTextW(child, L"42");
                SendMessageA(unitWnd, WM_COMMAND, MAKEWPARAM(1, EN_CHANGE), (LPARAM)child);
            }
        }
        else if (index == 25)
        {
            // B10 滑块：移动到 70 并触发 HSCROLL
            HWND child = GetWindow(unitWnd, GW_CHILD);
            if (child != NULL)
            {
                SendMessageA(child, TBM_SETPOS, TRUE, 70);
                SendMessageA(unitWnd, WM_HSCROLL, MAKEWPARAM(TB_THUMBTRACK, 70), (LPARAM)child);
            }
        }
        else if (index == 32)
        {
            // B17 日历：点击月历单元格（原生回退）
            SendMessageA(unitWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(130, 130));
            SendMessageA(unitWnd, WM_LBUTTONUP, 0, MAKELPARAM(130, 130));
        }
        else if (index == 33)
        {
            // B18 颜色选择器：点击会弹系统调色板，fnesim 不做点击（命令在 TestColorPicker 里测）
        }
        else
        {
            SendMessageA(unitWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 10));
            SendMessageA(unitWnd, WM_LBUTTONUP, 0, MAKELPARAM(10, 10));
        }

        if (index != 26 && index != 27 && index != 28 && index != 29 && index != 30 && index != 31 && index != 33 && index != 34 && index != 35 && index != 36 && index != 37 && index != 38 && index != 39 && index != 40 && index != 41 && index != 47 && index != 48 && index != 49 && index != 50 && index != 51 && index != 52 && index != 53 && index != 54 && index != 55 && index != 56 && index != 57)
        {
            if (g_events == 0)
            {
                Fail("event not delivered");
            }
            else
            {
            if (g_lastForm != 2 || g_lastUnit != (DWORD)(300 + index))
                Fail("event ids");
            if (index == 0 && (g_lastArgs != 2 || g_lastArg0 != 320))
                Fail("size event args");
            if (index == 3 && (g_lastArg0 != 0 || strcmp(g_lastText, "文件") != 0))
                Fail("menu event args");
            if ((index == 17 || index == 18) && g_lastIndex != 1)
                Fail("edit enter event");
            if (index == 19 && (g_lastIndex != 0 || strcmp(g_lastText, "rich") != 0))
                Fail("rich text event");
            if (index == 20 && (g_lastIndex != 0 || g_lastArg0 != 1))
                Fail("check event");
            if (index == 21 && (g_lastIndex != 0 || g_lastArg0 != 1))
                Fail("radio event");
            if (index == 22 && (g_lastIndex != 0 || g_lastArg0 != 1))
                Fail("toggle event");
            if (index == 23 && (g_lastIndex != 9 || g_lastArg0 != 1))
                Fail("combo event");
            if (index == 24 && (g_lastIndex != 0 || g_lastArgs != 1))
                Fail("number event");
            if (index == 25 && (g_lastIndex != 0 || g_lastArgs != 1))
                Fail("slider event");
            if (index == 32 && (g_lastIndex != 0 || g_lastText[0] == 0))
                Fail("calendar event");
            printf("  event ok (index=%d args=%d text=%s)\n", g_lastIndex, g_lastArgs, g_lastText);
            }
        }
    }

    DestroyChildren(parent);
    Pump(50);
    printf("  destroyed\n");
}

static int ArrayCount(void* pv)
{
    LPBYTE p = (LPBYTE)pv;
    return p ? *(INT*)(p + sizeof(INT)) : -1;
}

static const char* ArrayTextAt(void* pv, int i)
{
    LPBYTE p = (LPBYTE)pv;
    if (!p || i < 0 || i >= ArrayCount(p)) return NULL;
    DWORD* ptrs = (DWORD*)(p + sizeof(INT) * 2);
    return ptrs[i] ? (const char*)(UINT_PTR)ptrs[i] : "";
}

static void TestDataFind(PLIB_INFO li, HWND parent)
{
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[39];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    if (!create) return;
    HUNIT h = create(NULL, 0, 0, parent, 39, NULL, 0, 0, 0, 0, 1, 39, NULL, FALSE);
    if (!h) { Fail("data class create"); return; }

    MDATA_INF args[3];
    MDATA_INF ret;
    const char* json = "{\"data\":{\"items\":[{\"name\":\"A\"},{\"name\":\"B\"},{\"name\":\"C\"}]}}";
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 39;
    args[1].m_pText = (LPTSTR)json;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[134](&ret, 2, args);   // 解析JSON
    if (!ret.m_bool) { Fail("data json parse"); return; }

    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 39;
    args[1].m_pText = (LPTSTR)"data.items[*].name";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[308](&ret, 2, args);   // 查找JSON值
    int n = ArrayCount(ret.m_pAryData);
    if (n != 3 || strcmp(ArrayTextAt(ret.m_pAryData, 0), "A") != 0 ||
        strcmp(ArrayTextAt(ret.m_pAryData, 1), "B") != 0 ||
        strcmp(ArrayTextAt(ret.m_pAryData, 2), "C") != 0)
        Fail("data json find array");
    else printf("  JSON find array ok (A,B,C)\n");

    // 空结果
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 39;
    args[1].m_pText = (LPTSTR)"data.items[*].missing";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[308](&ret, 2, args);
    if (ArrayCount(ret.m_pAryData) != 0) Fail("data json empty array");
    else printf("  JSON empty array ok\n");

    const char* xml = "<root><items><item><name>X</name></item><item><name>Y</name></item></items></root>";
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 39;
    args[1].m_pText = (LPTSTR)xml;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[138](&ret, 2, args);   // 解析XML
    if (!ret.m_bool) { Fail("data xml parse"); return; }
    ZeroMemory(args, sizeof(args));
    args[0].m_unit.m_dwFormID = 1;
    args[0].m_unit.m_dwUnitID = 39;
    args[1].m_pText = (LPTSTR)"root/items/item[*]/name";
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[309](&ret, 2, args);   // 查找XML值
    n = ArrayCount(ret.m_pAryData);
    if (n != 2 || strcmp(ArrayTextAt(ret.m_pAryData, 0), "X") != 0 ||
        strcmp(ArrayTextAt(ret.m_pAryData, 1), "Y") != 0)
        Fail("data xml find array");
    else printf("  XML find array ok (X,Y)\n");

    DestroyWindow((HWND)h);
}

static void TestPacketHook(PLIB_INFO li, HWND parent)
{
    PLIB_DATA_TYPE_INFO tp = &li->m_pDataType[55];
    PLIB_DATA_TYPE_INFO tps = &li->m_pDataType[56];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)tp->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_CREATE_UNIT createSend = (PFN_CREATE_UNIT)tps->m_pfnGetInterface(ITF_CREATE_UNIT);
    if (!create || !createSend) return;

    HUNIT r = create(NULL, 0, 0, parent, 960, NULL, 0, 0, 0, 0, 1, 960, NULL, FALSE);
    HUNIT s = createSend(NULL, 0, 0, parent, 961, NULL, 0, 0, 0, 0, 1, 961, NULL, FALSE);
    if (!r || !s) { Fail("packet components create"); return; }

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { Fail("WSAStartup"); return; }

    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKET cli = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    if (srv == INVALID_SOCKET || cli == INVALID_SOCKET ||
        bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0 ||
        listen(srv, 1) != 0)
    {
        Fail("packet socket setup");
    }
    else
    {
        int alen = sizeof(addr);
        getsockname(srv, (sockaddr*)&addr, &alen);
        if (connect(cli, (sockaddr*)&addr, sizeof(addr)) != 0)
        {
            Fail("packet connect");
        }
        else
        {
            SOCKET acc = accept(srv, NULL, NULL);
            const char* msg = "ABC";
            g_packetRewriteOnce = TRUE;
            if (acc == INVALID_SOCKET || send(cli, msg, 3, 0) != 3)
            {
                Fail("packet send");
            }
            else
            {
                char buf[16] = { 0 };
                int n = recv(acc, buf, sizeof(buf), 0);
                if (n != 3 || memcmp(buf, "QQQ", 3) != 0)
                    Fail("packet rewrite");
                else
                    printf("  packet hook send/recv/rewrite ok\n");

                // WSASend/WSARecv 版本
                char wbuf[16] = { 0 };
                WSABUF wb;
                wb.buf = wbuf;
                wb.len = sizeof(wbuf);
                DWORD got = 0, sent = 0, wflags = 0;
                g_packetRewriteOnce = TRUE;
                WSABUF sb;
                sb.buf = (char*)"ABC";
                sb.len = 3;
                int sr = WSASend(cli, &sb, 1, &sent, 0, NULL, NULL);
                int rr = WSARecv(acc, &wb, 1, &got, &wflags, NULL, NULL);
                if (sr != 0 || sent != 3 || rr != 0 || got != 3 ||
                    memcmp(wbuf, "QQQ", 3) != 0)
                    Fail("WSASend/WSARecv rewrite");
                else
                    printf("  packet hook WSASend/WSARecv rewrite ok\n");
            }
            if (acc != INVALID_SOCKET) closesocket(acc);
        }
    }
    closesocket(srv);
    closesocket(cli);
    WSACleanup();
    DestroyWindow((HWND)r);
    DestroyWindow((HWND)s);
    Pump(100);
}

static void SetProxyProp(PLIB_INFO li, HUNIT h, INT index, INT value, const char* text)
{
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[57];
    PFN_NOTIFY_PROPERTY_CHANGED notify =
        (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    if (!notify) return;
    UNIT_PROPERTY_VALUE v;
    ZeroMemory(&v, sizeof(v));
    if (text != NULL) v.m_szText = (LPTSTR)text;
    else v.m_int = value;
    notify(h, index, &v, NULL);
}

struct ProxyTestCtx
{
    SOCKET cli;
    SOCKET srv;
    int result;
};

static DWORD WINAPI ProxyTestWorker(LPVOID param)
{
    ProxyTestCtx* ctx = (ProxyTestCtx*)param;
    sockaddr_in paddr;
    ZeroMemory(&paddr, sizeof(paddr));
    paddr.sin_family = AF_INET;
    paddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    paddr.sin_port = htons(18080);
    if (connect(ctx->cli, (sockaddr*)&paddr, sizeof(paddr)) != 0)
    {
        ctx->result = 1;
        return 0;
    }
    SOCKET acc = accept(ctx->srv, NULL, NULL);
    if (acc == INVALID_SOCKET)
    {
        ctx->result = 2;
        return 0;
    }
    g_packetUnitId = 970;
    g_packetRewriteOnce = TRUE;
    const char* msg = "ABC";
    send(ctx->cli, msg, 3, 0);
    char buf[16] = { 0 };
    int n = recv(acc, buf, sizeof(buf), 0);
    ctx->result = (n == 3 && memcmp(buf, "QQQ", 3) == 0) ? 0 : 3;
    closesocket(acc);
    return 0;
}

static void TestProxy(PLIB_INFO li, HWND parent)
{
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[57];
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    if (!create) return;

    HUNIT h = create(NULL, 0, 0, parent, 970, NULL, 0, 0, 0, 0, 1, 970, NULL, FALSE);
    if (!h) { Fail("proxy create"); return; }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKET cli = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in saddr;
    ZeroMemory(&saddr, sizeof(saddr));
    saddr.sin_family = AF_INET;
    saddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    saddr.sin_port = 0;
    if (srv == INVALID_SOCKET || cli == INVALID_SOCKET ||
        bind(srv, (sockaddr*)&saddr, sizeof(saddr)) != 0 || listen(srv, 1) != 0)
    {
        Fail("proxy target setup");
        return;
    }
    int slen = sizeof(saddr);
    getsockname(srv, (sockaddr*)&saddr, &slen);
    int targetPort = ntohs(saddr.sin_port);

    SetProxyProp(li, h, 1, 18080, NULL);          // 监听端口
    SetProxyProp(li, h, 2, 0, "127.0.0.1");       // 目标主机
    SetProxyProp(li, h, 3, targetPort, NULL);     // 目标端口
    SetProxyProp(li, h, 0, 1, NULL);              // 启用
    Sleep(200);

    ProxyTestCtx ctx;
    ctx.cli = cli;
    ctx.srv = srv;
    ctx.result = -1;
    HANDLE th = CreateThread(NULL, 0, ProxyTestWorker, &ctx, 0, NULL);
    if (th != NULL)
    {
        Pump(4000);
        WaitForSingleObject(th, 1000);
        CloseHandle(th);
    }
    if (ctx.result != 0) Fail("proxy rewrite");
    else printf("  proxy rewrite ok\n");
    closesocket(cli);
    closesocket(srv);
    DestroyWindow((HWND)h);
    WSACleanup();
    Pump(200);
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        printf("usage: fnesim <fne>\n");
        return 2;
    }

    // 原生路径验收：不加载 CLR/WPF，确保没有 Core.dll 也能完整工作。
    SetEnvironmentVariableA("ELWP_NO_WPF", "1");
    // 对话框不弹真实窗口，命令直接返回默认结果。
    SetEnvironmentVariableA("ELWP_TEST_DIALOG", "1");

    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod)
    {
        printf("LoadLibrary failed %lu\n", GetLastError());
        return 3;
    }

    PFN_GET_LIB_INFO fn = (PFN_GET_LIB_INFO)GetProcAddress(mod, "GetNewInf");
    if (!fn)
    {
        printf("GetNewInf missing\n");
        return 4;
    }
    PLIB_INFO li = fn();
    g_lib = li;
    if (!li)
    {
        printf("GetNewInf NULL\n");
        return 5;
    }

    li->m_pfnNotify(NL_SYS_NOTIFY_FUNCTION, (DWORD)(INT_PTR)&StubNotify, 0);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "ELWPSimParent";
    RegisterClassA(&wc);

    HWND parent = CreateWindowExA(0, "ELWPSimParent", "sim", WS_OVERLAPPEDWINDOW,
                                  100, 100, 700, 500, NULL, NULL, NULL, NULL);
    ShowWindow(parent, SW_SHOW);

    TestTimeBase(li);
    TestDataFind(li, parent);
    TestDialogs(li);
    TestContextMenu(li, parent);
    TestNotify(li, parent);
    TestV5Blob(li, parent);
    TestTabPages(li, parent);
    TestPagePersist(li, parent);
    TestCalendar(li, parent);
    TestDateTimestamp(li, parent);
    TestColorPicker(li, parent);
    TestLoading(li, parent);
    TestListBox(li, parent);
    TestListView(li, parent);
    TestTable(li, parent);
    TestBinding(li, parent);
    TestLargeDataSet(li, parent);
    TestWebRedirect(li, parent);

    for (int i = 0; i < li->m_nDataTypeCount; i++)
        TestType(li, i, parent);

    TestPacketHook(li, parent);
    TestProxy(li, parent);

    DestroyWindow(parent);

    if (g_fail == 0)
        printf("PASS\n");
    else
        printf("FAILED (%d)\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
