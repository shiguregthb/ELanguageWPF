// smoke - 最小运行时冒烟：加载 .fne、创建一个按钮、确认子窗口存在、销毁
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "lib2.h"

static INT WINAPI StubNotify(INT nMsg, DWORD p1, DWORD p2)
{
    (void)p2;
    switch (nMsg)
    {
    case NRS_MALLOC: return (INT)(INT_PTR)malloc((size_t)p1);
    case NRS_MFREE: free((void*)(INT_PTR)p1); return 1;
    case NAS_CREATE_CWND_OBJECT_FROM_HWND: return (INT)p1;
    case NAS_DELETE_CWND_OBJECT: return 1;
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        printf("usage: smoke <fne>\n");
        return 2;
    }
    SetEnvironmentVariableA("ELWP_NO_WPF", "1");

    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod)
    {
        printf("LoadLibrary failed %lu\n", GetLastError());
        return 3;
    }
    PFN_GET_LIB_INFO fn = (PFN_GET_LIB_INFO)GetProcAddress(mod, "GetNewInf");
    if (!fn) return 4;
    PLIB_INFO li = fn();
    if (!li) return 5;
    li->m_pfnNotify(NL_SYS_NOTIFY_FUNCTION, (DWORD)(INT_PTR)&StubNotify, 0);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "ELWPSmokeHost";
    RegisterClassA(&wc);
    HWND host = CreateWindowExA(0, "ELWPSmokeHost", "smoke", WS_OVERLAPPEDWINDOW,
                                100, 100, 400, 300, NULL, NULL, NULL, NULL);
    if (!host)
    {
        printf("host window failed\n");
        return 6;
    }

    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[2];   // WPF按钮
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    HUNIT u = create(NULL, 0, 0, host, 101, NULL, 10, 10, 120, 40, 1, 101, NULL, FALSE);
    if (!u)
    {
        printf("create failed\n");
        DestroyWindow(host);
        return 7;
    }

    HWND child = GetWindow(host, GW_CHILD);
    if (!child)
    {
        printf("no child window\n");
        DestroyWindow(host);
        return 8;
    }

    printf("smoke ok hwnd=%p unit=%p\n", (void*)child, (void*)u);
    DestroyWindow(child);
    DestroyWindow(host);
    FreeLibrary(mod);
    return 0;
}
