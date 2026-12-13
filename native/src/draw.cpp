// ELanguageWPF - E03 WPF绘图板命令
//
// 笔迹数据在托管侧（WPF InkCanvas）保存；原生只负责转发命令和返回句柄。
// 原生回退没有 WPF 时只画占位提示，不做本地笔迹存储。
#include "elwp.h"

#include <stdio.h>
#include <string.h>

static LONG g_drawSeq = 0;

static CUnit* DrawUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_DRAW) ? u : NULL;
}

static const char* DrawArg(INT n, PMDATA_INF a, INT i)
{
    return (n > i && a != NULL && a[i].m_pText) ? a[i].m_pText : "";
}

static void DrawSet(CUnit* u, INT id, INT value, const char* text)
{
    if (u != NULL && u->bridgeId)
        BridgeSet(u, id, value, text ? text : "");
}

// 大块内容（UTF-8 字节集/图片）走临时文件，不挤 4KB 桥接命令文本。
static BOOL DrawWriteTemp(const BYTE* data, INT len, char* path, size_t cap)
{
    if (path == NULL || cap < 32 || len < 0)
        return FALSE;
    char dir[MAX_PATH] = { 0 };
    if (GetTempPathA(MAX_PATH, dir) == 0)
        return FALSE;

    LONG seq = InterlockedIncrement(&g_drawSeq);
    _snprintf_s(path, cap, _TRUNCATE, "%selwp-draw-%lu-%ld.bin",
                dir, (unsigned long)GetCurrentProcessId(), seq);

    HANDLE h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return FALSE;

    const BYTE* p = data;
    INT left = len;
    while (left > 0)
    {
        DWORD chunk = (DWORD)(left > 1024 * 1024 ? 1024 * 1024 : left);
        DWORD written = 0;
        if (!WriteFile(h, p, chunk, &written, NULL) || written == 0)
        {
            CloseHandle(h);
            DeleteFileA(path);
            return FALSE;
        }
        p += written;
        left -= (INT)written;
    }
    CloseHandle(h);
    return TRUE;
}

static const BYTE* DrawBin(PMDATA_INF a, INT n, INT i, INT* sizeOut)
{
    if (sizeOut) *sizeOut = 0;
    if (a == NULL || n <= i || a[i].m_pBin == NULL)
        return NULL;

    const BYTE* p = a[i].m_pBin;
    INT len = 0;
    __try
    {
        len = *(const INT*)(p + sizeof(INT));
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return NULL;
    }
    if (len < 0 || len > 512 * 1024 * 1024)
        return NULL;
    if (sizeOut) *sizeOut = len;
    return p + sizeof(INT) * 2;
}

// 把 payload 发给托管侧；没有桥就删临时文件并返回 0。
static BOOL DrawPost(CUnit* u, INT id, const char* payload, const char* tempPath)
{
    if (u == NULL || u->bridgeId == 0)
    {
        if (tempPath) DeleteFileA(tempPath);
        return FALSE;
    }
    BridgeSet(u, id, 0, payload);
    return TRUE;
}

static INT DrawIntArg(INT n, PMDATA_INF a, INT i, INT fallback)
{
    return (n > i) ? a[i].m_int : fallback;
}

extern "C" void __cdecl Cmd_DrawHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = DrawUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_DrawClear(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    DrawSet(DrawUnit(a), 1100, 0, "");
}

extern "C" void __cdecl Cmd_DrawUndo(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    DrawSet(DrawUnit(a), 1101, 0, "");
}

extern "C" void __cdecl Cmd_DrawRedo(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    DrawSet(DrawUnit(a), 1102, 0, "");
}

extern "C" void __cdecl Cmd_DrawSaveImage(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = DrawUnit(a);
    if (u == NULL || n < 2) return;
    DrawSet(u, 1103, 0, DrawArg(n, a, 1));
}

