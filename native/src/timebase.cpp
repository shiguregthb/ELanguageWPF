// ELanguageWPF - 时间戳 / 日期转换 / 进制转换（全局命令）
#include "elwp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

static void SetText(PMDATA_INF pRet, const char* text)
{
    pRet->m_dtDataType = SDT_TEXT;
    pRet->m_pText = CloneGbkText(text ? text : "");
}

static INT64 NowUnixMs()
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER u;
    u.LowPart = ft.dwLowDateTime;
    u.HighPart = ft.dwHighDateTime;
    return (INT64)((u.QuadPart - 116444736000000000ULL) / 10000ULL);
}

// 时间格式：yyyy / yy / MM / M / dd / d / HH / H / mm / m / ss / s / SSS。
static void FormatTime(const struct tm* t, int ms, const char* fmt, char* out, size_t outSize)
{
    if (outSize == 0) return;
    out[0] = 0;
    if (fmt == NULL || fmt[0] == 0)
        fmt = "yyyy-MM-dd HH:mm:ss";
    size_t pos = 0;
    for (const char* p = fmt; *p && pos + 8 < outSize; )
    {
        int value = -1, width = 0;
        if (strncmp(p, "yyyy", 4) == 0) { value = t->tm_year + 1900; width = 4; p += 4; }
        else if (strncmp(p, "yy", 2) == 0) { value = (t->tm_year + 1900) % 100; width = 2; p += 2; }
        else if (strncmp(p, "MM", 2) == 0) { value = t->tm_mon + 1; width = 2; p += 2; }
        else if (*p == 'M') { value = t->tm_mon + 1; width = 0; p++; }
        else if (strncmp(p, "dd", 2) == 0) { value = t->tm_mday; width = 2; p += 2; }
        else if (*p == 'd') { value = t->tm_mday; width = 0; p++; }
        else if (strncmp(p, "HH", 2) == 0) { value = t->tm_hour; width = 2; p += 2; }
        else if (*p == 'H') { value = t->tm_hour; width = 0; p++; }
        else if (strncmp(p, "mm", 2) == 0) { value = t->tm_min; width = 2; p += 2; }
        else if (*p == 'm') { value = t->tm_min; width = 0; p++; }
        else if (strncmp(p, "ss", 2) == 0) { value = t->tm_sec; width = 2; p += 2; }
        else if (*p == 's') { value = t->tm_sec; width = 0; p++; }
        else if (strncmp(p, "SSS", 3) == 0) { value = ms; width = 3; p += 3; }
        if (value >= 0)
        {
            if (width > 0)
                pos += (size_t)snprintf(out + pos, outSize - pos, "%0*d", width, value);
            else
                pos += (size_t)snprintf(out + pos, outSize - pos, "%d", value);
        }
        else
        {
            out[pos++] = *p++;
            out[pos] = 0;
        }
    }
}

// 解析 "yyyy-MM-dd HH:mm:ss" / "yyyy/MM/dd" / ISO，返回 Unix 秒；失败返回 0。
// 返回值同时带出毫秒。
static INT64 ParseTimeText(const char* text, int* msOut)
{
    if (msOut) *msOut = 0;
    if (text == NULL) return 0;
    while (*text == ' ' || *text == '\t') text++;
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0, ms = 0;
    int n = 0;
    n = sscanf_s(text, "%d-%d-%d %d:%d:%d.%d", &y, &mo, &d, &h, &mi, &s, &ms);
    if (n < 6)
        n = sscanf_s(text, "%d/%d/%d %d:%d:%d.%d", &y, &mo, &d, &h, &mi, &s, &ms);
    if (n < 6)
        n = sscanf_s(text, "%d-%d-%dT%d:%d:%d.%d", &y, &mo, &d, &h, &mi, &s, &ms);
    if (n < 6)
        n = sscanf_s(text, "%d-%d-%d", &y, &mo, &d);
    if (n < 3) return 0;
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = y - 1900;
    t.tm_mon = mo - 1;
    t.tm_mday = d;
    t.tm_hour = h;
    t.tm_min = mi;
    t.tm_sec = s;
    t.tm_isdst = -1;
    time_t v = mktime(&t);
    if (v == (time_t)-1) return 0;
    if (msOut) *msOut = ms;
    return (INT64)v;
}

