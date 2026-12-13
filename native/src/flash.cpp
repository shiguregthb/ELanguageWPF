// ELanguageWPF - E08 Flash 浏览器（独立组件，不复用 WPF网页）
#include "elwp.h"

#include <stdio.h>
#include <string.h>

static LONG g_flashSeq = 0;

static BOOL FlashTemp(const BYTE* data, INT len, char* path, size_t cap)
{
    char dir[MAX_PATH] = { 0 };
    if (data == NULL || len < 0 || path == NULL || GetTempPathA(MAX_PATH, dir) == 0)
        return FALSE;
    LONG seq = InterlockedIncrement(&g_flashSeq);
    _snprintf_s(path, cap, _TRUNCATE, "%selwp-flash-%lu-%ld.bin",
                dir, (unsigned long)GetCurrentProcessId(), seq);
    HANDLE h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, data, (DWORD)len, &wr, NULL) && wr == (DWORD)len;
    CloseHandle(h);
    if (!ok) DeleteFileA(path);
    return ok;
}

static const BYTE* FlashBin(PMDATA_INF a, INT n, INT i, INT* sizeOut)
{
    if (sizeOut) *sizeOut = 0;
    if (a == NULL || n <= i || a[i].m_pBin == NULL) return NULL;
    const BYTE* p = a[i].m_pBin;
    INT len = 0;
    __try { len = *(const INT*)(p + sizeof(INT)); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return NULL; }
    if (len < 0 || len > 256 * 1024 * 1024) return NULL;
    if (sizeOut) *sizeOut = len;
    return p + sizeof(INT) * 2;
}

static CUnit* FlashUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && (u->kind == K_FLASH || u->kind == K_FLASH_PLAYER)) ? u : NULL;
}

static void FlashPost(CUnit* u, INT id, const char* text)
{
    if (u != NULL && u->bridgeId)
        BridgeSet(u, id, 0, text ? text : "");
}

extern "C" void __cdecl Cmd_FlashLoad(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = FlashUnit(a);
    if (u == NULL || n < 2) return;
    const char* url = (a[1].m_pText ? a[1].m_pText : "");
    CopyApiText(u->prop.flashUrl, sizeof(u->prop.flashUrl), url);
    FlashPost(u, 1500, u->prop.flashUrl);
}

extern "C" void __cdecl Cmd_FlashPlay(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    FlashPost(FlashUnit(a), 1501, "");
}

extern "C" void __cdecl Cmd_FlashPause(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    FlashPost(FlashUnit(a), 1502, "");
}

extern "C" void __cdecl Cmd_FlashStop(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    FlashPost(FlashUnit(a), 1503, "");
}

extern "C" void __cdecl Cmd_FlashReload(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    FlashPost(FlashUnit(a), 1504, "");
}

extern "C" void __cdecl Cmd_FlashFullscreen(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    FlashPost(FlashUnit(a), 1505, "");
}

// 添加内存替换：URL/通配符 + 字节集。字节集走临时文件，托管读入内存后立即删除。
extern "C" void __cdecl Cmd_FlashAddReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = FlashUnit(a);
    if (u == NULL || n < 3) return;
    const char* url = a[1].m_pText ? a[1].m_pText : "";
    INT len = 0;
    const BYTE* data = FlashBin(a, n, 2, &len);
    if (data == NULL) return;

    char path[MAX_PATH] = { 0 };
    if (!FlashTemp(data, len, path, sizeof(path))) return;
    char payload[4096] = { 0 };
    _snprintf_s(payload, sizeof(payload), _TRUNCATE, "%s\n@%s", url, path);
    if (u->bridgeId)
        BridgeSet(u, 1506, 0, payload);
    else
        DeleteFileA(path);
}

extern "C" void __cdecl Cmd_FlashClearReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    FlashPost(FlashUnit(a), 1507, "");
}

// 直接用 E 的字节集加载 SWF（Ruffle 内存资源，不落盘）。
extern "C" void __cdecl Cmd_FlashDestroy(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    FlashPost(FlashUnit(a), 1509, "");
}

extern "C" void __cdecl Cmd_FlashCreate(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    FlashPost(FlashUnit(a), 1510, "");
}

extern "C" void __cdecl Cmd_FlashLoadMemory(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = FlashUnit(a);
    INT len = 0;
    const BYTE* data = FlashBin(a, n, 1, &len);
    if (u == NULL || data == NULL || len <= 0) return;

    char path[MAX_PATH] = { 0 };
    if (!FlashTemp(data, len, path, sizeof(path))) return;
    char payload[4096] = { 0 };
    _snprintf_s(payload, sizeof(payload), _TRUNCATE, "@%s", path);
    if (u->bridgeId)
        BridgeSet(u, 1508, 0, payload);
    else
        DeleteFileA(path);
}
