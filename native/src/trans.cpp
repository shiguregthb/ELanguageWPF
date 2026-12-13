// ELanguageWPF - E07 WPF变换控制器命令
#include "elwp.h"

static CUnit* TransUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_TRANS) ? u : NULL;
}

extern "C" void __cdecl Cmd_TransHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = TransUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_TransApply(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = TransUnit(a);
    if (u != NULL && u->bridgeId)
        BridgeSet(u, 1400, 0, "");
}

extern "C" void __cdecl Cmd_TransReset(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = TransUnit(a);
    if (u == NULL) return;

    u->prop.transRotate = 0.0;
    u->prop.transScaleX = 1.0;
    u->prop.transScaleY = 1.0;
    u->prop.transTranslateX = 0.0;
    u->prop.transTranslateY = 0.0;
    u->prop.transSkewX = 0.0;
    u->prop.transSkewY = 0.0;
    if (u->bridgeId)
        BridgeSet(u, 1401, 0, "");
}

extern "C" void __cdecl Cmd_TransSetTarget(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = TransUnit(a);
    if (u == NULL || n < 2) return;
    u->prop.transTarget = a[1].m_int;
    if (u->bridgeId)
        BridgeSet(u, P_TRANS_TARGET, u->prop.transTarget, "");
}
