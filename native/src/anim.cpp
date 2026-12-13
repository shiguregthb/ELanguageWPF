// ELanguageWPF - E06 WPF动画控制器命令
#include "elwp.h"

static CUnit* AnimUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_ANIM) ? u : NULL;
}

extern "C" void __cdecl Cmd_AnimHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = AnimUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_AnimStart(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = AnimUnit(a);
    if (u != NULL && u->bridgeId)
        BridgeSet(u, 1300, 0, "");
}

extern "C" void __cdecl Cmd_AnimPause(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = AnimUnit(a);
    if (u != NULL && u->bridgeId)
        BridgeSet(u, 1301, 0, "");
}

extern "C" void __cdecl Cmd_AnimResume(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = AnimUnit(a);
    if (u != NULL && u->bridgeId)
        BridgeSet(u, 1302, 0, "");
}

extern "C" void __cdecl Cmd_AnimStop(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = AnimUnit(a);
    if (u != NULL && u->bridgeId)
        BridgeSet(u, 1303, 0, "");
}

extern "C" void __cdecl Cmd_AnimSetTarget(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = AnimUnit(a);
    if (u == NULL || n < 2) return;
    u->prop.animTarget = a[1].m_int;
    if (u->bridgeId)
        BridgeSet(u, P_ANIM_TARGET, u->prop.animTarget, "");
}
