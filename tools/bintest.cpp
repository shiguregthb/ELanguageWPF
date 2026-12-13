// bintest - 原生 zlib / 字节集批量替换 的端到端测试（不创建 WPF 窗口）
//
// 直接按命令名找到全局命令，再按 .fne 的函数表下标调用——和易语言运行期的
// 调用路径一致，因此能发现“命令表错位”这类问题。
//
// 用法：bintest <fne>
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
    }
    return 0;
}

static LPBYTE MakeBin(const void* data, int size)
{
    LPBYTE p = (LPBYTE)malloc(sizeof(INT) * 2 + (size_t)size);
    if (!p)
        return NULL;
    *(INT*)p = 1;
    *(INT*)(p + sizeof(INT)) = size;
    if (data && size > 0)
        memcpy(p + sizeof(INT) * 2, data, (size_t)size);
    return p;
}

static int BinSize(LPBYTE p) { return p ? *(INT*)(p + sizeof(INT)) : 0; }
static BYTE* BinData(LPBYTE p) { return p ? p + sizeof(INT) * 2 : NULL; }

static int ReadFileBytes(const char* path, BYTE* buf, int cap)
{
    FILE* f = fopen(path, "rb");
    if (f == NULL)
        return -1;
    int n = (int)fread(buf, 1, (size_t)cap, f);
    fclose(f);
    return n;
}

static void MakeTestPath(char* out, size_t cap, int idx)
{
    char dir[MAX_PATH] = { 0 };
    GetTempPathA(MAX_PATH, dir);
    _snprintf_s(out, cap, _TRUNCATE, "%selwp-bintest-%lu-%d.txt",
                dir, (unsigned long)GetCurrentProcessId(), idx);
    DeleteFileA(out);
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

static BOOL Call(PLIB_INFO li, int cmd, MDATA_INF* args, int argc, MDATA_INF* ret)
{
    ZeroMemory(ret, sizeof(*ret));
    if (cmd < 0)
        return FALSE;
    li->m_pCmdsFunc[cmd](ret, argc, args);
    return ret->m_pBin != NULL;
}

static void CheckBin(PLIB_INFO li, int cmd, const char* what,
                     MDATA_INF* ret, const char* expect, int expectLen)
{
    int n = BinSize(ret->m_pBin);
    if (n != expectLen || memcmp(BinData(ret->m_pBin), expect, (size_t)expectLen) != 0)
    {
        char msg[256];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE,
                    "%s (got %d bytes, want %d)", what, n, expectLen);
        Fail(msg);
        PrintLastError(li, FindCmd(li, "LastError"));
    }
    else
    {
        printf("  ok: %s (%d bytes)\n", what, n);
    }
}

