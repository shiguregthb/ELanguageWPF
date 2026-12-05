// fnetest - 加载 .fne 并检查 GetNewInf 返回的结构是否合理
#include <windows.h>
#include <stdio.h>
#include "lib2.h"

static void PrintUtf8(const char* gbk)
{
    if (gbk == NULL) { printf("(null)"); return; }
    int wlen = MultiByteToWideChar(936, 0, gbk, -1, NULL, 0);
    if (wlen <= 0) { printf("(bad)"); return; }
    WCHAR* w = new WCHAR[wlen];
    MultiByteToWideChar(936, 0, gbk, -1, w, wlen);
    int ulen = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char* u = new char[ulen];
    WideCharToMultiByte(CP_UTF8, 0, w, -1, u, ulen, NULL, NULL);
    printf("%s", u);
    delete[] u;
    delete[] w;
}

int main(int argc, char** argv)
{
    SetConsoleOutputCP(CP_UTF8);
    if (argc < 2) { printf("usage: fnetest <fne>\n"); return 2; }

    HMODULE h = LoadLibraryA(argv[1]);
    if (!h) { printf("LoadLibrary failed: %lu\n", GetLastError()); return 3; }

    PFN_GET_LIB_INFO fn = (PFN_GET_LIB_INFO)GetProcAddress(h, "GetNewInf");
    if (!fn) { printf("GetNewInf missing\n"); return 4; }

    PLIB_INFO li = fn();
    if (!li) { printf("GetNewInf returned NULL\n"); return 5; }

    printf("format=%lu major=%d minor=%d build=%d\n",
           li->m_dwLibFormatVer, li->m_nMajorVersion, li->m_nMinorVersion, li->m_nBuildNumber);
    printf("name="); PrintUtf8(li->m_szName); printf("\n");
    printf("types=%d cmds=%d\n", li->m_nDataTypeCount, li->m_nCmdCount);

    for (int i = 0; i < li->m_nDataTypeCount; i++)
    {
        PLIB_DATA_TYPE_INFO t = &li->m_pDataType[i];
        printf("type[%d] name=", i); PrintUtf8(t->m_szName);
        printf(" state=0x%08lX cmds=%d props=%d events=%d\n",
               t->m_dwState, t->m_nCmdCount, t->m_nPropertyCount, t->m_nEventCount);

        for (int p = 0; p < t->m_nPropertyCount; p++)
        {
            printf("  prop[%d] ", p);
            PrintUtf8(t->m_pPropertyBegin[p].m_szName);
            printf(" type=%d\n", t->m_pPropertyBegin[p].m_shtType);
        }
        for (int e = 0; e < t->m_nEventCount; e++)
        {
            printf("  event[%d] ", e);
            PrintUtf8(t->m_pEventBegin[e].m_szName);
            printf(" args=%d\n", t->m_pEventBegin[e].m_nArgCount);
        }
    }

    printf("OK\n");

    HMODULE data = LoadLibraryExA(argv[1], NULL, LOAD_LIBRARY_AS_DATAFILE);
    if (data)
    {
        const int ids[3] = { 1001, 1002, 1003 };
        for (int i = 0; i < 3; i++)
        {
            HBITMAP bmp = (HBITMAP)LoadImageA(data, MAKEINTRESOURCEA(ids[i]), IMAGE_BITMAP, 0, 0,
                                              LR_CREATEDIBSECTION);
            if (bmp)
            {
                BITMAP bm;
                GetObject(bmp, sizeof(bm), &bm);
                printf("icon %d: %dx%d\n", ids[i], (int)bm.bmWidth, (int)bm.bmHeight);
                DeleteObject(bmp);
            }
            else
            {
                printf("icon %d: MISSING\n", ids[i]);
            }
        }
    }

    return 0;
}
