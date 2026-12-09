// ELanguageWPF - WPF分页条命令
#include "elwp.h"
#include <stdlib.h>

static CUnit* PagerUnit(PMDATA_INF pArgInf)
{
    if (pArgInf == NULL) return NULL;
    CUnit* u = UnitByIds(pArgInf[0].m_unit.m_dwFormID, pArgInf[0].m_unit.m_dwUnitID);
    return (u && u->kind == K_PAGER) ? u : NULL;
}

static INT PagerPages(CUnit* u)
{
    if (u->prop.pagerMode != 0) return u->prop.pagerPages;
    INT size = u->prop.pagerSize > 0 ? u->prop.pagerSize : 20;
    return u->prop.pagerTotal > 0 ? (u->prop.pagerTotal + size - 1) / size : 0;
}

static void PagerSync(CUnit* u)
{
    if (u->bridgeId)
        BridgeSet(u, P_PAGER_PAGE, u->prop.pagerPage, "");
}

extern "C" void __cdecl Cmd_PagerHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = PagerUnit(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_PagerPage(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = PagerUnit(pArgInf);
    pRet->m_int = u ? u->prop.pagerPage : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_PagerSetPage(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = PagerUnit(pArgInf);
    if (u == NULL || nArgCount < 2) return;
    INT pages = PagerPages(u);
    INT page = pArgInf[1].m_int;
    if (page < 0) page = 0;
    if (pages > 0 && page >= pages) page = pages - 1;
    u->prop.pagerPage = page;
    PagerSync(u);
    RefreshViewsForPager(u);
    FireEvent(u, 0, 1, &page, NULL);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_PagerSize(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = PagerUnit(pArgInf);
    pRet->m_int = u ? u->prop.pagerSize : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_PagerSetSize(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = PagerUnit(pArgInf);
    if (u == NULL || nArgCount < 2) return;
    INT n = pArgInf[1].m_int;
    u->prop.pagerSize = n > 0 ? n : 1;
    if (u->prop.pagerPage >= PagerPages(u)) u->prop.pagerPage = PagerPages(u) > 0 ? PagerPages(u) - 1 : 0;
    PagerSync(u);
    RefreshViewsForPager(u);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_PagerSetTotal(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = PagerUnit(pArgInf);
    if (u == NULL || nArgCount < 2) return;
    u->prop.pagerTotal = pArgInf[1].m_int > 0 ? pArgInf[1].m_int : 0;
    if (u->prop.pagerPage >= PagerPages(u)) u->prop.pagerPage = PagerPages(u) > 0 ? PagerPages(u) - 1 : 0;
    PagerSync(u);
    RefreshViewsForPager(u);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_PagerSetPages(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    CUnit* u = PagerUnit(pArgInf);
    if (u == NULL || nArgCount < 2) return;
    u->prop.pagerMode = 1;
    u->prop.pagerPages = pArgInf[1].m_int > 0 ? pArgInf[1].m_int : 0;
    if (u->prop.pagerPage >= u->prop.pagerPages) u->prop.pagerPage = u->prop.pagerPages > 0 ? u->prop.pagerPages - 1 : 0;
    PagerSync(u);
    RefreshViewsForPager(u);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_PagerPages(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = PagerUnit(pArgInf);
    pRet->m_int = u ? PagerPages(u) : 0;
    pRet->m_dtDataType = SDT_INT;
}