extern "C" void __cdecl Cmd_DrawSetPen(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = DrawUnit(a);
    if (u == NULL || n < 3) return;

    u->prop.drawPen = a[1].m_int;
    u->prop.drawWidth = a[2].m_int;
    if (u->prop.drawWidth < 1) u->prop.drawWidth = 1;
    if (u->prop.drawWidth > 64) u->prop.drawWidth = 64;

    if (u->bridgeId)
    {
        BridgeSet(u, P_DRAW_PEN, u->prop.drawPen, "");
        BridgeSet(u, P_DRAW_WIDTH, u->prop.drawWidth, "");
    }
    if (u->hwnd)
        InvalidateRect(u->hwnd, NULL, TRUE);
}

// 绘制文本：文本按当前编码写临时文件，坐标/字体/字号/颜色可选。
extern "C" void __cdecl Cmd_DrawText(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = 0;

    CUnit* u = DrawUnit(a);
    const char* text = (n > 1 && a[1].m_pText) ? a[1].m_pText : NULL;
    if (u == NULL || text == NULL)
        return;

    INT x = DrawIntArg(n, a, 2, 0);
    INT y = DrawIntArg(n, a, 3, 0);
    const char* font = DrawArg(n, a, 4);
    INT size = DrawIntArg(n, a, 5, 0);
    INT color = DrawIntArg(n, a, 6, -1);

    char path[MAX_PATH] = { 0 };
    if (!DrawWriteTemp((const BYTE*)text, (INT)strlen(text), path, sizeof(path)))
        return;

    char payload[4096] = { 0 };
    _snprintf_s(payload, sizeof(payload), _TRUNCATE, "%d\n%d\n%s\n%d\n%d\n@%s",
                x, y, font, size, color, path);
    pRet->m_int = DrawPost(u, 1104, payload, path) ? 1 : 0;
}

// 绘制文本（UTF-8 字节集）：不依赖当前文本编码，适合易语言直接传 UTF-8 字节集。
extern "C" void __cdecl Cmd_DrawTextBytes(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = 0;

    CUnit* u = DrawUnit(a);
    INT len = 0;
    const BYTE* data = DrawBin(a, n, 1, &len);
    if (u == NULL || data == NULL)
        return;

    INT x = DrawIntArg(n, a, 2, 0);
    INT y = DrawIntArg(n, a, 3, 0);
    const char* font = DrawArg(n, a, 4);
    INT size = DrawIntArg(n, a, 5, 0);
    INT color = DrawIntArg(n, a, 6, -1);

    char path[MAX_PATH] = { 0 };
    if (!DrawWriteTemp(data, len, path, sizeof(path)))
        return;

    char payload[4096] = { 0 };
    _snprintf_s(payload, sizeof(payload), _TRUNCATE, "%d\n%d\n%s\n%d\n%d\n@%s",
                x, y, font, size, color, path);
    pRet->m_int = DrawPost(u, 1105, payload, path) ? 1 : 0;
}

// 绘制图片字节集（PNG/JPG/BMP/GIF/ICO），宽高/拉伸可选。
extern "C" void __cdecl Cmd_DrawImageBytes(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = 0;

    CUnit* u = DrawUnit(a);
    INT len = 0;
    const BYTE* data = DrawBin(a, n, 1, &len);
    if (u == NULL || data == NULL || len <= 0)
        return;

    INT x = DrawIntArg(n, a, 2, 0);
    INT y = DrawIntArg(n, a, 3, 0);
    INT w = DrawIntArg(n, a, 4, 0);
    INT h = DrawIntArg(n, a, 5, 0);
    INT stretch = DrawIntArg(n, a, 6, 0);

    char path[MAX_PATH] = { 0 };
    if (!DrawWriteTemp(data, len, path, sizeof(path)))
        return;

    char payload[4096] = { 0 };
    _snprintf_s(payload, sizeof(payload), _TRUNCATE, "%d\n%d\n%d\n%d\n%d\n@%s",
                x, y, w, h, stretch, path);
    pRet->m_int = DrawPost(u, 1106, payload, path) ? 1 : 0;
}