int main(int argc, char** argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc < 2)
    {
        printf("usage: bintest <fne>\n");
        return 2;
    }

    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod) { printf("LoadLibrary failed %lu\n", GetLastError()); return 3; }
    typedef PLIB_INFO (WINAPI* PFN_GET)(void);
    PFN_GET fn = (PFN_GET)GetProcAddress(mod, "GetNewInf");
    if (!fn) { printf("GetNewInf missing\n"); return 4; }
    PLIB_INFO li = fn();
    if (!li) { printf("GetNewInf NULL\n"); return 5; }
    li->m_pfnNotify(NL_SYS_NOTIFY_FUNCTION, (DWORD)(INT_PTR)&StubNotify, 0);

    int cmdCompress   = FindCmd(li, "ZlibCompress");
    int cmdUncompress = FindCmd(li, "ZlibUncompress");
    int cmdBatch      = FindCmd(li, "BinaryReplaceBatch");
    int cmdSplitBytes = FindCmd(li, "SplitConfigBytes");
    int cmdWriteFile  = FindCmd(li, "WriteFileBytes");
    int cmdLastError  = FindCmd(li, "LastError");
    int cmdLastMatch  = FindCmd(li, "LastMatchCount");
    if (cmdCompress < 0 || cmdUncompress < 0 || cmdBatch < 0 ||
        cmdSplitBytes < 0 || cmdWriteFile < 0 ||
        cmdLastError < 0 || cmdLastMatch < 0)
    {
        printf("global command lookup failed: compress=%d uncompress=%d batch=%d split=%d write=%d\n",
               cmdCompress, cmdUncompress, cmdBatch, cmdSplitBytes, cmdWriteFile);
        return 6;
    }

    printf("library build=%d commands=%d\n", li->m_nBuildNumber, li->m_nCmdCount);

    // ---- 1. zlib 往返 ----
    const int n = 1024 * 1024;
    BYTE* raw = (BYTE*)malloc(n);
    for (int i = 0; i < n; i++)
        raw[i] = (BYTE)(((i * 31) ^ (i >> 7)) & 0xFF);

    MDATA_INF args[22];
    MDATA_INF ret;
    ZeroMemory(args, sizeof(args));
    args[0].m_pBin = MakeBin(raw, n);
    if (!Call(li, cmdCompress, args, 1, &ret))
    {
        Fail("zlib compress");
        PrintLastError(li, cmdLastError);
    }
    else
    {
        LPBYTE compressed = ret.m_pBin;
        printf("  zlib compress: %d -> %d bytes\n", n, BinSize(compressed));

        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = compressed;
        if (!Call(li, cmdUncompress, args, 1, &ret))
        {
            Fail("zlib uncompress");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            int backLen = BinSize(ret.m_pBin);
            if (backLen != n || memcmp(BinData(ret.m_pBin), raw, n) != 0)
                Fail("zlib roundtrip");
            else
                printf("  ok: zlib roundtrip (%d bytes)\n", backLen);
            free(ret.m_pBin);
        }

        // 7 字节自定义头 + zlib
        LPBYTE prefixed = (LPBYTE)malloc(sizeof(INT) * 2 + 7 + BinSize(compressed));
        *(INT*)prefixed = 1;
        *(INT*)(prefixed + 4) = 7 + BinSize(compressed);
        BYTE head[7] = { 0x00, 0x00, 0x16, 0xC1, 0xED, 0x00, 0x1A };
        memcpy(prefixed + 8, head, 7);
        memcpy(prefixed + 8 + 7, BinData(compressed), (size_t)BinSize(compressed));

        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = prefixed;
        if (!Call(li, cmdUncompress, args, 1, &ret))
        {
            Fail("zlib uncompress with 7-byte prefix");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            int backLen = BinSize(ret.m_pBin);
            if (backLen != n || memcmp(BinData(ret.m_pBin), raw, n) != 0)
                Fail("zlib prefix roundtrip");
            else
                printf("  ok: zlib 7-byte prefix (%d bytes)\n", backLen);
            free(ret.m_pBin);
        }
        free(prefixed);
        free(compressed);
    }
    free(raw);

    // ---- 1b. gzip / 裸 deflate ----
    {
        static const BYTE gz[] =
        {
            0x1F, 0x8B, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x0A,
            0xCB, 0x48, 0xCD, 0xC9, 0xC9, 0x07, 0x00,
            0x86, 0xA6, 0x10, 0x36, 0x05, 0x00, 0x00, 0x00
        };
        static const BYTE rawDef[] = { 0xCB, 0x48, 0xCD, 0xC9, 0xC9, 0x07, 0x00 };

        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = MakeBin(gz, (int)sizeof(gz));
        if (!Call(li, cmdUncompress, args, 1, &ret))
        {
            Fail("gzip uncompress");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            CheckBin(li, cmdLastError, "gzip uncompress", &ret, "hello", 5);
            free(ret.m_pBin);
        }
        free(args[0].m_pBin);

        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = MakeBin(rawDef, (int)sizeof(rawDef));
        if (!Call(li, cmdUncompress, args, 1, &ret))
        {
            Fail("raw deflate uncompress");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            CheckBin(li, cmdLastError, "raw deflate uncompress", &ret, "hello", 5);
            free(ret.m_pBin);
        }
        free(args[0].m_pBin);
    }

    // ---- 2. 批量替换：字面量 ----
    {
        const char* src = "name=\"aaa\" type=\"bbb\" path=\"aaa/bbb/ccc.png\"";
        const char* exp = "name=\"xxx\" type=\"bbb\" path=\"D:/local/ccc.png\"";
        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = MakeBin(src, (int)strlen(src));
        args[1].m_pBin = MakeBin("name=\"aaa\"", 10);
        args[2].m_pBin = MakeBin("name=\"xxx\"", 10);
        args[3].m_pBin = MakeBin("aaa/bbb/ccc.png", 15);
        args[4].m_pBin = MakeBin("D:/local/ccc.png", 16);
        if (!Call(li, cmdBatch, args, 22, &ret))
        {
            Fail("batch literal replace");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            CheckBin(li, cmdLastError, "batch literal replace", &ret, exp, (int)strlen(exp));
            free(ret.m_pBin);
        }
        for (int i = 0; i < 5; i++)
            free(args[i].m_pBin);
    }

    // ---- 3. 批量替换：通配符 + 捕获 ----
    {
        const char* src = "name=\"aaa\" type=\"bbb\"";
        const char* exp = "name=\"[aaa]\" type=\"[bbb]\"";
        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = MakeBin(src, (int)strlen(src));
        args[1].m_pBin = MakeBin("name=\"*\"", 8);
        args[2].m_pBin = MakeBin("name=\"[$1]\"", 11);
        args[3].m_pBin = MakeBin("type=\"*\"", 8);
        args[4].m_pBin = MakeBin("type=\"[$1]\"", 11);
        if (!Call(li, cmdBatch, args, 22, &ret))
        {
            Fail("batch wildcard replace");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            CheckBin(li, cmdLastError, "batch wildcard replace", &ret, exp, (int)strlen(exp));
            free(ret.m_pBin);
        }
        for (int i = 0; i < 5; i++)
            free(args[i].m_pBin);
    }

    // ---- 3b. UTF-8 中文：纯字节替换，不经过文本编码 ----
    {
        // 中文/战士 的 UTF-8 字节，故意不用源码里的 GBK 常量
        const char* src = "name=\"\xE4\xB8\xAD\xE6\x96\x87\" type=\"\xE6\x88\x98\xE5\xA3\xAB\"";
        const char* exp = "name=\"[\xE4\xB8\xAD\xE6\x96\x87]\" type=\"\xE6\x88\x98\xE5\xA3\xAB\"";
        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = MakeBin(src, (int)strlen(src));
        args[1].m_pBin = MakeBin("name=\"*\"", 8);
        args[2].m_pBin = MakeBin("name=\"[\xE4\xB8\xAD\xE6\x96\x87]\"", 15);
        if (!Call(li, cmdBatch, args, 22, &ret))
        {
            Fail("batch utf8 replace");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            CheckBin(li, cmdLastError, "batch utf8 replace", &ret, exp, (int)strlen(exp));
            free(ret.m_pBin);
        }
        for (int i = 0; i < 3; i++)
            free(args[i].m_pBin);
    }

    // ---- 4. 路径捕获 ----
    {
        const char* src = "url=aaa/bbb/ccc.png;";
        const char* exp = "url=local/aaa/ccc.png;";
        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = MakeBin(src, (int)strlen(src));
        args[1].m_pBin = MakeBin("url=*/bbb/*.png", 15);
        args[2].m_pBin = MakeBin("url=local/$1/$2.png", 19);
        if (!Call(li, cmdBatch, args, 22, &ret))
        {
            Fail("batch path capture");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            CheckBin(li, cmdLastError, "batch path capture", &ret, exp, (int)strlen(exp));
            free(ret.m_pBin);
        }
        for (int i = 0; i < 3; i++)
            free(args[i].m_pBin);
    }

    // ---- 5. 无匹配：原样返回，次数 0 ----
    {
        const char* src = "abc";
        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = MakeBin(src, (int)strlen(src));
        args[1].m_pBin = MakeBin("zzz", 3);
        args[2].m_pBin = MakeBin("y", 1);
        if (!Call(li, cmdBatch, args, 22, &ret))
        {
            Fail("batch no-match");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            CheckBin(li, cmdLastError, "batch no-match original", &ret, src, (int)strlen(src));
            MDATA_INF cnt;
            ZeroMemory(&cnt, sizeof(cnt));
            li->m_pCmdsFunc[cmdLastMatch](&cnt, 0, NULL);
            if (cnt.m_int != 0)
                Fail("batch no-match count");
            free(ret.m_pBin);
        }
        for (int i = 0; i < 3; i++)
            free(args[i].m_pBin);
    }

    // ---- 6. 拆段字节：去 4 字节段头 + 5 字节段间标记 ----
    {
        static const BYTE src[] =
        {
            0x0B, 0x81, 0xC8, 0x35,
            '<', 'a', '>',
            0x0B, 1, 2, 3, 4, '<', 'b', '>'
        };
        const char* exp = "<a>\r\n<b>";
        ZeroMemory(args, sizeof(args));
        args[0].m_pBin = MakeBin(src, (int)sizeof(src));
        if (!Call(li, cmdSplitBytes, args, 1, &ret))
        {
            Fail("split config bytes");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            CheckBin(li, cmdLastError, "split config bytes", &ret, exp, (int)strlen(exp));
            free(ret.m_pBin);
        }
        free(args[0].m_pBin);
    }

    // ---- 7. 写到文件：自动补 UTF-8 BOM / 原样 / 转 GBK ----
    {
        char path[MAX_PATH] = { 0 };

        const char* utf8 = "\xE4\xB8\xAD\xE6\x96\x87";   // 中文
        const int utf8Len = 6;
        const char* gbk = "\xD6\xD0\xCE\xC4";            // 中文 GBK
        const int gbkLen = 4;
        BYTE buf[64];

        // 模式 1：自动补 BOM
        MakeTestPath(path, sizeof(path), 1);
        ZeroMemory(args, sizeof(args));
        args[0].m_pText = path;
        args[1].m_pBin = MakeBin(utf8, utf8Len);
        args[2].m_int = 1;
        ZeroMemory(&ret, sizeof(ret));
        li->m_pCmdsFunc[cmdWriteFile](&ret, 3, args);
        if (ret.m_int != 1 || ret.m_dtDataType != SDT_INT)
        {
            Fail("write utf8 auto");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            int n = ReadFileBytes(path, buf, sizeof(buf));
            if (n != 9 || buf[0] != 0xEF || buf[1] != 0xBB || buf[2] != 0xBF ||
                memcmp(buf + 3, utf8, (size_t)utf8Len) != 0)
                Fail("write utf8 auto content");
            else
                printf("  ok: write utf8 auto (BOM + 6 bytes)\n");
        }
        free(args[1].m_pBin);
        DeleteFileA(path);

        // 模式 0：原样
        MakeTestPath(path, sizeof(path), 0);
        ZeroMemory(args, sizeof(args));
        args[0].m_pText = path;
        args[1].m_pBin = MakeBin(utf8, utf8Len);
        args[2].m_int = 0;
        ZeroMemory(&ret, sizeof(ret));
        li->m_pCmdsFunc[cmdWriteFile](&ret, 3, args);
        if (ret.m_int != 1)
        {
            Fail("write utf8 raw");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            int n = ReadFileBytes(path, buf, sizeof(buf));
            if (n != utf8Len || memcmp(buf, utf8, (size_t)utf8Len) != 0)
                Fail("write utf8 raw content");
            else
                printf("  ok: write utf8 raw (no BOM)\n");
        }
        free(args[1].m_pBin);
        DeleteFileA(path);

        // 模式 4：UTF-8 -> GBK
        MakeTestPath(path, sizeof(path), 4);
        ZeroMemory(args, sizeof(args));
        args[0].m_pText = path;
        args[1].m_pBin = MakeBin(utf8, utf8Len);
        args[2].m_int = 4;
        ZeroMemory(&ret, sizeof(ret));
        li->m_pCmdsFunc[cmdWriteFile](&ret, 3, args);
        if (ret.m_int != 1)
        {
            Fail("write utf8 to gbk");
            PrintLastError(li, cmdLastError);
        }
        else
        {
            int n = ReadFileBytes(path, buf, sizeof(buf));
            if (n != gbkLen || memcmp(buf, gbk, (size_t)gbkLen) != 0)
                Fail("write utf8 to gbk content");
            else
                printf("  ok: write utf8 -> gbk\n");
        }
        free(args[1].m_pBin);
        DeleteFileA(path);

        // 模式 1：原始 config（4 字节段头 + 段间标记 + UTF-8 中文）自动识别并补 BOM
        {
            static const BYTE mixed[] =
            {
                0x0B, 0x81, 0xC8, 0x35,
                '<', 'a', '>',
                0x0B, 1, 2, 3, 4, '<',
                0xE4, 0xB8, 0xAD, 0xE6, 0x96, 0x87,
                '>'
            };
            MakeTestPath(path, sizeof(path), 3);
            ZeroMemory(args, sizeof(args));
            args[0].m_pText = path;
            args[1].m_pBin = MakeBin(mixed, (int)sizeof(mixed));
            args[2].m_int = 1;
            ZeroMemory(&ret, sizeof(ret));
            li->m_pCmdsFunc[cmdWriteFile](&ret, 3, args);
            if (ret.m_int != 1)
            {
                Fail("write mixed auto bom");
                PrintLastError(li, cmdLastError);
            }
            else
            {
                int n = ReadFileBytes(path, buf, sizeof(buf));
                if (n != (int)sizeof(mixed) + 3 ||
                    buf[0] != 0xEF || buf[1] != 0xBB || buf[2] != 0xBF ||
                    memcmp(buf + 3, mixed, sizeof(mixed)) != 0)
                    Fail("write mixed auto bom content");
                else
                    printf("  ok: write mixed auto BOM\n");
            }
            free(args[1].m_pBin);
            DeleteFileA(path);
        }

        // 模式 2：原始 config（4 字节段头 + 段间标记 + UTF-8 中文）强制补 BOM
        MakeTestPath(path, sizeof(path), 2);
        {
            static const BYTE mixed[] =
            {
                0x0B, 0x81, 0xC8, 0x35,
                '<', 'a', '>',
                0x0B, 1, 2, 3, 4, '<',
                0xE4, 0xB8, 0xAD, 0xE6, 0x96, 0x87,
                '>'
            };
            ZeroMemory(args, sizeof(args));
            args[0].m_pText = path;
            args[1].m_pBin = MakeBin(mixed, (int)sizeof(mixed));
            args[2].m_int = 2;
            ZeroMemory(&ret, sizeof(ret));
            li->m_pCmdsFunc[cmdWriteFile](&ret, 3, args);
            if (ret.m_int != 1)
            {
                Fail("write mixed force bom");
                PrintLastError(li, cmdLastError);
            }
            else
            {
                int n = ReadFileBytes(path, buf, sizeof(buf));
                if (n != (int)sizeof(mixed) + 3 ||
                    buf[0] != 0xEF || buf[1] != 0xBB || buf[2] != 0xBF ||
                    memcmp(buf + 3, mixed, sizeof(mixed)) != 0)
                    Fail("write mixed force bom content");
                else
                    printf("  ok: write mixed force BOM\n");
            }
            free(args[1].m_pBin);
        }

        DeleteFileA(path);
    }

    if (g_fail == 0)
        printf("PASS\n");
    else
        printf("FAILED (%d)\n", g_fail);

    FreeLibrary(mod);
    return g_fail == 0 ? 0 : 1;
}
