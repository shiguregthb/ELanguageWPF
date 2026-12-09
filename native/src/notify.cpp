// ELanguageWPF - D10 WPF通知条命令
#include "elwp.h"

static CUnit* NotifyUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_NOTIFY) ? u : NULL;
}

static const char* NotifyArg(INT n, PMDATA_INF a, INT i)
{
    return (n > i && a != NULL && a[i].m_pText) ? a[i].m_pText : "";
}

extern "C" void __cdecl Cmd_NotifyHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = NotifyUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_NotifyShow(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = NotifyUnit(a);
    if (u != NULL)
        NotifySetVisible(u, TRUE);
}

extern "C" void __cdecl Cmd_NotifyHide(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = NotifyUnit(a);
    if (u != NULL)
        NotifySetVisible(u, FALSE);
}

extern "C" void __cdecl Cmd_NotifySetTitle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = NotifyUnit(a);
    if (u == NULL)
        return;
    CopyApiText(u->prop.title, sizeof(u->prop.title), NotifyArg(n, a, 1));
    if (u->bridgeId)
        BridgeSet(u, P_TITLE, 0, u->prop.title);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_NotifySetText(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = NotifyUnit(a);
    if (u == NULL)
        return;
    CopyApiText(u->prop.text, sizeof(u->prop.text), NotifyArg(n, a, 1));
    if (u->bridgeId)
        BridgeSet(u, P_TEXT, 0, u->prop.text);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_NotifyState(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = NotifyUnit(a);
    pRet->m_int = (u && u->visible) ? 1 : 0;
    pRet->m_dtDataType = SDT_INT;
}
