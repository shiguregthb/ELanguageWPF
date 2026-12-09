// ELanguageWPF - D05 WPF状态栏命令
#include "elwp.h"

static CUnit* StatusUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_STATUS) ? u : NULL;
}

static const char* StatusArg(INT n, PMDATA_INF a, INT i)
{
    return (n > i && a != NULL && a[i].m_pText) ? a[i].m_pText : "";
}

extern "C" void __cdecl Cmd_StatusHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = StatusUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_StatusText(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = StatusUnit(a);
    pRet->m_pText = CloneGbkText(u ? u->prop.text : "");
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_StatusSetText(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = StatusUnit(a);
    if (u == NULL)
        return;
    CopyApiText(u->prop.text, sizeof(u->prop.text), StatusArg(n, a, 1));
    if (u->bridgeId)
        BridgeSet(u, P_TEXT, 0, u->prop.text);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_StatusRightText(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = StatusUnit(a);
    pRet->m_pText = CloneGbkText(u ? u->prop.statusRight : "");
    pRet->m_dtDataType = SDT_TEXT;
}

extern "C" void __cdecl Cmd_StatusSetRightText(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = StatusUnit(a);
    if (u == NULL)
        return;
    CopyApiText(u->prop.statusRight, sizeof(u->prop.statusRight), StatusArg(n, a, 1));
    if (u->bridgeId)
        BridgeSet(u, P_STATUS_RIGHT, 0, u->prop.statusRight);
    InvalidateRect(u->hwnd, NULL, TRUE);
}
