// smoke - 运行时冒烟测试：创建按钮组件，检查 WPF 子窗口是否真的出现
#include <windows.h>
#include <stdio.h>
#include "lib2.h"

static int countChildren(HWND parent)
{
    int n = 0;
    EnumChildWindows(parent, [](HWND, LPARAM p) -> BOOL
    {
        (*(int*)p)++;
        return TRUE;
    }, (LPARAM)&n);
    return n;
}

int main(int argc, char** argv)
{
    if (argc < 2) { printf("usage: smoke <fne>\n"); return 2; }

    HMODULE h = LoadLibraryA(argv[1]);
    if (!h) { printf("LoadLibrary failed %lu\n", GetLastError()); return 3; }

    PFN_GET_LIB_INFO fn = (PFN_GET_LIB_INFO)GetProcAddress(h, "GetNewInf");
    if (!fn) { printf("GetNewInf missing\n"); return 4; }

    PLIB_INFO li = fn();
    PLIB_DATA_TYPE_INFO t = &li->m_pDataType[2]; // 按钮
    PFN_CREATE_UNIT create = (PFN_CREATE_UNIT)t->m_pfnGetInterface(ITF_CREATE_UNIT);
    if (!create) { printf("ITF_CREATE_UNIT missing\n"); return 5; }

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "ELWPSmokeParent";
    RegisterClassA(&wc);

    HWND parent = CreateWindowExA(0, "ELWPSmokeParent", "smoke", WS_OVERLAPPEDWINDOW,
                                  100, 100, 600, 400, NULL, NULL, NULL, NULL);
    ShowWindow(parent, SW_SHOW);

    HUNIT unit = create(NULL, 0, 0, parent, 100, NULL,
                        20, 20, 200, 48, 1, 1, NULL, FALSE);
    printf("unit=%p\n", (void*)unit);

    for (int i = 0; i < 100; i++)
    {
        MSG msg;
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        Sleep(20);
    }

    printf("children=%d\n", countChildren(parent));

    DestroyWindow(parent);
    return 0;
}
