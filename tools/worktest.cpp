// worktest - zlib/正则 的端到端测试（需要 WPF 桥）
//
// 不设置 ELWP_NO_WPF，先创建一个运行期 WPF窗口 把托管桥拉起来，
// 再通过 .fne 的全局命令做压缩往返 + 正则替换，验证指针直传与桥接同步。
// 用法：worktest <fne> [MB]
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lib2.h"

static int g_fail = 0;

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

static LPBYTE MakeBin(const BYTE* data, int size)
{
    LPBYTE p = (LPBYTE)malloc(sizeof(INT) * 2 + size);
    if (!p)
        return NULL;
    *(INT*)p = 1;
    *(INT*)(p + sizeof(INT)) = size;
    if (data && size > 0)
        memcpy(p + sizeof(INT) * 2, data, size);
    return p;
}

static int BinSize(LPBYTE p) { return p ? *(INT*)(p + sizeof(INT)) : 0; }
static BYTE* BinData(LPBYTE p) { return p ? p + sizeof(INT) * 2 : NULL; }

enum { CMD_ZLIB_COMPRESS = 237, CMD_ZLIB_UNCOMPRESS = 238, CMD_REGEX_REPLACE = 239, CMD_LAST_ERROR = 240, CMD_LAST_MATCH = 241 };

static void PrintLastError(PLIB_INFO li)
{
    MDATA_INF ret;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[CMD_LAST_ERROR](&ret, 0, NULL);
    printf("  last error: %s\n", ret.m_pText ? ret.m_pText : "(none)");
}

int main(int argc, char** argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc < 2)
    {
        printf("usage: worktest <fne> [MB]\n");
        return 2;
    }
    int mb = argc > 2 ? atoi(argv[2]) : 1;
    if (mb <= 0) mb = 1;

    SetEnvironmentVariableA("ELWP_TEST_DIALOG", "1");

    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod) { printf("LoadLibrary failed %lu\n", GetLastError()); return 3; }
    typedef PLIB_INFO (WINAPI* PFN_GET)(void);
    PFN_GET fn = (PFN_GET)GetProcAddress(mod, "GetNewInf");
    if (!fn) { printf("GetNewInf missing\n"); return 4; }
    PLIB_INFO li = fn();
    if (!li) { printf("GetNewInf NULL\n"); return 5; }
    li->m_pfnNotify(NL_SYS_NOTIFY_FUNCTION, (DWORD)(INT_PTR)&StubNotify, 0);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "ELWPWorkTest";
    RegisterClassA(&wc);
    HWND parent = CreateWindowExA(0, "ELWPWorkTest", "worktest", WS_OVERLAPPEDWINDOW,
                                  100, 100, 700, 500, NULL, NULL, NULL, NULL);
    ShowWindow(parent, SW_SHOW);

    PLIB_DATA_TYPE_INFO tw = &li->m_pDataType[0];
    PFN_CREATE_UNIT cw = (PFN_CREATE_UNIT)tw->m_pfnGetInterface(ITF_CREATE_UNIT);
    HUNIT hw = cw ? cw(NULL, 0, 0, parent, 970, NULL, 10, 10, 420, 260, 1, 970, NULL, FALSE) : NULL;
    if (!hw) { Fail("window create"); return 1; }
    Pump(2500);

    // ---- zlib 往返 ----
    const int n = mb * 1024 * 1024;
    printf("  zlib: building %d MB input\n", mb);
    BYTE* raw = (BYTE*)malloc(n);
    if (!raw) { Fail("malloc"); return 1; }
    for (int i = 0; i < n; i++)
        raw[i] = (BYTE)(((i * 31) ^ (i >> 7)) & 0xFF);
    LPBYTE input = MakeBin(raw, n);
    if (!input) { Fail("bin malloc"); return 1; }

    MDATA_INF args[4];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_pBin = input;
    ZeroMemory(&ret, sizeof(ret));
    DWORD t0 = GetTickCount();
    li->m_pCmdsFunc[CMD_ZLIB_COMPRESS](&ret, 1, args);
    DWORD t1 = GetTickCount();
    LPBYTE compressed = ret.m_pBin;
    if (!compressed)
    {
        Fail("zlib compress");
        PrintLastError(li);
    }
    else
    {
        printf("  compress %d -> %d bytes (%lu ms)\n", n, BinSize(compressed), (unsigned long)(t1 - t0));
        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = compressed;
        ZeroMemory(&ret, sizeof(ret));
        t0 = GetTickCount();
        li->m_pCmdsFunc[CMD_ZLIB_UNCOMPRESS](&ret, 1, args);
        t1 = GetTickCount();
        LPBYTE back = ret.m_pBin;
        if (!back) { Fail("zlib uncompress"); PrintLastError(li); }
        else
        {
            if (BinSize(back) != n || memcmp(BinData(back), raw, n) != 0)
                Fail("zlib roundtrip data");
            else
                printf("  uncompress %d bytes ok (%lu ms)\n", BinSize(back), (unsigned long)(t1 - t0));
        }
    }

    // ---- 正则替换 ----
    const int textLen = mb * 1024 * 1024;
    printf("  regex: building %d MB text\n", mb);
    char* text = (char*)malloc(textLen + 1);
    if (!text) { Fail("text malloc"); return 1; }
    for (int i = 0; i < textLen; i++)
        text[i] = (char)('a' + (i % 26));
    text[textLen] = 0;

    ZeroMemory(args, sizeof(args));
    args[0].m_pText = text;
    args[1].m_pText = (LPTSTR)"a+";
    args[2].m_pText = (LPTSTR)"X";
    ZeroMemory(&ret, sizeof(ret));
    t0 = GetTickCount();
    li->m_pCmdsFunc[CMD_REGEX_REPLACE](&ret, 3, args);
    t1 = GetTickCount();
    if (!ret.m_pText) { Fail("regex replace"); PrintLastError(li); }
    else
    {
        int outLen = (int)strlen(ret.m_pText);
        ZeroMemory(&ret, sizeof(ret));
        li->m_pCmdsFunc[CMD_LAST_MATCH](&ret, 0, NULL);
        printf("  regex %d -> %d bytes, matches=%d (%lu ms)\n", textLen, outLen, ret.m_int, (unsigned long)(t1 - t0));
        if (ret.m_int <= 0)
            Fail("regex match count");
    }

    if (g_fail == 0)
    {
        printf("PASS\n");
        ExitProcess(0);
    }
    printf("FAILED (%d)\n", g_fail);
    ExitProcess(1);
}