extern "C" void __cdecl Cmd_NowTimestamp(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT64;
    pRet->m_int64 = 0;
    int digits = 10;
    if (n > 0 && a != NULL) digits = a[0].m_int;
    INT64 ms = NowUnixMs();
    pRet->m_int64 = (digits == 13) ? ms : ms / 1000;
}

extern "C" void __cdecl Cmd_TimestampToTime(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_TEXT;
    pRet->m_pText = NULL;
    if (n < 1 || a == NULL) return;
    INT64 ts = a[0].m_int64;
    if (a[0].m_dtDataType == SDT_TEXT && a[0].m_pText != NULL)
        ts = _strtoi64(a[0].m_pText, NULL, 10);
    int msPart = 0;
    if (ts > 100000000000LL || ts < -100000000000LL)
    {
        msPart = (int)(ts % 1000);
        if (msPart < 0) msPart = -msPart;
        ts /= 1000;
    }
    time_t sec = (time_t)ts;
    struct tm t;
    if (localtime_s(&t, &sec) != 0) return;
    const char* fmt = (n > 1 && a[1].m_pText != NULL && a[1].m_pText[0]) ? a[1].m_pText : NULL;
    char out[128];
    FormatTime(&t, msPart, fmt, out, sizeof(out));
    SetText(pRet, out);
}

extern "C" void __cdecl Cmd_TimeToTimestamp(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT64;
    pRet->m_int64 = 0;
    if (n < 1 || a == NULL || a[0].m_pText == NULL) return;
    int ms = 0;
    INT64 sec = ParseTimeText(a[0].m_pText, &ms);
    if (sec == 0) return;
    int digits = (n > 1) ? a[1].m_int : 10;
    INT64 value = (digits == 13) ? sec * 1000 + ms : sec;
    pRet->m_int64 = value;
}

static int BaseValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    return -1;
}

extern "C" void __cdecl Cmd_BaseConvert(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_TEXT;
    pRet->m_pText = NULL;
    if (n < 3 || a == NULL || a[0].m_pText == NULL) return;
    int from = a[1].m_int, to = a[2].m_int;
    if (from < 2 || from > 36 || to < 2 || to > 36) return;

    const char* p = a[0].m_pText;
    while (*p == ' ' || *p == '\t') p++;
    int neg = 0;
    if (*p == '-') { neg = 1; p++; }
    else if (*p == '+') p++;
    if (from == 16 && p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) p += 2;
    if (from == 2 && p[0] == '0' && (p[1] == 'b' || p[1] == 'B')) p += 2;
    if (from == 8 && p[0] == '0' && (p[1] == 'o' || p[1] == 'O')) p += 2;

    unsigned __int64 value = 0;
    int any = 0;
    while (*p)
    {
        if (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') { p++; continue; }
        int d = BaseValue(*p);
        if (d < 0 || d >= from) return;
        if (value > (~0ULL - (unsigned)d) / (unsigned)from) return;
        value = value * (unsigned)from + (unsigned)d;
        any = 1;
        p++;
    }
    if (!any) return;

    char digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char buf[80];
    size_t pos = 0;
    if (value == 0) buf[pos++] = '0';
    else
    {
        char rev[80];
        size_t r = 0;
        unsigned __int64 v = value;
        while (v != 0 && r < sizeof(rev))
        {
            rev[r++] = digits[v % (unsigned)to];
            v /= (unsigned)to;
        }
        while (r > 0) buf[pos++] = rev[--r];
    }
    buf[pos] = 0;
    char out[96];
    if (neg)
        snprintf(out, sizeof(out), "-%s", buf);
    else
        snprintf(out, sizeof(out), "%s", buf);
    SetText(pRet, out);
}
