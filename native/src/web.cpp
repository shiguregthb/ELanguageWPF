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

// ---------------------------------------------------------------------------
// 运行期重定向规则：一行一条 "原URL通配符|新URL"，新URL 以 @ 开头表示用本地文件伪造响应。
// 规则存在 prop.webRedirect 里，和属性面板共用；改完立即推给托管侧生效（Fetch 已经开着）。

static void WebSyncRedirect(CUnit* u)
{
    if (u != NULL && u->bridgeId)
        BridgeSet(u, 1017, 0, u->prop.webRedirect);
}

static BOOL WebRuleAdd(CUnit* u, const char* from, const char* to)
{
    if (u == NULL || from == NULL || from[0] == 0 || to == NULL || to[0] == 0)
        return FALSE;

    size_t cap = sizeof(u->prop.webRedirect);
    size_t len = strlen(u->prop.webRedirect);
    size_t a = strlen(from);
    size_t b = strlen(to);
    BOOL needNewline = (len > 0 && u->prop.webRedirect[len - 1] != '\n') ? TRUE : FALSE;
    if (len + (needNewline ? 1 : 0) + a + b + 3 > cap)
        return FALSE;   // 放不下：不写半条规则

    char* p = u->prop.webRedirect + len;
    if (needNewline) *p++ = '\n';
    memcpy(p, from, a); p += a;
    *p++ = '|';
    memcpy(p, to, b); p += b;
    *p++ = '\n';
    *p = 0;
    return TRUE;
}

static INT WebRuleRemove(CUnit* u, const char* from)
{
    if (u == NULL || from == NULL || from[0] == 0)
        return 0;

    char out[sizeof(u->prop.webRedirect)];
    out[0] = 0;
    size_t outLen = 0;
    size_t fromLen = strlen(from);
    INT removed = 0;
    const char* s = u->prop.webRedirect;

    while (*s != 0)
    {
        const char* e = s;
        while (*e != 0 && *e != '\n') e++;
        size_t n = (size_t)(e - s);
        BOOL keep = TRUE;
        if (n > 0)
        {
            const char* bar = (const char*)memchr(s, '|', n);
            if (bar != NULL)
            {
                size_t before = (size_t)(bar - s);
                while (before > 0 && (s[before - 1] == ' ' || s[before - 1] == '\t')) before--;
                if (before == fromLen && strncmp(s, from, fromLen) == 0)
                    keep = FALSE;
            }
        }
        if (keep && n > 0)
        {
            if (outLen + n + 2 > sizeof(out))
                break;
            memcpy(out + outLen, s, n);
            outLen += n;
            out[outLen++] = '\n';
        }
        else if (!keep)
        {
            removed++;
        }
        s = (*e == '\n') ? e + 1 : e;
    }

    out[outLen] = 0;
    memcpy(u->prop.webRedirect, out, outLen + 1);
    return removed;
}

extern "C" void __cdecl Cmd_WebSocketRule(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_BOOL;
    pRet->m_bool = FALSE;
    CUnit* u = WebUnit(a);
    if (u == NULL) return;
    WebSet(u, 1018, 0, WebArg(n, a, 1));
    pRet->m_bool = TRUE;
}

extern "C" void __cdecl Cmd_WebSocketClear(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    pRet->m_dtDataType = SDT_BOOL;
    pRet->m_bool = FALSE;
    CUnit* u = WebUnit(a);
    if (u == NULL) return;
    WebSet(u, 1019, 0, "");
    pRet->m_bool = TRUE;
}

extern "C" void __cdecl Cmd_WebSetRedirect(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = WebUnit(a);
    if (u == NULL) return;
    CopyApiText(u->prop.webRedirect, sizeof(u->prop.webRedirect), WebArg(n, a, 1));
    WebSyncRedirect(u);
}

extern "C" void __cdecl Cmd_WebAddRedirect(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    CUnit* u = WebUnit(a);
    BOOL ok = FALSE;
    if (u != NULL && n >= 3)
    {
        char from[1024] = { 0 };
        char to[1024] = { 0 };
        CopyApiText(from, sizeof(from), WebArg(n, a, 1));
        CopyApiText(to, sizeof(to), WebArg(n, a, 2));
        ok = WebRuleAdd(u, from, to);
        if (ok) WebSyncRedirect(u);
    }
    pRet->m_int = ok ? 1 : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WebRemoveRedirect(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    CUnit* u = WebUnit(a);
    INT removed = 0;
    if (u != NULL)
    {
        char from[1024] = { 0 };
        CopyApiText(from, sizeof(from), WebArg(n, a, 1));
        removed = WebRuleRemove(u, from);
        if (removed > 0) WebSyncRedirect(u);
    }
    pRet->m_int = removed;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WebClearRedirect(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = WebUnit(a);
    if (u == NULL) return;
    u->prop.webRedirect[0] = 0;
    WebSyncRedirect(u);
}

extern "C" void __cdecl Cmd_WebGetRedirect(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = WebUnit(a);
    pRet->m_pText = CloneGbkText(u ? u->prop.webRedirect : "");
    pRet->m_dtDataType = SDT_TEXT;
}
