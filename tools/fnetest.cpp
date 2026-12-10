// fnetest - 校验 .fne 的 GetNewInf 元数据（不创建窗口）
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "lib2.h"

static int g_fail = 0;

static const char* GbkToUtf8(const char* gbk, char* out, size_t cap)
{
    out[0] = 0;
    if (gbk == NULL) return out;
    int wlen = MultiByteToWideChar(936, 0, gbk, -1, NULL, 0);
    if (wlen <= 0) return out;
    WCHAR* w = (WCHAR*)malloc(sizeof(WCHAR) * wlen);
    if (!w) return out;
    MultiByteToWideChar(936, 0, gbk, -1, w, wlen);
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out, (int)cap, NULL, NULL);
    free(w);
    return out;
}

static void Expect(BOOL ok, const char* what)
{
    if (!ok)
    {
        printf("  [FAIL] %s\n", what);
        g_fail++;
    }
}

int main(int argc, char** argv)
{
    SetConsoleOutputCP(CP_UTF8);
    if (argc < 2)
    {
        printf("usage: fnetest <fne>\n");
        return 2;
    }

    HMODULE mod = LoadLibraryA(argv[1]);
    if (!mod)
    {
        printf("LoadLibrary failed: %lu\n", GetLastError());
        return 3;
    }

    PFN_GET_LIB_INFO fn = (PFN_GET_LIB_INFO)GetProcAddress(mod, "GetNewInf");
    if (!fn)
    {
        printf("GetNewInf missing\n");
        return 4;
    }
    PLIB_INFO li = fn();
    if (!li)
    {
        printf("GetNewInf returned NULL\n");
        return 5;
    }

    char name[256], eg[256], ex[512];
    GbkToUtf8(li->m_szName, name, sizeof(name));
    printf("library: %s  build=%d  format=%lu\n", name, li->m_nBuildNumber, li->m_dwLibFormatVer);

    Expect(li->m_dwLibFormatVer == LIB_FORMAT_VER, "format version");
    Expect(li->m_nMajorVersion > 0, "major version");
    Expect(li->m_nDataTypeCount == 49, "49 data types");
    Expect(li->m_pDataType != NULL, "data type table");
    Expect(li->m_nCmdCount == 250, "250 commands");
    Expect(li->m_pCmdsFunc != NULL, "command functions");
    Expect(li->m_pfnNotify != NULL, "notify function");

    static const int kPropCount[49] = { 41, 24, 39, 35, 26, 25, 22, 25, 22, 22, 22, 31, 43, 32, 22, 28, 41, 43, 40, 41, 41, 42, 42, 42, 43, 44, 49, 34, 42, 40, 23, 28, 28, 28, 29, 42, 52, 52, 42, 8, 20, 10, 34, 38, 12, 37, 22, 27, 23 };
    static const int kEventCount[49] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 1, 1, 1, 1, 2, 1, 1, 1, 2, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 0, 1, 2, 3, 1, 1, 4, 5 };
    static const int kCmdCount[49] = { 2, 1, 2, 3, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 6, 6, 12, 2, 2, 2, 13, 4, 4, 4, 5, 4, 4, 1, 5, 4, 5, 4, 10, 21, 29, 11, 14, 12, 10, 5, 6, 7, 3, 5, 14, 19 };
    static const unsigned kIcon[49] = { 1001, 1002, 1003, 1004, 1005, 1006, 1007, 1008, 1009, 1010, 1011, 1012, 1013, 1014, 1015, 1016, 1017, 1018, 1019, 1020, 1021, 1022, 1023, 1024, 1025, 1026, 1027, 1028, 1029, 1030, 1031, 1032, 1033, 1034, 1035, 1036, 1037, 1038, 1039, 1040, 1041, 1042, 1043, 1044, 1045, 1046, 1047, 1048, 1049 };

    for (int i = 0; i < li->m_nDataTypeCount; i++)
    {
        PLIB_DATA_TYPE_INFO t = &li->m_pDataType[i];
        GbkToUtf8(t->m_szName, name, sizeof(name));
        GbkToUtf8(t->m_szEgName, eg, sizeof(eg));
        GbkToUtf8(t->m_szExplain, ex, sizeof(ex));
        printf("type[%d]: %s (%s) props=%d events=%d cmds=%d bitmap=%lu\n",
               i, name, eg, t->m_nPropertyCount, t->m_nEventCount, t->m_nCmdCount,
               (unsigned long)t->m_dwUnitBmpID);

        Expect((t->m_dwState & LDT_WIN_UNIT) != 0, "LDT_WIN_UNIT");
        Expect(t->m_nPropertyCount == kPropCount[i], "property count");
        Expect(t->m_nEventCount == kEventCount[i], "event count");
        Expect(t->m_nCmdCount == kCmdCount[i], "command count");
        Expect(t->m_pfnGetInterface != NULL, "interface entry");
        Expect(t->m_dwUnitBmpID == kIcon[i], "icon id");

        if (t->m_dwUnitBmpID)
        {
            HRSRC r = FindResourceA(mod, MAKEINTRESOURCEA(t->m_dwUnitBmpID), RT_BITMAP);
            Expect(r != NULL, "icon resource exists");
        }

        for (int p = 0; p < t->m_nPropertyCount; p++)
        {
            Expect(t->m_pPropertyBegin[p].m_szName != NULL, "property name");
            Expect(t->m_pPropertyBegin[p].m_szEgName != NULL, "property eg name");
        }

        for (int e = 0; e < t->m_nEventCount; e++)
        {
            Expect(t->m_pEventBegin[e].m_szName != NULL, "event name");
            Expect((t->m_pEventBegin[e].m_dwState & EV_IS_VER2) != 0, "event v2 flag");
        }

        for (int c = 0; c < t->m_nCmdCount; c++)
        {
            INT idx = t->m_pnCmdsIndex[c];
            Expect(idx >= 0 && idx < li->m_nCmdCount, "command index range");
            GbkToUtf8(li->m_pBeginCmdInfo[idx].m_szName, name, sizeof(name));
            printf("    cmd: %s\n", name);
        }
    }

    // 日期选择/日历的「取日期时间戳」：默认 10 位（秒），参数显式 13 才是毫秒。
    {
        static const int kTsType[2] = { 31, 32 };
        static const int kTsCmd[2] = { 4, 3 };
        for (int i = 0; i < 2; i++)
        {
            PLIB_DATA_TYPE_INFO t = &li->m_pDataType[kTsType[i]];
            PCMD_INFO cmd = &li->m_pBeginCmdInfo[t->m_pnCmdsIndex[kTsCmd[i]]];
            Expect(cmd->m_nArgCount == 1, "timestamp arg count");
            Expect(cmd->m_pBeginArgInfo != NULL, "timestamp arg table");
            if (cmd->m_pBeginArgInfo != NULL)
            {
                Expect(cmd->m_pBeginArgInfo[0].m_nDefault == 10, "timestamp default 10");
                Expect((cmd->m_pBeginArgInfo[0].m_dwState & AS_HAS_DEFAULT_VALUE) != 0,
                       "timestamp default flag");
            }
        }
    }

    if (g_fail == 0)
        printf("PASS\n");
    else
        printf("FAILED (%d)\n", g_fail);
    FreeLibrary(mod);
    return g_fail == 0 ? 0 : 1;
}
