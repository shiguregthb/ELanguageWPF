// fnesim - 不依赖易语言 IDE 的组件协议模拟测试
//
// 模拟易语言运行时对支持库的调用序列：
//   GetNewInf -> 装通知函数 -> ITF_CREATE_UNIT（设计期/运行期）
//   -> ITF_NOTIFY_PROPERTY_CHANGED / ITF_GET_PROPERTY_DATA 全属性往返
//   -> ITF_GET_ALL_PROPERTY_DATA -> 用保存的数据重建
//   -> 成员命令 -> 事件 -> 销毁
#include <windows.h>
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

static MapEntry g_map[MAX_UNITS];
static int      g_mapCount = 0;
static int      g_events = 0;
static int      g_fail = 0;
static DWORD    g_lastForm = 0, g_lastUnit = 0;
static int      g_lastIndex = -1;
static int      g_lastArgs = 0;
static int      g_lastArg0 = 0;

static void Fail(const char* what)
{
    printf("  [FAIL] %s\n", what);
    g_fail++;
}

static INT WINAPI StubNotify(INT nMsg, DWORD p1, DWORD p2)
{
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
        g_lastArg0 = ev->m_nArgCount > 0 ? ev->m_arg[0].m_inf.m_int : 0;
        return 1;
    }

    case NRS_RUNTIME_ERR:
        printf("  runtime error: %s\n", (const char*)(INT_PTR)p1);
        return 1;

    case NAS_CREATE_CWND_OBJECT_FROM_HWND:
        return (INT)p1;   // 测试环境用 HWND 冒充 CWnd*
    case NAS_DELETE_CWND_OBJECT:
        return 1;
    }
    return 0;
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

