// ELanguageWPF - E05 WPF图表命令
#include "elwp.h"

#include <stdio.h>
#include <string.h>

static CUnit* ChartUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_CHART) ? u : NULL;
}

static const char* ChartArg(INT n, PMDATA_INF a, INT i)
{
    return (n > i && a != NULL && a[i].m_pText) ? a[i].m_pText : "";
}

extern "C" void __cdecl Cmd_ChartHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = ChartUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_ChartSetData(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = ChartUnit(a);
    if (u == NULL) return;
    CopyApiText(u->prop.chartData, sizeof(u->prop.chartData), ChartArg(n, a, 1));
    if (u->bridgeId)
        BridgeSet(u, P_CHART_DATA, 0, u->prop.chartData);
    if (u->hwnd)
        InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_ChartAddPoint(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    CUnit* u = ChartUnit(a);
    BOOL ok = FALSE;
    if (u != NULL && n >= 3)
    {
        char line[512] = { 0 };
        _snprintf_s(line, sizeof(line), _TRUNCATE, "%s,%.6f", ChartArg(n, a, 1), a[2].m_double);

        size_t len = strlen(u->prop.chartData);
        size_t add = strlen(line);
        BOOL newline = (len > 0 && u->prop.chartData[len - 1] != '\n');
        if (len + (newline ? 1 : 0) + add + 2 <= sizeof(u->prop.chartData))
        {
            if (newline)
            {
                u->prop.chartData[len++] = '\n';
                u->prop.chartData[len] = 0;
            }
            memcpy(u->prop.chartData + len, line, add + 1);
            if (u->bridgeId)
                BridgeSet(u, P_CHART_DATA, 0, u->prop.chartData);
            if (u->hwnd)
                InvalidateRect(u->hwnd, NULL, TRUE);
            ok = TRUE;
        }
    }
    pRet->m_int = ok ? 1 : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_ChartClear(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = 0;
    CUnit* u = ChartUnit(a);
    if (u == NULL) return;
    u->prop.chartData[0] = 0;
    if (u->bridgeId)
    {
        BridgeSet(u, P_CHART_DATA, 0, "");
        pRet->m_int = 1;
    }
    if (u->hwnd)
        InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_ChartSaveImage(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = ChartUnit(a);
    if (u == NULL || n < 2) return;
    if (u->bridgeId)
        BridgeSet(u, 1200, 0, ChartArg(n, a, 1));
}
