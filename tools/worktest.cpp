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

static long FileSizeOf(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fclose(f);
    return n;
}

static int FindCmd(PLIB_INFO li, const char* eg)
{
    for (int i = 0; i < li->m_nCmdCount; i++)
    {
        const char* e = li->m_pBeginCmdInfo[i].m_szEgName;
        if (e != NULL && strcmp(e, eg) == 0)
            return i;
    }
    return -1;
}

static void PrintLastError(PLIB_INFO li, int cmd)
{
    if (cmd < 0) return;
    MDATA_INF ret;
    ZeroMemory(&ret, sizeof(ret));
    li->m_pCmdsFunc[cmd](&ret, 0, NULL);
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

    int cmdZlibCompress  = FindCmd(li, "ZlibCompress");
    int cmdZlibUncompress= FindCmd(li, "ZlibUncompress");
    int cmdRegexReplace  = FindCmd(li, "RegexReplace");
    int cmdLastError     = FindCmd(li, "LastError");
    int cmdLastMatch     = FindCmd(li, "LastMatchCount");
    if (cmdZlibCompress < 0 || cmdZlibUncompress < 0 ||
        cmdRegexReplace < 0 || cmdLastError < 0 || cmdLastMatch < 0)
    {
        printf("global command lookup failed\n");
        return 6;
    }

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

    // 可选：验证 WPF_网页访问Ex 的方法/请求体/Cookie/UA；只有设置环境变量才跑。
    char fetchUrl[1024] = { 0 };
    GetEnvironmentVariableA("ELWP_WEBTEST_URL", fetchUrl, sizeof(fetchUrl));
    if (fetchUrl[0] != 0)
    {
        int cmdFetch = FindCmd(li, "WebFetchEx");
        if (cmdFetch < 0) Fail("WebFetchEx lookup");
        else
        {
            MDATA_INF fa[7];
            MDATA_INF fr;
            ZeroMemory(fa, sizeof(fa));
            ZeroMemory(&fr, sizeof(fr));
            fa[0].m_pText = fetchUrl;
            fa[1].m_pText = (LPTSTR)"POST";
            fa[2].m_pText = (LPTSTR)"X-Test: yes\r\nContent-Type: application/json";
            fa[3].m_pText = (LPTSTR)"{\"a\":1}";
            fa[4].m_pText = (LPTSTR)"sid=abc";
            fa[5].m_pText = (LPTSTR)"MyUA/1.0";
            fa[6].m_int = 5000;
            li->m_pCmdsFunc[cmdFetch](&fr, 7, fa);
            if (!fr.m_pBin)
                Fail("WebFetchEx response");
            else
            {
                int n2 = BinSize(fr.m_pBin);
                char* txt = (char*)malloc(n2 + 1);
                if (txt)
                {
                    memcpy(txt, BinData(fr.m_pBin), n2);
                    txt[n2] = 0;
                    printf("  webfetch response: %s\n", txt);
                    free(txt);
                }
            }
        }
    }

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
    li->m_pCmdsFunc[cmdZlibCompress](&ret, 1, args);
    DWORD t1 = GetTickCount();
    LPBYTE compressed = ret.m_pBin;
    if (!compressed)
    {
        Fail("zlib compress");
        PrintLastError(li, cmdLastError);
    }
    else
    {
        printf("  compress %d -> %d bytes (%lu ms)\n", n, BinSize(compressed), (unsigned long)(t1 - t0));
        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = compressed;
        ZeroMemory(&ret, sizeof(ret));
        t0 = GetTickCount();
        li->m_pCmdsFunc[cmdZlibUncompress](&ret, 1, args);
        t1 = GetTickCount();
        LPBYTE back = ret.m_pBin;
        if (!back) { Fail("zlib uncompress"); PrintLastError(li, cmdLastError); }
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
    li->m_pCmdsFunc[cmdRegexReplace](&ret, 3, args);
    t1 = GetTickCount();
    if (!ret.m_pText) { Fail("regex replace"); PrintLastError(li, cmdLastError); }
    else
    {
        int outLen = (int)strlen(ret.m_pText);
        ZeroMemory(&ret, sizeof(ret));
        li->m_pCmdsFunc[cmdLastMatch](&ret, 0, NULL);
        printf("  regex %d -> %d bytes, matches=%d (%lu ms)\n", textLen, outLen, ret.m_int, (unsigned long)(t1 - t0));
        if (ret.m_int <= 0)
            Fail("regex match count");
    }

    // ---- E03 绘图板：创建 / 置画笔 / 清空 / 撤销 / 重做 / 保存 PNG ----
    {
        int cmdDrawHandle = FindCmd(li, "DrawHandle");
        int cmdDrawSetPen = FindCmd(li, "DrawSetPen");
        int cmdDrawClear  = FindCmd(li, "DrawClear");
        int cmdDrawUndo   = FindCmd(li, "DrawUndo");
        int cmdDrawRedo   = FindCmd(li, "DrawRedo");
        int cmdDrawSave   = FindCmd(li, "DrawSaveImage");
        int cmdDrawText   = FindCmd(li, "DrawText");
        int cmdDrawTextBin= FindCmd(li, "DrawTextBytes");
        int cmdDrawImage  = FindCmd(li, "DrawImageBytes");
        if (cmdDrawHandle < 0 || cmdDrawSetPen < 0 || cmdDrawClear < 0 ||
            cmdDrawUndo < 0 || cmdDrawRedo < 0 || cmdDrawSave < 0 ||
            cmdDrawText < 0 || cmdDrawTextBin < 0 || cmdDrawImage < 0)
        {
            Fail("draw command lookup");
        }
        else
        {
            PLIB_DATA_TYPE_INFO td = &li->m_pDataType[49];
            PFN_CREATE_UNIT cd = (PFN_CREATE_UNIT)td->m_pfnGetInterface(ITF_CREATE_UNIT);
            HUNIT hd = cd ? cd(NULL, 0, 0, parent, 980, NULL,
                               10, 10, 320, 200, 1, 980, NULL, FALSE) : NULL;
            if (!hd)
            {
                Fail("draw create");
            }
            else
            {
                Pump(900);

                MDATA_INF da[7];
                MDATA_INF dr;
                ZeroMemory(da, sizeof(da));
                da[0].m_unit.m_dwFormID = 1;
                da[0].m_unit.m_dwUnitID = 980;

                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawHandle](&dr, 1, da);
                if (dr.m_int != (INT)(INT_PTR)hd)
                    Fail("draw handle");
                else
                    printf("  draw handle ok\n");

                ZeroMemory(da, sizeof(da));
                da[0].m_unit.m_dwFormID = 1;
                da[0].m_unit.m_dwUnitID = 980;
                da[1].m_int = RGB(200, 40, 40);
                da[2].m_int = 5;
                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawSetPen](&dr, 3, da);

                ZeroMemory(da, sizeof(da));
                da[0].m_unit.m_dwFormID = 1;
                da[0].m_unit.m_dwUnitID = 980;
                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawClear](&dr, 1, da);
                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawUndo](&dr, 1, da);
                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawRedo](&dr, 1, da);
                Pump(200);

                // 先保存空白画板，后面比较“加了文本/图片”的 PNG 是否变大
                char blankPng[MAX_PATH] = { 0 };
                GetTempPathA(MAX_PATH, blankPng);
                _snprintf_s(blankPng + strlen(blankPng), MAX_PATH - strlen(blankPng), _TRUNCATE,
                            "elwp-draw-blank-%lu.png", (unsigned long)GetCurrentProcessId());
                DeleteFileA(blankPng);
                ZeroMemory(da, sizeof(da));
                da[0].m_unit.m_dwFormID = 1;
                da[0].m_unit.m_dwUnitID = 980;
                da[1].m_pText = blankPng;
                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawSave](&dr, 2, da);
                Pump(400);
                long blankSize = FileSizeOf(blankPng);

                // 绘制文本（当前编码）
                ZeroMemory(da, sizeof(da));
                da[0].m_unit.m_dwFormID = 1;
                da[0].m_unit.m_dwUnitID = 980;
                da[1].m_pText = (LPTSTR)"Hello 绘图板";
                da[2].m_int = 10;
                da[3].m_int = 10;
                da[4].m_pText = (LPTSTR)"Microsoft YaHei";
                da[5].m_int = 18;
                da[6].m_int = RGB(0, 90, 200);
                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawText](&dr, 7, da);
                if (dr.m_int != 1) { Fail("draw text"); PrintLastError(li, cmdLastError); }

                // 绘制 UTF-8 文本字节（中文）
                ZeroMemory(da, sizeof(da));
                da[0].m_unit.m_dwFormID = 1;
                da[0].m_unit.m_dwUnitID = 980;
                da[1].m_pBin = MakeBin((const BYTE*)"\xE4\xB8\xAD\xE6\x96\x87", 6);
                da[2].m_int = 10;
                da[3].m_int = 40;
                da[4].m_pText = (LPTSTR)"Microsoft YaHei";
                da[5].m_int = 18;
                da[6].m_int = -1;
                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawTextBin](&dr, 7, da);
                if (dr.m_int != 1) { Fail("draw text bytes"); PrintLastError(li, cmdLastError); }
                if (da[1].m_pBin) free(da[1].m_pBin);

                // 绘制图标 BMP 字节（测试图片解码 + 坐标）
                {
                    FILE* fi = fopen("native\\res\\icon_draw.bmp", "rb");
                    if (fi)
                    {
                        fseek(fi, 0, SEEK_END);
                        long sz = ftell(fi);
                        fseek(fi, 0, SEEK_SET);
                        BYTE* img = (BYTE*)malloc((size_t)sz);
                        if (img && fread(img, 1, (size_t)sz, fi) == (size_t)sz)
                        {
                            ZeroMemory(da, sizeof(da));
                            da[0].m_unit.m_dwFormID = 1;
                            da[0].m_unit.m_dwUnitID = 980;
                            da[1].m_pBin = MakeBin(img, (int)sz);
                            da[2].m_int = 100;
                            da[3].m_int = 10;
                            da[4].m_int = 48;
                            da[5].m_int = 48;
                            da[6].m_int = 1;
                            ZeroMemory(&dr, sizeof(dr));
                            li->m_pCmdsFunc[cmdDrawImage](&dr, 7, da);
                            if (dr.m_int != 1) { Fail("draw image bytes"); PrintLastError(li, cmdLastError); }
                            if (da[1].m_pBin) free(da[1].m_pBin);
                        }
                        free(img);
                        fclose(fi);
                    }
                }
                Pump(400);

                char png[MAX_PATH] = { 0 };
                GetTempPathA(MAX_PATH, png);
                _snprintf_s(png + strlen(png), MAX_PATH - strlen(png), _TRUNCATE,
                            "elwp-draw-%lu.png", (unsigned long)GetCurrentProcessId());
                DeleteFileA(png);
                ZeroMemory(da, sizeof(da));
                da[0].m_unit.m_dwFormID = 1;
                da[0].m_unit.m_dwUnitID = 980;
                da[1].m_pText = png;
                ZeroMemory(&dr, sizeof(dr));
                li->m_pCmdsFunc[cmdDrawSave](&dr, 2, da);
                Pump(500);

                FILE* fp = fopen(png, "rb");
                BYTE sig[8] = { 0 };
                int n = fp ? (int)fread(sig, 1, 8, fp) : 0;
                if (fp) fclose(fp);
                long fullSize = FileSizeOf(png);
                if (n != 8 || sig[0] != 0x89 || sig[1] != 'P' || sig[2] != 'N' || sig[3] != 'G')
                    Fail("draw save png");
                else if (blankSize <= 0 || fullSize <= blankSize)
                    Fail("draw content not rendered");
                else
                    printf("  draw save png ok (blank=%ld, full=%ld)\n", blankSize, fullSize);
                DeleteFileA(png);
                DeleteFileA(blankPng);

                DestroyWindow((HWND)hd);
                Pump(200);
                printf("  draw commands ok\n");
            }
        }
    }

    // ---- E05 图表：创建 / 置数据 / 加数据点 / 清空 / 保存 PNG ----
    {
        int cmdChartHandle = FindCmd(li, "ChartHandle");
        int cmdChartSet    = FindCmd(li, "ChartSetData");
        int cmdChartAdd    = FindCmd(li, "ChartAddPoint");
        int cmdChartClear  = FindCmd(li, "ChartClear");
        int cmdChartSave   = FindCmd(li, "ChartSaveImage");
        if (cmdChartHandle < 0 || cmdChartSet < 0 || cmdChartAdd < 0 ||
            cmdChartClear < 0 || cmdChartSave < 0)
        {
            Fail("chart command lookup");
        }
        else
        {
            PLIB_DATA_TYPE_INFO tc = &li->m_pDataType[50];
            PFN_CREATE_UNIT cc = (PFN_CREATE_UNIT)tc->m_pfnGetInterface(ITF_CREATE_UNIT);
            HUNIT hc = cc ? cc(NULL, 0, 0, parent, 981, NULL,
                               10, 10, 360, 240, 1, 981, NULL, FALSE) : NULL;
            if (!hc)
            {
                Fail("chart create");
            }
            else
            {
                Pump(4000);

                MDATA_INF ca[3];
                MDATA_INF cr;
                ZeroMemory(ca, sizeof(ca));
                ca[0].m_unit.m_dwFormID = 1;
                ca[0].m_unit.m_dwUnitID = 981;
                ZeroMemory(&cr, sizeof(cr));
                li->m_pCmdsFunc[cmdChartHandle](&cr, 1, ca);
                if (cr.m_int != (INT)(INT_PTR)hc)
                    Fail("chart handle");

                char png[MAX_PATH] = { 0 };
                GetTempPathA(MAX_PATH, png);
                _snprintf_s(png + strlen(png), MAX_PATH - strlen(png), _TRUNCATE,
                            "elwp-chart-%lu.png", (unsigned long)GetCurrentProcessId());
                DeleteFileA(png);

                ZeroMemory(ca, sizeof(ca));
                ca[0].m_unit.m_dwFormID = 1;
                ca[0].m_unit.m_dwUnitID = 981;
                ZeroMemory(&cr, sizeof(cr));
                li->m_pCmdsFunc[cmdChartClear](&cr, 1, ca);
                if (cr.m_int != 1) { printf("  chart clear ret=%d\n", cr.m_int); Fail("chart clear"); }
                ZeroMemory(ca, sizeof(ca));
                ca[0].m_unit.m_dwFormID = 1;
                ca[0].m_unit.m_dwUnitID = 981;
                ca[1].m_pText = png;
                ZeroMemory(&cr, sizeof(cr));
                li->m_pCmdsFunc[cmdChartSave](&cr, 2, ca);
                Pump(900);
                long blank = FileSizeOf(png);

                ZeroMemory(ca, sizeof(ca));
                ca[0].m_unit.m_dwFormID = 1;
                ca[0].m_unit.m_dwUnitID = 981;
                ca[1].m_pText = (LPTSTR)"A,10\nB,20\nC,15";
                ZeroMemory(&cr, sizeof(cr));
                li->m_pCmdsFunc[cmdChartSet](&cr, 2, ca);

                ZeroMemory(ca, sizeof(ca));
                ca[0].m_unit.m_dwFormID = 1;
                ca[0].m_unit.m_dwUnitID = 981;
                ca[1].m_pText = (LPTSTR)"D";
                ca[2].m_double = 30.0;
                ZeroMemory(&cr, sizeof(cr));
                li->m_pCmdsFunc[cmdChartAdd](&cr, 3, ca);
                if (cr.m_int != 1) Fail("chart add point");
                Pump(350);

                ZeroMemory(ca, sizeof(ca));
                ca[0].m_unit.m_dwFormID = 1;
                ca[0].m_unit.m_dwUnitID = 981;
                ca[1].m_pText = png;
                ZeroMemory(&cr, sizeof(cr));
                li->m_pCmdsFunc[cmdChartSave](&cr, 2, ca);
                Pump(500);

                long full = FileSizeOf(png);
                FILE* fp = fopen(png, "rb");
                BYTE sig[8] = { 0 };
                int n = fp ? (int)fread(sig, 1, 8, fp) : 0;
                if (fp) fclose(fp);
                if (n != 8 || sig[0] != 0x89 || sig[1] != 'P' || sig[2] != 'N' || sig[3] != 'G')
                    Fail("chart save png");
                else if (blank <= 0 || full <= blank)
                {
                    printf("  chart png sizes: blank=%ld full=%ld\n", blank, full);
                    Fail("chart content not rendered");
                }
                else
                    printf("  chart save png ok (blank=%ld, full=%ld)\n", blank, full);
                DeleteFileA(png);

                DestroyWindow((HWND)hc);
                Pump(200);
                printf("  chart commands ok\n");
            }
        }
    }

    // ---- E06 动画：创建目标按钮/控制器、置目标、开始/暂停/继续/停止 ----
    {
        int cmdAnimTarget = FindCmd(li, "AnimSetTarget");
        int cmdAnimStart  = FindCmd(li, "AnimStart");
        int cmdAnimPause  = FindCmd(li, "AnimPause");
        int cmdAnimResume = FindCmd(li, "AnimResume");
        int cmdAnimStop   = FindCmd(li, "AnimStop");
        if (cmdAnimTarget < 0 || cmdAnimStart < 0 || cmdAnimPause < 0 ||
            cmdAnimResume < 0 || cmdAnimStop < 0)
        {
            Fail("anim command lookup");
        }
        else
        {
            PLIB_DATA_TYPE_INFO tb = &li->m_pDataType[2];
            PFN_CREATE_UNIT cb = (PFN_CREATE_UNIT)tb->m_pfnGetInterface(ITF_CREATE_UNIT);
            HUNIT hbtn = cb ? cb(NULL, 0, 0, parent, 982, NULL,
                                 10, 10, 120, 40, 1, 982, NULL, FALSE) : NULL;

            PLIB_DATA_TYPE_INFO ta = &li->m_pDataType[51];
            PFN_CREATE_UNIT ca = (PFN_CREATE_UNIT)ta->m_pfnGetInterface(ITF_CREATE_UNIT);
            HUNIT hanim = ca ? ca(NULL, 0, 0, parent, 983, NULL,
                                  10, 60, 160, 40, 1, 983, NULL, FALSE) : NULL;

            if (!hbtn || !hanim)
            {
                Fail("anim create");
            }
            else
            {
                Pump(2500);

                MDATA_INF aa[2];
                MDATA_INF ar;

                ZeroMemory(aa, sizeof(aa));
                aa[0].m_unit.m_dwFormID = 1;
                aa[0].m_unit.m_dwUnitID = 983;
                aa[1].m_int = (INT)(INT_PTR)hbtn;
                ZeroMemory(&ar, sizeof(ar));
                li->m_pCmdsFunc[cmdAnimTarget](&ar, 2, aa);

                ZeroMemory(&ar, sizeof(ar));
                li->m_pCmdsFunc[cmdAnimStart](&ar, 1, aa);
                Pump(80);
                ZeroMemory(&ar, sizeof(ar));
                li->m_pCmdsFunc[cmdAnimPause](&ar, 1, aa);
                Pump(80);
                ZeroMemory(&ar, sizeof(ar));
                li->m_pCmdsFunc[cmdAnimResume](&ar, 1, aa);
                Pump(400);
                ZeroMemory(&ar, sizeof(ar));
                li->m_pCmdsFunc[cmdAnimStop](&ar, 1, aa);
                Pump(100);
                printf("  anim commands ok\n");

                DestroyWindow((HWND)hanim);
                DestroyWindow((HWND)hbtn);
                Pump(200);
            }
        }
    }

    // ---- E07 变换：创建目标按钮/控制器、置目标、应用/重置 ----
    {
        int cmdTransHandle = FindCmd(li, "TransHandle");
        int cmdTransApply  = FindCmd(li, "TransApply");
        int cmdTransReset  = FindCmd(li, "TransReset");
        int cmdTransTarget = FindCmd(li, "TransSetTarget");
        if (cmdTransHandle < 0 || cmdTransApply < 0 || cmdTransReset < 0 || cmdTransTarget < 0)
        {
            Fail("transform command lookup");
        }
        else
        {
            PLIB_DATA_TYPE_INFO tb = &li->m_pDataType[2];
            PFN_CREATE_UNIT cb = (PFN_CREATE_UNIT)tb->m_pfnGetInterface(ITF_CREATE_UNIT);
            HUNIT hbtn = cb ? cb(NULL, 0, 0, parent, 984, NULL,
                                 160, 80, 120, 40, 1, 984, NULL, FALSE) : NULL;

            PLIB_DATA_TYPE_INFO tt = &li->m_pDataType[52];
            PFN_CREATE_UNIT ct = (PFN_CREATE_UNIT)tt->m_pfnGetInterface(ITF_CREATE_UNIT);
            HUNIT htrans = ct ? ct(NULL, 0, 0, parent, 985, NULL,
                                   10, 130, 160, 40, 1, 985, NULL, FALSE) : NULL;

            if (!hbtn || !htrans)
            {
                Fail("transform create");
            }
            else
            {
                Pump(2500);

                MDATA_INF ta[2];
                MDATA_INF tr;

                ZeroMemory(ta, sizeof(ta));
                ta[0].m_unit.m_dwFormID = 1;
                ta[0].m_unit.m_dwUnitID = 985;
                ZeroMemory(&tr, sizeof(tr));
                li->m_pCmdsFunc[cmdTransHandle](&tr, 1, ta);
                if (tr.m_int != (INT)(INT_PTR)htrans)
                    Fail("transform handle");

                ZeroMemory(ta, sizeof(ta));
                ta[0].m_unit.m_dwFormID = 1;
                ta[0].m_unit.m_dwUnitID = 985;
                ta[1].m_int = (INT)(INT_PTR)hbtn;
                ZeroMemory(&tr, sizeof(tr));
                li->m_pCmdsFunc[cmdTransTarget](&tr, 2, ta);

                ZeroMemory(&tr, sizeof(tr));
                li->m_pCmdsFunc[cmdTransApply](&tr, 1, ta);
                Pump(150);
                ZeroMemory(&tr, sizeof(tr));
                li->m_pCmdsFunc[cmdTransReset](&tr, 1, ta);
                Pump(150);
                printf("  transform commands ok\n");

                DestroyWindow((HWND)htrans);
                DestroyWindow((HWND)hbtn);
                Pump(200);
            }
        }
    }

    // ---- E08 Flash 浏览器：创建 + 内存替换规则 ----
    {
        int cmdFlashAdd = FindCmd(li, "FlashAddReplace");
        int cmdFlashClear = FindCmd(li, "FlashClearReplace");
        int cmdFlashLoad = FindCmd(li, "FlashLoad");
        int cmdFlashPlay = FindCmd(li, "FlashPlay");
        int cmdFlashPause = FindCmd(li, "FlashPause");
        int cmdFlashStop = FindCmd(li, "FlashStop");
        int cmdFlashGet  = FindCmd(li, "FlashGetResource");
        int cmdFlashFind = FindCmd(li, "FlashFindResource");
        int cmdFlashReplace = FindCmd(li, "FlashReplaceResource");
        int cmdFlashNumber = FindCmd(li, "FlashReplaceNumber");
        int cmdFlashFindAll = FindCmd(li, "FlashFindResourceAll");
        int cmdFlashReplaceAt = FindCmd(li, "FlashReplaceResourceAt");
        if (cmdFlashAdd < 0 || cmdFlashClear < 0 || cmdFlashLoad < 0 ||
            cmdFlashPlay < 0 || cmdFlashPause < 0 || cmdFlashStop < 0 ||
            cmdFlashGet < 0 || cmdFlashFind < 0 || cmdFlashReplace < 0 || cmdFlashNumber < 0 ||
            cmdFlashFindAll < 0 || cmdFlashReplaceAt < 0)
        {
            Fail("flash command lookup");
        }
        else
        {
            PLIB_DATA_TYPE_INFO tf = &li->m_pDataType[53];
            PFN_CREATE_UNIT cf = (PFN_CREATE_UNIT)tf->m_pfnGetInterface(ITF_CREATE_UNIT);
            HUNIT hf = cf ? cf(NULL, 0, 0, parent, 986, NULL,
                               10, 180, 320, 240, 1, 986, NULL, FALSE) : NULL;
            if (!hf)
            {
                Fail("flash create");
            }
            else
            {
                Pump(2500);
                MDATA_INF fa[5];
                MDATA_INF fr;
                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"*test.swf";
                fa[2].m_pBin = MakeBin((const BYTE*)"ABCABC", 6);
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashAdd](&fr, 3, fa);
                if (fa[2].m_pBin) free(fa[2].m_pBin);
                Pump(250);

                // 读取同一 URL 的内存替换内容（同步 BinWork op 6）
                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"https://example.com/test.swf";
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashGet](&fr, 2, fa);
                if (!fr.m_pBin || BinSize(fr.m_pBin) != 6 ||
                    memcmp(BinData(fr.m_pBin), "ABCABC", 6) != 0)
                    Fail("flash get resource");
                else
                    printf("  flash get resource ok\n");

                // 查找偏移
                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"https://example.com/test.swf";
                fa[2].m_pBin = MakeBin((const BYTE*)"ABC", 3);
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashFind](&fr, 3, fa);
                if (fr.m_int != 0) { printf("  flash find=%d\n", fr.m_int); Fail("flash find resource"); }
                if (fa[2].m_pBin) free(fa[2].m_pBin);

                // 查找 → 替换全部
                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"https://example.com/test.swf";
                fa[2].m_pBin = MakeBin((const BYTE*)"ABC", 3);
                fa[3].m_pBin = MakeBin((const BYTE*)"XYZ", 3);
                fa[4].m_bool = TRUE;
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashReplace](&fr, 5, fa);
                if (fr.m_int != 2) { printf("  flash replace=%d\n", fr.m_int); Fail("flash replace resource"); }
                if (fa[2].m_pBin) free(fa[2].m_pBin);
                if (fa[3].m_pBin) free(fa[3].m_pBin);
                Pump(350);

                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"https://example.com/test.swf";
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashGet](&fr, 2, fa);
                if (!fr.m_pBin || BinSize(fr.m_pBin) != 6 ||
                    memcmp(BinData(fr.m_pBin), "XYZXYZ", 6) != 0)
                    Fail("flash replace then get");
                else
                    printf("  flash find/replace ok\n");

                // 多匹配偏移 + 按偏移替换（长度不同）
                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"https://example.com/test.swf";
                fa[2].m_pBin = MakeBin((const BYTE*)"XYZ", 3);
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashFindAll](&fr, 3, fa);
                if (!fr.m_pText || strcmp(fr.m_pText, "0,3") != 0)
                {
                    printf("  flash findall=[%s]\n", fr.m_pText ? fr.m_pText : "(null)");
                    Fail("flash find all");
                }
                if (fa[2].m_pBin) free(fa[2].m_pBin);

                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"https://example.com/test.swf";
                fa[2].m_int = 3;
                fa[3].m_int = 3;
                fa[4].m_pBin = MakeBin((const BYTE*)"QQ", 2);
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashReplaceAt](&fr, 5, fa);
                if (fr.m_int != 1) Fail("flash replace at");
                if (fa[4].m_pBin) free(fa[4].m_pBin);
                Pump(300);

                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"https://example.com/test.swf";
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashGet](&fr, 2, fa);
                if (!fr.m_pBin || BinSize(fr.m_pBin) != 5 ||
                    memcmp(BinData(fr.m_pBin), "XYZQQ", 5) != 0)
                    Fail("flash replace at then get");
                else printf("  flash findall/replace-at ok\n");

                // 数值替换（int32 LE：123 -> 456）
                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"*num.bin";
                BYTE nums[8] = { 0x7B,0,0,0, 0x7B,0,0,0 };
                fa[2].m_pBin = MakeBin(nums, 8);
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashAdd](&fr, 3, fa);
                if (fa[2].m_pBin) free(fa[2].m_pBin);
                Pump(250);

                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"https://example.com/num.bin";
                fa[2].m_double = 123;
                fa[3].m_double = 456;
                fa[4].m_int = 0;
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashNumber](&fr, 5, fa);
                if (fr.m_int != 2) { printf("  flash number=%d\n", fr.m_int); Fail("flash replace number"); }
                else printf("  flash number replace ok\n");

                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashClear](&fr, 1, fa);

                // 加载一个最小合法 SWF（Ruffle 路径）；测试环境 WebView2 可能不可用，
                // 失败会记录日志，但不应崩溃。
                ZeroMemory(fa, sizeof(fa));
                fa[0].m_unit.m_dwFormID = 1;
                fa[0].m_unit.m_dwUnitID = 986;
                fa[1].m_pText = (LPTSTR)"build\\test.swf";
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashLoad](&fr, 2, fa);
                Pump(4000);

                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashPlay](&fr, 1, fa);
                Pump(100);
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashPause](&fr, 1, fa);
                Pump(100);
                ZeroMemory(&fr, sizeof(fr));
                li->m_pCmdsFunc[cmdFlashStop](&fr, 1, fa);
                Pump(100);
                printf("  flash commands ok\n");

                DestroyWindow((HWND)hf);
                Pump(200);
            }
        }
    }

    // ---- E09 WPF_Flash：纯 ActiveX 组件，重复创建/销毁 ----
    {
        PLIB_DATA_TYPE_INFO tp = &li->m_pDataType[54];
        PFN_CREATE_UNIT cp = (PFN_CREATE_UNIT)tp->m_pfnGetInterface(ITF_CREATE_UNIT);
        int cmdFlashDestroy = FindCmd(li, "FlashDestroy");
        int cmdFlashCreate = FindCmd(li, "FlashCreate");
        if (!cp || cmdFlashDestroy < 0 || cmdFlashCreate < 0)
        {
            Fail("flash player interface");
        }
        else
        {
            for (int i = 0; i < 2; i++)
            {
                HUNIT hp = cp(NULL, 0, 0, parent, 988 + i, NULL,
                              10, 10, 240, 180, 1, 988 + i, NULL, FALSE);
                if (!hp) { Fail("flash player create"); break; }
                Pump(900);

                MDATA_INF pa[2];
                MDATA_INF pr;
                ZeroMemory(pa, sizeof(pa));
                pa[0].m_unit.m_dwFormID = 1;
                pa[0].m_unit.m_dwUnitID = 988 + i;
                ZeroMemory(&pr, sizeof(pr));
                li->m_pCmdsFunc[cmdFlashDestroy](&pr, 1, pa);
                Pump(250);
                ZeroMemory(&pr, sizeof(pr));
                li->m_pCmdsFunc[cmdFlashCreate](&pr, 1, pa);
                Pump(500);

                DestroyWindow((HWND)hp);
                Pump(250);
            }
            printf("  flash player create/destroy ok\n");
        }
    }

    if (g_fail == 0)
    {
        printf("PASS\n");
        ExitProcess(0);
    }
    printf("FAILED (%d)\n", g_fail);
    ExitProcess(1);
}
