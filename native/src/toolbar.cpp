// ELanguageWPF - D04 WPF工具栏命令
#include "elwp.h"

static CUnit* ToolbarUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_TOOLBAR) ? u : NULL;
}

static INT ToolbarCount(CUnit* u)
{
    if (u == NULL || u->prop.text[0] == 0)
        return 0;
    INT n = 1;
    for (const char* p = u->prop.text; *p; p++)
        if (*p == '\n') n++;
    return n;
}

extern "C" void __cdecl Cmd_ToolbarHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = ToolbarUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_ToolbarCount(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    pRet->m_int = ToolbarCount(ToolbarUnit(a));
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_ToolbarItem(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    CUnit* u = ToolbarUnit(a);
    char text[512] = { 0 };
    if (u != NULL && n > 1)
        ToolbarItemText(u, a[1].m_int, text, sizeof(text));
    pRet->m_pText = CloneGbkText(text);
    pRet->m_dtDataType = SDT_TEXT;
}
