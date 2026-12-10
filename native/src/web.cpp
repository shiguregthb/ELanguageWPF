// ELanguageWPF - E04 WPF网页浏览（WebView2）命令
#include "elwp.h"

static CUnit* WebUnit(PMDATA_INF a)
{
    if (a == NULL) return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_WEB) ? u : NULL;
}

static const char* WebArg(INT n, PMDATA_INF a, INT i)
{
    return (n > i && a != NULL && a[i].m_pText) ? a[i].m_pText : "";
}

static void WebSet(CUnit* u, INT id, INT value, const char* text)
{
    if (u != NULL && u->bridgeId)
        BridgeSet(u, id, value, text ? text : "");
}

extern "C" void __cdecl Cmd_WebHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = WebUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WebNavigate(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = WebUnit(a);
    if (u == NULL) return;
    CopyApiText(u->prop.webUrl, sizeof(u->prop.webUrl), WebArg(n, a, 1));
    WebSet(u, 1000, 0, u->prop.webUrl);
}

extern "C" void __cdecl Cmd_WebBack(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; (void)n; WebSet(WebUnit(a), 1001, 0, ""); }

extern "C" void __cdecl Cmd_WebForward(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; (void)n; WebSet(WebUnit(a), 1002, 0, ""); }

extern "C" void __cdecl Cmd_WebReload(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; (void)n; WebSet(WebUnit(a), 1003, 0, ""); }

extern "C" void __cdecl Cmd_WebStop(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; (void)n; WebSet(WebUnit(a), 1004, 0, ""); }

extern "C" void __cdecl Cmd_WebDevTools(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; (void)n; WebSet(WebUnit(a), 1005, 0, ""); }

extern "C" void __cdecl Cmd_WebExecute(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    WebSet(WebUnit(a), 1006, 0, WebArg(n, a, 1));
}

extern "C" void __cdecl Cmd_WebContinue(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = WebUnit(a);
    if (u == NULL || n < 2) return;
    char id[128] = { 0 };
    lstrcpynA(id, WebArg(n, a, 1), sizeof(id));
    WebSet(u, 1010, 0, id);
}

extern "C" void __cdecl Cmd_WebRedirect(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = WebUnit(a);
    if (u == NULL || n < 3) return;
    char payload[2048] = { 0 };
    wsprintfA(payload, "%s\n%s", WebArg(n, a, 1), WebArg(n, a, 2));
    WebSet(u, 1011, 0, payload);
}

extern "C" void __cdecl Cmd_WebFulfill(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = WebUnit(a);
    if (u == NULL || n < 5) return;
    char payload[8192] = { 0 };
    wsprintfA(payload, "%s\n%d\n%s\n%s", WebArg(n, a, 1), a[2].m_int,
              WebArg(n, a, 3), WebArg(n, a, 4));
    WebSet(u, 1012, 0, payload);
}

extern "C" void __cdecl Cmd_WebExport(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    WebSet(WebUnit(a), 1013, 0, WebArg(n, a, 1));
}

extern "C" void __cdecl Cmd_WebClear(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; (void)n; WebSet(WebUnit(a), 1014, 0, ""); }

extern "C" void __cdecl Cmd_WebFilter(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = WebUnit(a);
    if (u == NULL) return;
    CopyApiText(u->prop.webFilter, sizeof(u->prop.webFilter), WebArg(n, a, 1));
    WebSet(u, 1015, 0, u->prop.webFilter);
}
