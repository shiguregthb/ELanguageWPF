// demo - 用普通 Win32 窗口演示三个 WPF 组件，不依赖易语言 IDE
//
// 用途：先确认 WPF 渲染、属性、事件这一侧单独是好的，
//       再把问题范围缩小到“易语言集成”上。
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "lib2.h"

static HWND g_parent = NULL;
static int  g_clicks = 0;

static INT WINAPI DemoNotify(INT nMsg, DWORD p1, DWORD p2)
{
    switch (nMsg)
    {
    case NRS_MALLOC:
        return (INT)(INT_PTR)malloc((size_t)p1);
    case NRS_MFREE:
        free((void*)(INT_PTR)p1);
        return 1;
    case NRS_EVENT_NOTIFY2:
        g_clicks++;
        printf("event: index=%d args=%d\n",
               ((PEVENT_NOTIFY2)(INT_PTR)p1)->m_nEventIndex,
               ((PEVENT_NOTIFY2)(INT_PTR)p1)->m_nArgCount);
        return 1;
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

int main(int argc, char** argv)
{
    if (argc < 2) { printf("usage: demo <fne>\n"); return 2; }

    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod) { printf("LoadLibrary failed %lu\n", GetLastError()); return 3; }

    PFN_GET_LIB_INFO fn = (PFN_GET_LIB_INFO)GetProcAddress(mod, "GetNewInf");
    PLIB_INFO li = fn ? fn() : NULL;
    if (!li) { printf("GetNewInf failed\n"); return 4; }

    li->m_pfnNotify(NL_SYS_NOTIFY_FUNCTION, (DWORD)(INT_PTR)&DemoNotify, 0);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "ELWPDemoHost";
    RegisterClassA(&wc);

    g_parent = CreateWindowExA(0, "ELWPDemoHost", "ELanguageWPF Demo", WS_OVERLAPPEDWINDOW,
                               100, 100, 940, 660, NULL, NULL, NULL, NULL);
    ShowWindow(g_parent, SW_SHOW);

    struct Item { int type; int x, y, cx, cy; };
    const Item items[] =
    {
        { 0,  20,  20, 880, 360 },   // WPF窗口
        { 1,  20, 400, 420, 200 },   // WPF容器
        { 2, 480, 430, 200,  56 },   // WPF按钮
    };

    for (int i = 0; i < 3; i++)
    {
        PLIB_DATA_TYPE_INFO t = &li->m_pDataType[items[i].type];
        PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
        if (!create) { printf("no ITF_CREATE_UNIT for type %d\n", items[i].type); continue; }
        HUNIT h = create(NULL, 0, 0, g_parent, 100 + i, NULL,
                         items[i].x, items[i].y, items[i].cx, items[i].cy,
                         1, 100 + i, NULL, FALSE);
        printf("create type=%d unit=%p\n", items[i].type, (void*)h);
    }

    printf("showing for 8 seconds...\n");
    Pump(8000);

    DestroyWindow(g_parent);
    printf("clicks=%d done\n", g_clicks);
    return 0;
}