static void TestType(PLIB_INFO li, int index, HWND parent)
{
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[index];
    char name[128] = { 0 };
    WideCharToMultiByte(CP_UTF8, 0, L"", 0, name, 0, NULL, NULL); // no-op
    lstrcpynA(name, t->m_szEgName, sizeof(name));

    printf("== type[%d] %s ==\n", index, name);

    PFN_CREATE_UNIT           create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    PFN_NOTIFY_PROPERTY_CHANGED notify = (PFN_NOTIFY_PROPERTY_CHANGED)t->m_pfnGetInterface(ITF_NOTIFY_PROPERTY_CHANGED);
    PFN_GET_PROPERTY_DATA     get = (PFN_GET_PROPERTY_DATA)t->m_pfnGetInterface(ITF_GET_PROPERTY_DATA);
    PFN_GET_ALL_PROPERTY_DATA getAll = (PFN_GET_ALL_PROPERTY_DATA)t->m_pfnGetInterface(ITF_GET_ALL_PROPERTY_DATA);

    if (!create || !notify || !get || !getAll) { Fail("interface missing"); return; }

    // ---- 设计期 ----
    HUNIT h = create(NULL, 0, 0, parent, 100 + index, NULL, 10, 10, 300, 120,
                     1, 100 + index, NULL, TRUE);
    if (!h) { Fail("design create"); return; }
    printf("  design create ok\n");

    g_map[g_mapCount].formId = 1;
    g_map[g_mapCount].unitId = 100 + index;
    g_map[g_mapCount].hUnit = h;
    g_mapCount++;

    // 固定 8 个属性由易语言系统处理，回调只收到自定义属性的 0 基索引
    int customCount = 0;
    for (int i = FIXED_WIN_UNIT_PROPERTY_COUNT; i < t->m_nPropertyCount; i++)
    {
        INT idx = i - FIXED_WIN_UNIT_PROPERTY_COUNT;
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
            continue; // 指针属性不做往返
        default:
            v.m_int = 42;
            break;
        }

        // 返回值语义：是否需要重建组件。本库必须始终返回 FALSE。
        if (notify(h, idx, &v, NULL) != FALSE) { Fail("notify asked for recreate"); continue; }
        if (!get(h, idx, &r)) { Fail("get property"); continue; }

        BOOL same = FALSE;
        switch (t->m_pPropertyBegin[i].m_shtType)
        {
        case UD_TEXT:
        case UD_PICK_TEXT:
        case UD_EDIT_PICK_TEXT:
            same = r.m_szText && strcmp(r.m_szText, text) == 0;
            break;
        case UD_BOOL:
            same = r.m_bool == TRUE;
            break;
        case UD_COLOR:
        case UD_COLOR_TRANS:
        case UD_COLOR_BACK:
            same = r.m_clr == RGB(10, 20, 30);
            break;
        default:
            same = r.m_int == 42;
            break;
        }
        if (!same) Fail(t->m_pPropertyBegin[i].m_szEgName ? t->m_pPropertyBegin[i].m_szEgName : "property roundtrip");
    }
    printf("  property roundtrip done (%d custom props)\n", customCount);

    // 全量属性数据 + 用该数据重建
    HGLOBAL blob = getAll(h);
    SIZE_T blobSize = blob ? GlobalSize(blob) : 0;
    if (!blob || blobSize == 0) Fail("get all property data");
    else
    {
        LPBYTE data = (LPBYTE)GlobalLock(blob);
        DWORD magic = data ? *(DWORD*)data : 0;
        if (magic != 0x50574C45) Fail("blob magic");

        HUNIT h2 = create(data, (INT)blobSize, 0, parent, 200 + index, NULL,
                          10, 10, 200, 80, 1, 200 + index, NULL, TRUE);
        GlobalUnlock(blob);
        if (!h2) Fail("create from saved blob");
        GlobalFree(blob);
    }

    // 非法/过短属性块：必须回退默认值而不是崩溃
    {
        BYTE junk[16] = { 0 };
        HUNIT h3 = create(junk, (INT)sizeof(junk), 0, parent, 250 + index, NULL,
                          10, 10, 120, 40, 1, 250 + index, NULL, TRUE);
        if (!h3) Fail("create with junk blob");
    }

    // 成员命令：取句柄（参数 [0] 为 MUNIT）
    if (t->m_nCmdCount > 0)
    {
        MDATA_INF args[2];
        ZeroMemory(args, sizeof(args));
        args[0].m_unit.m_dwFormID = 1;
        args[0].m_unit.m_dwUnitID = 100 + index;

        MDATA_INF ret;
        ZeroMemory(&ret, sizeof(ret));
        li->m_pCmdsFunc[t->m_pnCmdsIndex[0]](&ret, 0, args);
        if (ret.m_int == 0) Fail("member command returns handle");
    }

    DestroyChildren(parent);

    // ---- 运行期 ----
    HUNIT hr = create(NULL, 0, 0, parent, 300 + index, NULL, 10, 10, 200, 60,
                      2, 300 + index, NULL, FALSE);
    if (!hr) { Fail("runtime create"); return; }
    printf("  runtime create ok\n");

    Pump(800);

    int children = CountChildren(parent);
    if (children < 1) Fail("no child window");
    else printf("  child windows: %d\n", children);

    // 触发组件事件：按钮/容器 -> 单击，窗口 -> 尺寸改变
    HWND unitWnd = GetWindow(parent, GW_CHILD);
    if (unitWnd)
    {
        g_events = 0;
        if (index == 0)
            SendMessageA(unitWnd, WM_SIZE, 0, MAKELPARAM(320, 200));
        else
            SendMessageA(unitWnd, WM_APP + 1, 0, 0);

        if (g_events == 0) Fail("event not delivered");
        else
        {
            if (g_lastForm != 2 || g_lastUnit != (DWORD)(300 + index)) Fail("event ids");
            if (index == 0 && g_lastArgs != 2) Fail("size event args");
            printf("  event ok (index=%d args=%d)\n", g_lastIndex, g_lastArgs);
        }
    }

    DestroyChildren(parent);
    printf("  destroyed\n");
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        printf("usage: fnesim <fne>\n");
        return 2;
    }

    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod) { printf("LoadLibrary failed %lu\n", GetLastError()); return 3; }

    PFN_GET_LIB_INFO fn = (PFN_GET_LIB_INFO)GetProcAddress(mod, "GetNewInf");
    if (!fn) { printf("GetNewInf missing\n"); return 4; }

    PLIB_INFO li = fn();
    if (!li) { printf("GetNewInf NULL\n"); return 5; }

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

    for (int i = 0; i < li->m_nDataTypeCount; i++)
        TestType(li, i, parent);

    DestroyWindow(parent);

    if (g_fail == 0) printf("PASS\n"); else printf("FAILED (%d)\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
