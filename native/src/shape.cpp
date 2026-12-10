// ELanguageWPF - E02 WPF形状命令
#include "elwp.h"

static CUnit* ShapeUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_SHAPE) ? u : NULL;
}

extern "C" void __cdecl Cmd_ShapeHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = ShapeUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_ShapeFill(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = ShapeUnit(a);
    pRet->m_int = u ? (INT)u->prop.shapeFill : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_ShapeSetFill(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = ShapeUnit(a);
    if (u == NULL || n < 2) return;
    u->prop.shapeFill = (COLORREF)a[1].m_int;
    if (u->bridgeId) BridgeSet(u, P_SHAPE_FILL, (INT)u->prop.shapeFill, "");
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_ShapeStroke(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = ShapeUnit(a);
    pRet->m_int = u ? (INT)u->prop.shapeStroke : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_ShapeSetStroke(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = ShapeUnit(a);
    if (u == NULL || n < 2) return;
    u->prop.shapeStroke = (COLORREF)a[1].m_int;
    if (u->bridgeId) BridgeSet(u, P_SHAPE_STROKE, (INT)u->prop.shapeStroke, "");
    InvalidateRect(u->hwnd, NULL, TRUE);
}
