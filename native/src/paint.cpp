// ELanguageWPF 3 - 设计期/回退期自绘
#include "elwp.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <math.h>

#define MENU_MAX_ITEMS 32
#define MENU_ITEM_CAP  128

extern void CopyUtf8(char* dst, size_t cap, const char* src);

static COLORREF MixColor(COLORREF a, COLORREF b, int percentB)
{
    int r = (GetRValue(a) * (100 - percentB) + GetRValue(b) * percentB) / 100;
    int g = (GetGValue(a) * (100 - percentB) + GetGValue(b) * percentB) / 100;
    int bl = (GetBValue(a) * (100 - percentB) + GetBValue(b) * percentB) / 100;
    return RGB(r, g, bl);
}

static HFONT MakeFont(int px, BOOL bold)
{
    if (px < 6) px = 6;
    if (px > 72) px = 72;
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    lf.lfHeight = -px;
    lf.lfWeight = bold ? FW_SEMIBOLD : FW_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfOutPrecision = OUT_DEFAULT_PRECIS;
    lf.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lf.lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
    lstrcpyW(lf.lfFaceName, L"Microsoft YaHei");
    return CreateFontIndirectW(&lf);
}

static void Trim(char* s)
{
    if (s == NULL)
        return;
    char* p = s;
    while (*p == ' ' || *p == '\t') p++;
    if (p != s)
        memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
        s[--n] = 0;
}

// 支持真实换行和字面 "\n"；每行一个菜单项。
static INT ParseItems(CUnit* u, char items[MENU_MAX_ITEMS][MENU_ITEM_CAP])
{
    INT count = 0;
    INT o = 0;
    BOOL indented = FALSE;
    const char* p = u ? u->prop.menuItems : NULL;
    if (p == NULL)
        return 0;

    while (*p && count < MENU_MAX_ITEMS)
    {
        if (*p == '\r')
        {
            p++;
            continue;
        }
        if (*p == '\n' || (p[0] == '\\' && p[1] == 'n'))
        {
            if (o > 0)
            {
                items[count][o] = 0;
                Trim(items[count]);
                // 设计期只画顶层项；缩进行属于子菜单，由运行期 Popup 展示。
                char* item = items[count];
                BOOL skip = (strcmp(item, "-") == 0 || strcmp(item, "--") == 0);
                if (!skip)
                {
                    // 去掉 * 勾选 / # 禁用前缀；@图标|文本 只显示文本。
                    while (*item == '*' || *item == '#') item++;
                    if (*item == '@')
                    {
                        char* bar = strchr(item, '|');
                        if (bar != NULL && bar[1] != 0)
                            item = bar + 1;
                    }
                    if (item != items[count])
                        memmove(items[count], item, strlen(item) + 1);
                    if (items[count][0] && !indented)
                        count++;
                }
                o = 0;
                indented = FALSE;
            }
            p += (*p == '\\') ? 2 : 1;
            continue;
        }
        if (o == 0 && (*p == ' ' || *p == '\t'))
            indented = TRUE;
        if (o < MENU_ITEM_CAP - 1)
            items[count][o++] = *p;
        p++;
    }
    if (o > 0 && count < MENU_MAX_ITEMS)
    {
        items[count][o] = 0;
        Trim(items[count]);
        if (items[count][0])
            count++;
    }

    if (count == 0)
    {
        lstrcpynA(items[0], "文件", MENU_ITEM_CAP);
        count = 1;
    }
    return count;
}

BOOL GetMenuItem(CUnit* u, INT index, char* out, size_t cap)
{
    if (out == NULL || cap == 0)
        return FALSE;
    out[0] = 0;

    char items[MENU_MAX_ITEMS][MENU_ITEM_CAP];
    ZeroMemory(items, sizeof(items));
    INT n = ParseItems(u, items);
    if (index < 0 || index >= n)
        return FALSE;
    lstrcpynA(out, items[index], (int)cap);
    return TRUE;
}

static INT MenuLayout(CUnit* u, HDC dc, INT* xs, INT* ws, INT max)
{
    char items[MENU_MAX_ITEMS][MENU_ITEM_CAP];
    ZeroMemory(items, sizeof(items));
    INT n = ParseItems(u, items);
    if (n > max) n = max;

    HFONT font = MakeFont(u ? u->prop.menuFontSize : 14, FALSE);
    HGDIOBJ old = SelectObject(dc, font);

    INT x = 8;
    for (INT i = 0; i < n; i++)
    {
        SIZE sz;
        GetTextExtentPoint32A(dc, items[i], (int)strlen(items[i]), &sz);
        INT w = sz.cx + 28;
        if (xs) xs[i] = x;
        if (ws) ws[i] = w;
        x += w;
    }

    SelectObject(dc, old);
    DeleteObject(font);
    return n;
}

INT HitMenuItem(CUnit* u, INT x, INT y)
{
    if (u == NULL || u->prop.menuMode != 0)
        return -1;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    if (y < 0 || y >= rc.bottom)
        return -1;

    HDC dc = GetDC(u->hwnd);
    if (dc == NULL)
        return -1;
    INT xs[MENU_MAX_ITEMS];
    INT ws[MENU_MAX_ITEMS];
    INT n = MenuLayout(u, dc, xs, ws, MENU_MAX_ITEMS);
    ReleaseDC(u->hwnd, dc);

    for (INT i = 0; i < n; i++)
    {
        if (x >= xs[i] && x < xs[i] + ws[i])
            return i;
    }
    return -1;
}

static INT ParseTabs(CUnit* u, char items[32][128])
{
    INT count = 0;
    const char* p = u ? u->prop.tabItems : NULL;
    INT o = 0;
    if (p == NULL)
        return 0;
    while (*p && count < 32)
    {
        if (*p == '\r' ) { p++; continue; }
        if (*p == '\n' || (p[0] == '\\' && p[1] == 'n'))
        {
            if (o > 0) { items[count][o] = 0; Trim(items[count]); if (items[count][0]) count++; o = 0; }
            p += (*p == '\\') ? 2 : 1;
            continue;
        }
        if (o < 127) items[count][o++] = *p;
        p++;
    }
    if (o > 0 && count < 32) { items[count][o] = 0; Trim(items[count]); if (items[count][0]) count++; }
    if (count == 0) { lstrcpynA(items[0], "标签1", 128); count = 1; }
    return count;
}

INT HitTabHeader(CUnit* u, INT x, INT y)
{
    if (u == NULL || u->prop.tabHideHeader)
        return -1;
    char items[32][128];
    ZeroMemory(items, sizeof(items));
    INT n = ParseTabs(u, items);
    if (n <= 0) return -1;

    RECT rc;
    GetClientRect(u->hwnd, &rc);
    INT pad = u->prop.padding;
    INT hdr = 30;
    INT pos = u->prop.tabHeaderPos;

    if (pos == 0 || pos == 1)
    {
        INT top = (pos == 0) ? pad : rc.bottom - pad - hdr;
        if (y < top || y >= top + hdr) return -1;
        INT span = rc.right - 2 * pad;
        if (span <= 0) return -1;
        INT w = span / n;
        if (w <= 0) return -1;
        INT idx = (x - pad) / w;
        return (idx >= 0 && idx < n) ? idx : -1;
    }

    INT left = (pos == 2) ? pad : rc.right - pad - hdr;
    if (x < left || x >= left + hdr) return -1;
    INT span = rc.bottom - 2 * pad;
    if (span <= 0) return -1;
    INT h = span / n;
    if (h <= 0) return -1;
    INT idx = (y - pad) / h;
    return (idx >= 0 && idx < n) ? idx : -1;
}

BOOL HitCloseButton(CUnit* u, INT x, INT y)
{
    if (u == NULL)
        return FALSE;
    RECT rc;
    GetClientRect(u->hwnd, &rc);
    return x >= rc.right - 40 && x <= rc.right - 8 && y >= 4 && y <= 34;
}

void UnitLabel(CUnit* u, char* out, size_t cap)
{
    if (out == NULL || cap == 0)
        return;
    out[0] = 0;
    if (u == NULL)
        return;

    switch (u->kind)
    {
    case K_WINDOW:
        lstrcpynA(out, u->prop.title, (int)cap);
        break;
    case K_BUTTON:
        lstrcpynA(out, u->prop.text, (int)cap);
        break;
    case K_PANEL:
        lstrcpynA(out, "容器", (int)cap);
        break;
    case K_MENU:
    {
        char items[MENU_MAX_ITEMS][MENU_ITEM_CAP];
        ZeroMemory(items, sizeof(items));
        INT n = ParseItems(u, items);
        size_t o = 0;
        for (INT i = 0; i < n && o + 4 < cap; i++)
        {
            if (i > 0)
            {
                out[o++] = ' ';
                out[o++] = '|';
                out[o++] = ' ';
            }
            size_t len = strlen(items[i]);
            if (o + len >= cap)
                len = cap - o - 1;
            memcpy(out + o, items[i], len);
            o += len;
        }
        out[o] = 0;
        break;
    }
    case K_GRID:   lstrcpynA(out, "网格布局", (int)cap); break;
    case K_STACK:  lstrcpynA(out, "堆叠布局", (int)cap); break;
    case K_DOCK:   lstrcpynA(out, "停靠布局", (int)cap); break;
    case K_WRAP:   lstrcpynA(out, "换行布局", (int)cap); break;
    case K_CANVAS: lstrcpynA(out, "画布", (int)cap); break;
    case K_BORDER: lstrcpynA(out, "边框", (int)cap); break;
    case K_SCROLL: lstrcpynA(out, "滚动视图", (int)cap); break;
    case K_GROUP:  lstrcpynA(out, "分组框", (int)cap); break;
    case K_TABS:   lstrcpynA(out, "标签页", (int)cap); break;
    case K_EXPAND: lstrcpynA(out, "展开面板", (int)cap); break;
    case K_SPLIT:  lstrcpynA(out, "分割条", (int)cap); break;
    case K_POPUP:  lstrcpynA(out, "弹出层", (int)cap); break;
    case K_LABEL:  lstrcpynA(out, u->prop.text[0] ? u->prop.text : "标签", (int)cap); break;
    case K_EDIT:   lstrcpynA(out, u->prop.text[0] ? u->prop.text : "编辑框", (int)cap); break;
    case K_PASSWORD: lstrcpynA(out, "密码框", (int)cap); break;
    case K_RICHTEXT: lstrcpynA(out, "富文本框", (int)cap); break;
    case K_CHECK:  lstrcpynA(out, u->prop.text[0] ? u->prop.text : "复选框", (int)cap); break;
    case K_RADIO:  lstrcpynA(out, u->prop.text[0] ? u->prop.text : "单选按钮", (int)cap); break;
    case K_TOGGLE: lstrcpynA(out, u->prop.text[0] ? u->prop.text : "切换按钮", (int)cap); break;
    case K_COMBO:  lstrcpynA(out, "组合框", (int)cap); break;
    case K_NUMBER: lstrcpynA(out, "数值框", (int)cap); break;
    case K_SLIDER: lstrcpynA(out, "滑块", (int)cap); break;
    case K_PROGRESS: lstrcpynA(out, "进度条", (int)cap); break;
    case K_LOADING: lstrcpynA(out, "等待动画", (int)cap); break;
    case K_LISTBOX: lstrcpynA(out, "列表框", (int)cap); break;
    case K_LISTVIEW: lstrcpynA(out, "列表视图", (int)cap); break;
    case K_TABLE: lstrcpynA(out, "数据表格", (int)cap); break;
    case K_TREE: lstrcpynA(out, "树型框", (int)cap); break;
    case K_PAGER: lstrcpynA(out, "分页条", (int)cap); break;
    case K_IMAGE: lstrcpynA(out, "图片框", (int)cap); break;
    case K_LINK: lstrcpynA(out, "超链接", (int)cap); break;
    case K_TIP: lstrcpynA(out, "提示", (int)cap); break;
    case K_SEPARATOR: lstrcpynA(out, "分隔线", (int)cap); break;
    case K_DATE: lstrcpynA(out, "2026-12-09", (int)cap); break;
    case K_CALENDAR: lstrcpynA(out, u->prop.calDate[0] ? u->prop.calDate : "日历", (int)cap); break;
    case K_COLORPICKER:
        sprintf_s(out, cap, "#%02X%02X%02X",
                  GetRValue(u->prop.colorValue), GetGValue(u->prop.colorValue), GetBValue(u->prop.colorValue));
        break;
    }
}

static void DrawTextMode(HDC dc, const char* text, RECT* rc, UINT fmt)
{
    WCHAR w[1024];
    w[0] = 0;
    if (text != NULL && text[0] != 0)
        MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, text, -1, w, 1024);
    DrawTextW(dc, w, -1, rc, fmt);
}

static void DrawTextIn(HDC dc, const RECT& rc, const char* text, COLORREF color,
                       HFONT font, BOOL leftAlign)
{
    if (text == NULL || text[0] == 0)
        return;
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    RECT r = rc;
    UINT fmt = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX |
               (leftAlign ? DT_LEFT : DT_CENTER);
    DrawTextMode(dc, text, &r, fmt);
    SelectObject(dc, old);
}

static void DrawSkin(HDC dc, const RECT& rc, COLORREF bg, COLORREF border, INT radius)
{
    HBRUSH brush = CreateSolidBrush(bg);
    HPEN   pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ ob = SelectObject(dc, brush);
    HGDIOBJ op = SelectObject(dc, pen);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(brush);
    DeleteObject(pen);
}

// ---------------------------------------------------------------------------
// 日历：日期工具 + 原生回退月历

#define CAL_ROWS 6

static INT DateDaysFromCivil(INT y, INT m, INT d)
{
    y -= (m <= 2) ? 1 : 0;
    INT era = (y >= 0 ? y : y - 399) / 400;
    INT yoe = y - era * 400;
    INT doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    INT doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static void DateCivilFromDays(INT z, INT* y, INT* m, INT* d)
{
    z += 719468;
    INT era = (z >= 0 ? z : z - 146096) / 146097;
    INT doe = z - era * 146097;
    INT yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    INT yy = yoe + era * 400;
    INT doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    INT mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp + (mp < 10 ? 3 : -9);
    *y = yy + ((*m <= 2) ? 1 : 0);
}

BOOL DateParseYmd(const char* text, INT* y, INT* m, INT* d)
{
    if (text == NULL || y == NULL || m == NULL || d == NULL)
        return FALSE;
    INT yy = 0, mm = 0, dd = 0;
    if (sscanf(text, "%d-%d-%d", &yy, &mm, &dd) != 3)
        return FALSE;
    if (yy < 1 || yy > 9999 || mm < 1 || mm > 12 || dd < 1 || dd > 31)
        return FALSE;
    if (dd > DateDaysInMonth(yy, mm))
        return FALSE;
    *y = yy; *m = mm; *d = dd;
    return TRUE;
}

INT DateDaysInMonth(INT y, INT m)
{
    static const INT days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m < 1 || m > 12) return 31;
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        return 29;
    return days[m - 1];
}

INT DateWeekdayMon(INT y, INT m, INT d)
{
    INT wd = (DateDaysFromCivil(y, m, d) + 3) % 7;   // 1970-01-01 是周四
    return wd < 0 ? wd + 7 : wd;
}

static void CalendarMetrics(CUnit* u, INT w, INT h,
                            INT* headerH, INT* weekH, INT* weekW, INT* dayW, INT* rowH)
{
    INT hh = 34;
    if (hh > h / 3) hh = h / 3;
    if (hh < 18) hh = 18;
    INT wh = 22;
    if (wh > h / 5) wh = h / 5;
    if (wh < 14) wh = 14;
    INT ww = (u && u->prop.calShowWeek) ? 28 : 0;
    INT dw = (w - ww) / 7;
    if (dw < 8) dw = 8;
    INT rh = (h - hh - wh) / CAL_ROWS;
    if (rh < 12) rh = 12;
    *headerH = hh; *weekH = wh; *weekW = ww; *dayW = dw; *rowH = rh;
}

// 当前显示月份：优先用 calYear/calMonth，无效则退回选中日期/今天。
static void CalendarMonth(CUnit* u, INT* y, INT* m)
{
    if (u != NULL && u->calYear >= 1900 && u->calYear <= 2200 &&
        u->calMonth >= 1 && u->calMonth <= 12)
    {
        *y = u->calYear;
        *m = u->calMonth;
        return;
    }
    INT yy = 0, mm = 0, dd = 0;
    if (u != NULL && DateParseYmd(u->prop.calDate, &yy, &mm, &dd))
    {
        *y = yy; *m = mm;
        return;
    }
    SYSTEMTIME st;
    GetLocalTime(&st);
    *y = st.wYear;
    *m = st.wMonth;
}

// 单元格 idx（0..41，从第一行周一算起）的日期。
static void CalendarCellDate(CUnit* u, INT idx, INT* y, INT* m, INT* d)
{
    INT baseY = 0, baseM = 0;
    CalendarMonth(u, &baseY, &baseM);
    INT first = DateDaysFromCivil(baseY, baseM, 1);
    first -= DateWeekdayMon(baseY, baseM, 1);
    DateCivilFromDays(first + idx, y, m, d);
}

static BOOL CalendarCompareYmd(const char* text, INT y, INT m, INT d, INT* out)
{
    INT ay = 0, am = 0, ad = 0;
    if (!DateParseYmd(text, &ay, &am, &ad))
        return FALSE;
    INT a = DateDaysFromCivil(ay, am, ad);
    INT b = DateDaysFromCivil(y, m, d);
    *out = (a < b) ? -1 : (a > b ? 1 : 0);
    return TRUE;
}

BOOL CalendarHitTest(CUnit* u, INT x, INT y, char* outDate, size_t cap, INT* navDir)
{
    if (navDir != NULL) *navDir = 0;
    if (outDate != NULL && cap > 0) outDate[0] = 0;
    if (u == NULL || u->kind != K_CALENDAR)
        return FALSE;

    RECT rc;
    GetClientRect(u->hwnd, &rc);
    INT w = rc.right - rc.left;
    INT h = rc.bottom - rc.top;
    INT headerH, weekH, weekW, dayW, rowH;
    CalendarMetrics(u, w, h, &headerH, &weekH, &weekW, &dayW, &rowH);

    if (y < headerH)
    {
        if (navDir != NULL)
        {
            if (x < w / 3) *navDir = -1;
            else if (x > w * 2 / 3) *navDir = 1;
        }
        return FALSE;
    }
    INT top = headerH + weekH;
    if (y < top) return FALSE;
    INT row = (y - top) / rowH;
    if (row < 0 || row >= CAL_ROWS) return FALSE;
    INT col = (x - weekW) / dayW;
    if (col < 0 || col > 6) return FALSE;

    INT cy = 0, cm = 0, cd = 0;
    CalendarCellDate(u, row * 7 + col, &cy, &cm, &cd);
    INT baseY = 0, baseM = 0;
    CalendarMonth(u, &baseY, &baseM);
    if (cy != baseY || cm != baseM)
        return FALSE;

    INT cmp = 0;
    if (CalendarCompareYmd(u->prop.calMin, cy, cm, cd, &cmp) && cmp > 0)
        return FALSE;
    if (CalendarCompareYmd(u->prop.calMax, cy, cm, cd, &cmp) && cmp < 0)
        return FALSE;

    if (outDate != NULL && cap > 0)
        sprintf_s(outDate, cap, "%04d-%02d-%02d", cy, cm, cd);
    return TRUE;
}

static void PaintCalendar(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    INT w = rc.right - rc.left;
    INT h = rc.bottom - rc.top;
    INT headerH, weekH, weekW, dayW, rowH;
    CalendarMetrics(u, w, h, &headerH, &weekH, &weekW, &dayW, &rowH);

    INT y = 0, m = 0;
    CalendarMonth(u, &y, &m);

    const COLORREF accent = RGB(0, 120, 215);
    const COLORREF muted = MixColor(u->prop.fg, RGB(255, 255, 255), 65);
    const COLORREF line = MixColor(u->prop.border, RGB(255, 255, 255), 35);

    // 表头：< 2026年12月 >
    HPEN sep = CreatePen(PS_SOLID, 1, line);
    HGDIOBJ oldPen = SelectObject(dc, sep);
    MoveToEx(dc, rc.left + 1, rc.top + headerH, NULL);
    LineTo(dc, rc.right - 1, rc.top + headerH);
    SelectObject(dc, oldPen);
    DeleteObject(sep);

    INT headFontSize = u->prop.fontSize + 2;
    if (headFontSize < 12) headFontSize = 12;
    HFONT fHead = MakeFont(headFontSize, TRUE);
    HFONT fBody = MakeFont(u->prop.fontSize, FALSE);
    HFONT fSmall = MakeFont(u->prop.fontSize > 8 ? u->prop.fontSize - 2 : 8, FALSE);

    RECT navL = { rc.left + 6, rc.top, rc.left + 30, rc.top + headerH };
    RECT navR = { rc.right - 30, rc.top, rc.right - 6, rc.top + headerH };
    DrawTextIn(dc, navL, "<", u->prop.fg, fHead, FALSE);
    DrawTextIn(dc, navR, ">", u->prop.fg, fHead, FALSE);

    char title[64];
    sprintf_s(title, sizeof(title), "%d年%d月", y, m);
    RECT tr = { rc.left + 30, rc.top, rc.right - 30, rc.top + headerH };
    DrawTextIn(dc, tr, title, u->prop.fg, fHead, FALSE);

    // 星期表头（周一起）
    static const char* kWeek[7] = { "一", "二", "三", "四", "五", "六", "日" };
    INT x0 = rc.left + weekW;
    INT wy = rc.top + headerH;
    for (INT i = 0; i < 7; i++)
    {
        RECT wr = { x0 + i * dayW, wy, x0 + (i + 1) * dayW, wy + weekH };
        DrawTextIn(dc, wr, kWeek[i], muted, fSmall, FALSE);
    }

    INT todayY = 0, todayM = 0, todayD = 0;
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        todayY = st.wYear; todayM = st.wMonth; todayD = st.wDay;
    }
    INT selY = 0, selM = 0, selD = 0;
    BOOL hasSel = DateParseYmd(u->prop.calDate, &selY, &selM, &selD);

    INT cellTop = wy + weekH;
    for (INT row = 0; row < CAL_ROWS; row++)
    {
        INT rowTop = cellTop + row * rowH;
        INT weekNo = 0;
        BOOL hasWeekNo = FALSE;
        for (INT col = 0; col < 7; col++)
        {
            INT idx = row * 7 + col;
            INT cy = 0, cm = 0, cd = 0;
            CalendarCellDate(u, idx, &cy, &cm, &cd);
            if (col == 0)
            {
                INT ty = 0, tm = 0, td = 0;
                DateCivilFromDays(DateDaysFromCivil(cy, cm, cd) + (0 - DateWeekdayMon(cy, cm, cd)), &ty, &tm, &td);
                INT wd = DateWeekdayMon(ty, tm, td);
                INT thu = DateDaysFromCivil(ty, tm, td) + (3 - wd);
                INT wy2 = 0, wm2 = 0, wd2 = 0;
                DateCivilFromDays(thu, &wy2, &wm2, &wd2);
                weekNo = (thu - DateDaysFromCivil(wy2, 1, 1)) / 7 + 1;
                hasWeekNo = TRUE;
            }

            BOOL inMonth = (cy == y && cm == m);
            BOOL isToday = (cy == todayY && cm == todayM && cd == todayD);
            BOOL isSel = hasSel && cy == selY && cm == selM && cd == selD;

            RECT cr = { x0 + col * dayW, rowTop, x0 + (col + 1) * dayW, rowTop + rowH };
            if (isSel)
            {
                INT r = (dayW < rowH ? dayW : rowH) / 2 - 2;
                if (r < 4) r = 4;
                INT cx = (cr.left + cr.right) / 2;
                INT cyc = (cr.top + cr.bottom) / 2;
                HBRUSH br = CreateSolidBrush(accent);
                HGDIOBJ ob = SelectObject(dc, br);
                HPEN np = CreatePen(PS_SOLID, 1, accent);
                HGDIOBJ op = SelectObject(dc, np);
                Ellipse(dc, cx - r, cyc - r, cx + r, cyc + r);
                SelectObject(dc, ob);
                SelectObject(dc, op);
                DeleteObject(br);
                DeleteObject(np);
            }
            else if (isToday && u->prop.calShowToday)
            {
                INT r = (dayW < rowH ? dayW : rowH) / 2 - 2;
                if (r < 4) r = 4;
                INT cx = (cr.left + cr.right) / 2;
                INT cyc = (cr.top + cr.bottom) / 2;
                HPEN np = CreatePen(PS_SOLID, 1, accent);
                HGDIOBJ op = SelectObject(dc, np);
                HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
                Ellipse(dc, cx - r, cyc - r, cx + r, cyc + r);
                SelectObject(dc, ob);
                SelectObject(dc, op);
                DeleteObject(np);
            }

            char num[8];
            sprintf_s(num, sizeof(num), "%d", cd);
            COLORREF fg = isSel ? RGB(255, 255, 255)
                                : (inMonth ? u->prop.fg : MixColor(u->prop.fg, RGB(255, 255, 255), 78));
            DrawTextIn(dc, cr, num, fg, fBody, FALSE);
        }

        if (hasWeekNo && weekW > 0)
        {
            char wn[8];
            sprintf_s(wn, sizeof(wn), "%d", weekNo);
            RECT wr = { rc.left, rowTop, rc.left + weekW, rowTop + rowH };
            DrawTextIn(dc, wr, wn, muted, fSmall, FALSE);
        }
    }

    DeleteObject(fHead);
    DeleteObject(fBody);
    DeleteObject(fSmall);
}

static void PaintWindow(CUnit* u, HDC dc, const RECT& rc)
{
    INT radius = u->prop.radius;

    if (u->prop.effect == EF_SHADOW)
    {
        HBRUSH sh = CreateSolidBrush(RGB(206, 210, 216));
        HPEN   sp = CreatePen(PS_SOLID, 1, RGB(206, 210, 216));
        HGDIOBJ ob = SelectObject(dc, sh);
        HGDIOBJ op = SelectObject(dc, sp);
        RoundRect(dc, rc.left + 5, rc.top + 5, rc.right + 4, rc.bottom + 4,
                  radius * 2, radius * 2);
        SelectObject(dc, ob);
        SelectObject(dc, op);
        DeleteObject(sh);
        DeleteObject(sp);
    }

    DrawSkin(dc, rc, u->prop.bg, u->prop.border, radius);

    if (u->prop.borderless)
        return;
    if (rc.bottom - rc.top < 44)
        return;

    RECT tb = { rc.left + 1, rc.top + 1, rc.right - 1, rc.top + 36 };
    HBRUSH titleBg = CreateSolidBrush(MixColor(u->prop.bg, RGB(255, 255, 255), 35));
    FillRect(dc, &tb, titleBg);
    DeleteObject(titleBg);

    HPEN line = CreatePen(PS_SOLID, 1, RGB(232, 232, 232));
    HGDIOBJ oldPen = SelectObject(dc, line);
    MoveToEx(dc, rc.left + 1, rc.top + 36, NULL);
    LineTo(dc, rc.right - 1, rc.top + 36);
    SelectObject(dc, oldPen);
    DeleteObject(line);

    HFONT font = MakeFont(14, TRUE);
    RECT textRc = { rc.left + 14, rc.top + 1, rc.right - 48, rc.top + 36 };
    DrawTextIn(dc, textRc, u->prop.title, u->prop.fg, font, TRUE);
    DeleteObject(font);

    RECT closeRc = { rc.right - 40, rc.top + 4, rc.right - 8, rc.top + 34 };
    HFONT closeFont = MakeFont(13, FALSE);
    DrawTextIn(dc, closeRc, "X", RGB(110, 110, 110), closeFont, FALSE);
    DeleteObject(closeFont);
}

static void PaintPanel(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);
}

static void PaintButton(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.bg;
    if (!u->prop.enabled)
        bg = MixColor(bg, RGB(190, 190, 190), 55);
    else if (u->pressed)
        bg = MixColor(bg, RGB(0, 0, 0), 18);
    else if (u->hover)
        bg = MixColor(bg, RGB(255, 255, 255), 12);

    DrawSkin(dc, rc, bg, u->prop.border, u->prop.radius);

    HFONT font = MakeFont(u->prop.fontSize, TRUE);
    COLORREF fg = u->prop.enabled ? u->prop.fg : MixColor(u->prop.fg, RGB(255, 255, 255), 35);
    RECT textRc = { rc.left + 6, rc.top, rc.right - 6, rc.bottom };
    DrawTextIn(dc, textRc, u->prop.text, fg, font, FALSE);
    DeleteObject(font);
}

// 布局组件：圆角面板 + 设计期网格提示
static void PaintLayout(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);

    if (u->kind == K_GROUP || u->kind == K_EXPAND)
    {
        RECT tr = rc;
        tr.left += u->prop.padding + 4;
        tr.right -= u->prop.padding;
        tr.top += u->prop.padding;
        tr.bottom = tr.top + u->prop.fontSize + 8;
        HFONT font = MakeFont(u->prop.fontSize, TRUE);
        DrawTextIn(dc, tr, u->prop.title, u->prop.fg, font, TRUE);
        DeleteObject(font);
    }

    if (u->kind != K_GRID)
        return;

    // 只做粗略预览：列数按逗号计数，等分虚线；真实尺寸由托管侧排版决定。
    INT cols = 1;
    const char* p = u->prop.gridCols;
    for (; p && *p; p++)
        if (*p == ',')
            cols++;
    if (cols < 1) cols = 1;
    if (cols > 12) cols = 12;

    RECT content = rc;
    InflateRect(&content, -u->prop.padding, -u->prop.padding);
    if (content.right - content.left < cols || content.bottom <= content.top)
        return;

    HPEN pen = CreatePen(PS_DOT, 1, MixColor(u->prop.border, RGB(0, 0, 0), 25));
    HGDIOBJ old = SelectObject(dc, pen);
    INT span = content.right - content.left;
    for (INT i = 1; i < cols; i++)
    {
        INT x = content.left + span * i / cols;
        MoveToEx(dc, x, content.top, NULL);
        LineTo(dc, x, content.bottom);
    }
    SelectObject(dc, old);
    DeleteObject(pen);
}

static void PaintShape(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF fill = u->prop.shapeFill;
    if (u->prop.shapeOpacity < 100)
        fill = MixColor(u->parentBg, fill, u->prop.shapeOpacity);
    COLORREF stroke = u->prop.shapeStroke;
    INT width = u->prop.shapeStrokeWidth;
    if (width < 1) width = 1;

    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, width, stroke);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);

    if (u->prop.shapeType == 1)
    {
        Ellipse(dc, rc.left, rc.top, rc.right, rc.bottom);
    }
    else if (u->prop.shapeType == 2)
    {
        INT x1 = rc.left, y1 = rc.top, x2 = rc.right, y2 = rc.bottom;
        if (u->prop.shapeLineDir == 1) { x1 = x2 = (rc.left + rc.right) / 2; }
        else if (u->prop.shapeLineDir == 2) { y1 = rc.bottom; y2 = rc.top; }
        else { y1 = y2 = (rc.top + rc.bottom) / 2; }
        MoveToEx(dc, x1, y1, NULL);
        LineTo(dc, x2, y2);
    }
    else
    {
        INT radius = u->prop.radius;
        if (radius > 0)
            RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
        else
            Rectangle(dc, rc.left, rc.top, rc.right, rc.bottom);
    }

    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void PaintDraw(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);

    RECT content = rc;
    content.left += 8;
    content.right -= 8;
    content.top += 8;
    content.bottom -= 8;

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, u->prop.fg);
    HFONT font = MakeFont(14, FALSE);
    HGDIOBJ oldFont = SelectObject(dc, font);
    const char* tip = "WPF 绘图板（需要 WPF 运行时才能绘制）";
    DrawTextA(dc, tip, -1, &content, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

static void PaintFlash(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);
    RECT content = rc;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, u->prop.fg);
    HFONT font = MakeFont(u->prop.fontSize > 0 ? u->prop.fontSize : 12, FALSE);
    HGDIOBJ oldFont = SelectObject(dc, font);
    const char* tip = "Flash 浏览器（需要 WPF + WebView2/IE）";
    DrawTextA(dc, tip, -1, &content, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

static void PaintTrans(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);
    RECT content = rc;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, u->prop.fg);
    HFONT font = MakeFont(u->prop.fontSize > 0 ? u->prop.fontSize : 12, FALSE);
    HGDIOBJ oldFont = SelectObject(dc, font);
    const char* tip = "变换控制器（需要 WPF 运行时）";
    DrawTextA(dc, tip, -1, &content, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

static void PaintAnim(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);
    RECT content = rc;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, u->prop.fg);
    HFONT font = MakeFont(u->prop.fontSize > 0 ? u->prop.fontSize : 12, FALSE);
    HGDIOBJ oldFont = SelectObject(dc, font);
    const char* tip = "动画控制器（需要 WPF 运行时）";
    DrawTextA(dc, tip, -1, &content, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

static void PaintChart(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);
    RECT content = rc;
    content.left += 10;
    content.right -= 10;
    content.top += 8;
    content.bottom -= 8;

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, u->prop.fg);
    HFONT font = MakeFont(u->prop.fontSize > 0 ? u->prop.fontSize : 12, TRUE);
    HGDIOBJ oldFont = SelectObject(dc, font);
    RECT titleRc = content;
    titleRc.bottom = titleRc.top + 24;
    if (u->prop.chartTitle[0] != 0)
        DrawTextA(dc, u->prop.chartTitle, -1, &titleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    SelectObject(dc, oldFont);
    DeleteObject(font);
    font = MakeFont(13, FALSE);
    oldFont = SelectObject(dc, font);
    SetTextColor(dc, RGB(140, 140, 140));
    RECT tip = content;
    tip.top += 28;
    const char* text = "WPF 图表（需要 WPF 运行时才能绘制）";
    DrawTextA(dc, text, -1, &tip, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

static void PaintStatusBar(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);
    RECT content = rc;
    INT pad = u->prop.padding > 0 ? u->prop.padding : 0;
    content.left += pad;
    content.right -= pad;
    content.top += pad;
    content.bottom -= pad;

    HFONT font = MakeFont(u->prop.fontSize, u->prop.fontBold);
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, u->prop.fg);

    WCHAR right[512] = { 0 };
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.statusRight, -1, right, 512);
    RECT rightRc = content;
    if (right[0] != 0)
    {
        SIZE sz;
        GetTextExtentPoint32W(dc, right, (int)wcslen(right), &sz);
        rightRc.left = rightRc.right - sz.cx;
        DrawTextW(dc, right, -1, &rightRc,
                  DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        content.right = rightRc.left - 8;
    }

    WCHAR left[1024] = { 0 };
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.text, -1, left, 1024);
    UINT fmt = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
    if (u->prop.textAlign == 1) fmt |= DT_CENTER;
    else if (u->prop.textAlign == 2) fmt |= DT_RIGHT;
    else fmt |= DT_LEFT;
    DrawTextW(dc, left, -1, &content, fmt);

    SelectObject(dc, oldFont);
    DeleteObject(font);
}

static void PaintNotify(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF accent = RGB(30, 111, 184);
    if (u->prop.notifyType == 1) accent = RGB(46, 139, 87);
    else if (u->prop.notifyType == 2) accent = RGB(230, 150, 30);
    else if (u->prop.notifyType == 3) accent = RGB(210, 60, 60);

    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);
    RECT bar = rc;
    bar.right = bar.left + 5;
    HBRUSH ab = CreateSolidBrush(accent);
    FillRect(dc, &bar, ab);
    DeleteObject(ab);

    INT pad = u->prop.padding > 0 ? u->prop.padding : 8;
    INT iconSize = 22;
    RECT icon = { rc.left + pad, rc.top + pad, rc.left + pad + iconSize, rc.top + pad + iconSize };
    HBRUSH ib = CreateSolidBrush(accent);
    FillRect(dc, &icon, ib);
    DeleteObject(ib);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    HFONT iconFont = MakeFont(14, TRUE);
    HGDIOBJ old = SelectObject(dc, iconFont);
    const WCHAR* glyph = L"i";
    if (u->prop.notifyType == 1) glyph = L"\u2713";
    else if (u->prop.notifyType == 2) glyph = L"!";
    else if (u->prop.notifyType == 3) glyph = L"\u00D7";
    DrawTextW(dc, glyph, -1, &icon, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, old);
    DeleteObject(iconFont);

    SetTextColor(dc, u->prop.fg);
    INT textLeft = icon.right + 8;
    INT textRight = rc.right - pad;
    if (u->prop.notifyClosable)
        textRight -= 22;

    WCHAR title[512] = { 0 };
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.title, -1, title, 512);
    HFONT titleFont = MakeFont(u->prop.fontSize, TRUE);
    old = SelectObject(dc, titleFont);
    RECT tr = { textLeft, rc.top + pad, textRight, rc.top + pad + 22 };
    DrawTextW(dc, title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, old);
    DeleteObject(titleFont);

    WCHAR body[1024] = { 0 };
    MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, u->prop.text, -1, body, 1024);
    HFONT bodyFont = MakeFont(u->prop.fontSize, FALSE);
    old = SelectObject(dc, bodyFont);
    RECT br = { textLeft, rc.top + pad + 22, textRight, rc.bottom - pad };
    DrawTextW(dc, body, -1, &br, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);
    SelectObject(dc, old);
    DeleteObject(bodyFont);

    if (u->prop.notifyClosable)
    {
        SetTextColor(dc, MixColor(u->prop.fg, u->prop.bg, 40));
        HFONT closeFont = MakeFont(14, FALSE);
        old = SelectObject(dc, closeFont);
        RECT cr = { rc.right - 26, rc.top + 4, rc.right - 6, rc.top + 24 };
        DrawTextW(dc, L"\u00D7", -1, &cr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, old);
        DeleteObject(closeFont);
    }
}

#define TOOLBAR_MAX_ITEMS 32

static INT ToolbarParse(CUnit* u, char texts[TOOLBAR_MAX_ITEMS][128],
                        BOOL checked[TOOLBAR_MAX_ITEMS],
                        BOOL enabled[TOOLBAR_MAX_ITEMS],
                        BOOL sep[TOOLBAR_MAX_ITEMS])
{
    if (u == NULL)
        return 0;
    char copy[4096] = { 0 };
    CopyApiText(copy, sizeof(copy), u->prop.text);
    INT count = 0;
    char* line = copy;
    while (line != NULL && *line && count < TOOLBAR_MAX_ITEMS)
    {
        char* next = strchr(line, '\n');
        if (next != NULL) *next = 0;
        Trim(line);
        if (line[0] == 0)
        {
            line = next ? next + 1 : NULL;
            continue;
        }

        sep[count] = FALSE;
        checked[count] = FALSE;
        enabled[count] = TRUE;
        texts[count][0] = 0;

        if (strcmp(line, "-") == 0 || strcmp(line, "--") == 0)
        {
            sep[count] = TRUE;
        }
        else
        {
            char* item = line;
            while (*item == '*' || *item == '#')
            {
                if (*item == '*') checked[count] = TRUE;
                if (*item == '#') enabled[count] = FALSE;
                item++;
            }
            if (*item == '@')
            {
                char* bar = strchr(item, '|');
                if (bar != NULL && bar[1] != 0)
                    item = bar + 1;
            }
            lstrcpynA(texts[count], item, 128);
        }
        count++;
        line = next ? next + 1 : NULL;
    }
    return count;
}

BOOL ToolbarItemText(CUnit* u, INT index, char* out, size_t cap)
{
    if (out == NULL || cap == 0)
        return FALSE;
    out[0] = 0;
    char texts[TOOLBAR_MAX_ITEMS][128];
    BOOL checked[TOOLBAR_MAX_ITEMS], enabled[TOOLBAR_MAX_ITEMS], sep[TOOLBAR_MAX_ITEMS];
    ZeroMemory(texts, sizeof(texts));
    INT n = ToolbarParse(u, texts, checked, enabled, sep);
    if (index < 0 || index >= n)
        return FALSE;
    lstrcpynA(out, texts[index], (int)cap);
    return TRUE;
}

static INT ToolbarLayout(CUnit* u, HDC dc, RECT rects[TOOLBAR_MAX_ITEMS],
                         char texts[TOOLBAR_MAX_ITEMS][128],
                         BOOL enabled[TOOLBAR_MAX_ITEMS],
                         BOOL sep[TOOLBAR_MAX_ITEMS])
{
    BOOL checked[TOOLBAR_MAX_ITEMS];
    ZeroMemory(texts, sizeof(char) * TOOLBAR_MAX_ITEMS * 128);
    INT n = ToolbarParse(u, texts, checked, enabled, sep);
    if (n <= 0) return 0;

    RECT rc;
    GetClientRect(u->hwnd, &rc);
    INT pad = u->prop.padding > 0 ? u->prop.padding : 0;
    INT space = u->prop.toolSpacing;
    HFONT font = MakeFont(u->prop.fontSize, u->prop.fontBold);
    HGDIOBJ old = SelectObject(dc, font);

    INT x = rc.left + pad;
    INT y = rc.top + pad;
    for (INT i = 0; i < n; i++)
    {
        INT w, h;
        if (sep[i])
        {
            w = u->prop.toolOrient ? rc.right - rc.left - pad * 2 : 8;
            h = u->prop.toolOrient ? 8 : rc.bottom - rc.top - pad * 2;
        }
        else
        {
            SIZE sz = { 0, 0 };
            WCHAR wide[128] = { 0 };
            MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, texts[i], -1, wide, 128);
            GetTextExtentPoint32W(dc, wide, (int)wcslen(wide), &sz);
            w = sz.cx + 16;
            h = u->prop.fontSize + 14;
        }
        rects[i].left = x;
        rects[i].top = y;
        rects[i].right = x + w;
        rects[i].bottom = y + h;

        if (u->prop.toolOrient)
            y += h + space;
        else
            x += w + space;
    }

    SelectObject(dc, old);
    DeleteObject(font);
    return n;
}

INT ToolbarHitTest(CUnit* u, INT x, INT y)
{
    if (u == NULL || u->kind != K_TOOLBAR)
        return -1;
    HDC dc = GetDC(u->hwnd);
    if (dc == NULL) return -1;
    RECT rects[TOOLBAR_MAX_ITEMS];
    char texts[TOOLBAR_MAX_ITEMS][128];
    BOOL enabled[TOOLBAR_MAX_ITEMS], sep[TOOLBAR_MAX_ITEMS];
    INT n = ToolbarLayout(u, dc, rects, texts, enabled, sep);
    ReleaseDC(u->hwnd, dc);
    for (INT i = 0; i < n; i++)
    {
        if (sep[i] || !enabled[i]) continue;
        if (x >= rects[i].left && x < rects[i].right &&
            y >= rects[i].top && y < rects[i].bottom)
            return i;
    }
    return -1;
}

static void PaintToolbar(CUnit* u, HDC dc, const RECT& rc)
{
    DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.radius);

    RECT rects[TOOLBAR_MAX_ITEMS];
    char texts[TOOLBAR_MAX_ITEMS][128];
    BOOL enabled[TOOLBAR_MAX_ITEMS], sep[TOOLBAR_MAX_ITEMS];
    INT n = ToolbarLayout(u, dc, rects, texts, enabled, sep);
    if (n <= 0) return;

    HFONT font = MakeFont(u->prop.fontSize, u->prop.fontBold);
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);

    for (INT i = 0; i < n; i++)
    {
        if (sep[i])
        {
            if (u->prop.toolOrient)
            {
                MoveToEx(dc, rects[i].left, (rects[i].top + rects[i].bottom) / 2, NULL);
                LineTo(dc, rects[i].right, (rects[i].top + rects[i].bottom) / 2);
            }
            else
            {
                MoveToEx(dc, (rects[i].left + rects[i].right) / 2, rects[i].top, NULL);
                LineTo(dc, (rects[i].left + rects[i].right) / 2, rects[i].bottom);
            }
            continue;
        }

        SetTextColor(dc, enabled[i] ? u->prop.fg : MixColor(u->prop.fg, u->prop.bg, 55));
        WCHAR wide[256] = { 0 };
        if (u->prop.toolShowText)
            MultiByteToWideChar(g_utf8Mode ? CP_UTF8 : 936, 0, texts[i], -1, wide, 256);
        RECT tr = rects[i];
        DrawTextW(dc, wide, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    SelectObject(dc, old);
    DeleteObject(font);
}

static void PaintMenu(CUnit* u, HDC dc, const RECT& rc)
{
    if (u != NULL && u->prop.menuMode != 0)
        return;   // 右键菜单模式：组件本身不绘制，由 WPF ContextMenu 显示

    DrawSkin(dc, rc, u->prop.menuBg, MixColor(u->prop.menuBg, RGB(0, 0, 0), 8),
             u->prop.menuRadius);

    INT xs[MENU_MAX_ITEMS];
    INT ws[MENU_MAX_ITEMS];
    INT n = MenuLayout(u, dc, xs, ws, MENU_MAX_ITEMS);

    char items[MENU_MAX_ITEMS][MENU_ITEM_CAP];
    ZeroMemory(items, sizeof(items));
    ParseItems(u, items);

    for (INT i = 0; i < n; i++)
    {
        RECT ir = { xs[i], rc.top + 4, xs[i] + ws[i], rc.bottom - 4 };
        if (u->hoverIndex == i)
        {
            HBRUSH hl = CreateSolidBrush(RGB(229, 241, 251));
            HGDIOBJ old = SelectObject(dc, hl);
            HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
            RoundRect(dc, ir.left, ir.top, ir.right, ir.bottom, 10, 10);
            SelectObject(dc, oldPen);
            SelectObject(dc, old);
            DeleteObject(hl);
        }
    }

    HFONT font = MakeFont(u->prop.menuFontSize, FALSE);
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, u->prop.menuFg);

    for (INT i = 0; i < n; i++)
    {
        RECT ir = { xs[i] + 14, rc.top, xs[i] + ws[i] - 14, rc.bottom };
        DrawTextMode(dc, items[i], &ir,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }

    SelectObject(dc, oldFont);
    DeleteObject(font);
}

static void PaintTabs(CUnit* u, HDC dc, const RECT& rc)
{
    char items[32][128];
    ZeroMemory(items, sizeof(items));
    INT n = ParseTabs(u, items);

    COLORREF pageBg = u->prop.tabDefaultColors ? RGB(255, 255, 255) : u->prop.tabPageBg;
    COLORREF hdrBg  = u->prop.tabDefaultColors ? RGB(240, 240, 240) : u->prop.tabHeaderBg;
    COLORREF selBg  = u->prop.tabDefaultColors ? RGB(255, 255, 255) : u->prop.tabHeaderSel;
    COLORREF fg     = u->prop.tabDefaultColors ? RGB(64, 64, 64)    : u->prop.tabHeaderFg;

    DrawSkin(dc, rc, pageBg, u->prop.border, u->prop.radius);
    if (u->prop.tabHideHeader)
        return;

    INT pad = u->prop.padding;
    INT hdr = 30;
    INT pos = u->prop.tabHeaderPos;
    RECT strip = rc;
    BOOL vert = (pos == 2 || pos == 3);
    if (!vert)
    {
        strip.top = (pos == 0) ? rc.top + pad : rc.bottom - pad - hdr;
        strip.bottom = strip.top + hdr;
    }
    else
    {
        strip.left = (pos == 2) ? rc.left + pad : rc.right - pad - hdr;
        strip.right = strip.left + hdr;
    }
    HBRUSH hb = CreateSolidBrush(hdrBg);
    FillRect(dc, &strip, hb);
    DeleteObject(hb);

    HFONT font = MakeFont(u->prop.fontSize, FALSE);
    for (INT i = 0; i < n; i++)
    {
        RECT tr = strip;
        if (!vert)
        {
            INT span = strip.right - strip.left;
            tr.left = strip.left + span * i / n;
            tr.right = strip.left + span * (i + 1) / n;
        }
        else
        {
            INT span = strip.bottom - strip.top;
            tr.top = strip.top + span * i / n;
            tr.bottom = strip.top + span * (i + 1) / n;
        }
        if (i == u->prop.tabIndex)
        {
            HBRUSH sb = CreateSolidBrush(selBg);
            FillRect(dc, &tr, sb);
            DeleteObject(sb);
        }
        DrawTextIn(dc, tr, items[i], fg, font, FALSE);
    }
    DeleteObject(font);
}

static void PaintEdit(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    RECT tr = rc;
    INT inset = u->prop.padding + (u->prop.labelBorderless ? 0 : u->prop.labelBorderWidth);
    tr.left += inset;
    tr.right -= inset;
    if (tr.right < tr.left)
        tr.right = tr.left;

    const char* text = u->prop.text;
    COLORREF color = u->prop.fg;
    if (text[0] == 0)
    {
        text = u->prop.editHint[0] != 0 ? u->prop.editHint : "编辑框";
        color = RGB(160, 160, 160);
    }

    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    DrawTextIn(dc, tr, text, color, f, TRUE);
    DeleteObject(f);
}

static void PaintPassword(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    RECT tr = rc;
    INT inset = u->prop.padding + (u->prop.labelBorderless ? 0 : u->prop.labelBorderWidth);
    tr.left += inset;
    tr.right -= inset;
    if (tr.right < tr.left)
        tr.right = tr.left;

    const char* text = u->prop.text;
    COLORREF color = u->prop.fg;
    if (text[0] == 0)
    {
        text = u->prop.editHint[0] != 0 ? u->prop.editHint : "密码框";
        color = RGB(160, 160, 160);
    }
    else
    {
        // 只画掩码，不画真实密码
        static char bullets[64];
        const char* dot = "●";
        size_t dl = strlen(dot);
        size_t n = strlen(text);
        if (n > 20) n = 20;
        size_t o = 0;
        for (size_t i = 0; i < n && o + dl < sizeof(bullets); i++)
        {
            memcpy(bullets + o, dot, dl);
            o += dl;
        }
        bullets[o] = 0;
        text = bullets;
    }

    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    DrawTextIn(dc, tr, text, color, f, TRUE);
    DeleteObject(f);
}

static void PaintRichText(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    RECT tr = rc;
    INT inset = u->prop.padding + (u->prop.labelBorderless ? 0 : u->prop.labelBorderWidth);
    tr.left += inset;
    tr.right -= inset;
    tr.top += inset;
    tr.bottom -= inset;
    if (tr.right < tr.left) tr.right = tr.left;
    if (tr.bottom < tr.top) tr.bottom = tr.top;

    const char* text = u->prop.text;
    COLORREF color = u->prop.fg;
    if (text[0] == 0)
    {
        text = u->prop.editHint[0] != 0 ? u->prop.editHint : "富文本框";
        color = RGB(160, 160, 160);
    }

    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    HGDIOBJ old = SelectObject(dc, f);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    UINT fmt = DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL;
    DrawTextMode(dc, text, &tr, fmt);
    SelectObject(dc, old);
    DeleteObject(f);
}

static void PaintCheck(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    INT pad = u->prop.padding;
    INT box = 14;
    RECT br = { rc.left + pad, rc.top + (rc.bottom - rc.top - box) / 2,
                rc.left + pad + box, rc.top + (rc.bottom - rc.top - box) / 2 + box };
    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(dc, &br, white);
    DeleteObject(white);
    HPEN pen = CreatePen(PS_SOLID, 1, u->prop.fg);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc, br.left, br.top, NULL); LineTo(dc, br.right - 1, br.top);
    LineTo(dc, br.right - 1, br.bottom - 1); LineTo(dc, br.left, br.bottom - 1);
    LineTo(dc, br.left, br.top);
    if (u->prop.checkedState)
    {
        MoveToEx(dc, br.left + 3, br.top + 7, NULL);
        LineTo(dc, br.left + 6, br.top + 10);
        LineTo(dc, br.right - 3, br.top + 3);
    }
    SelectObject(dc, old);
    DeleteObject(pen);

    RECT tr = { br.right + 6, rc.top, rc.right - pad, rc.bottom };
    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    DrawTextIn(dc, tr, u->prop.text, u->prop.fg, f, TRUE);
    DeleteObject(f);
}

static void PaintRadio(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    INT pad = u->prop.padding;
    INT box = 14;
    RECT br = { rc.left + pad, rc.top + (rc.bottom - rc.top - box) / 2,
                rc.left + pad + box, rc.top + (rc.bottom - rc.top - box) / 2 + box };
    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH fgBrush = CreateSolidBrush(u->prop.fg);
    HGDIOBJ old = SelectObject(dc, white);
    Ellipse(dc, br.left, br.top, br.right, br.bottom);
    SelectObject(dc, fgBrush);
    if (u->prop.checkedState)
        Ellipse(dc, br.left + 4, br.top + 4, br.right - 4, br.bottom - 4);
    SelectObject(dc, old);
    DeleteObject(white);
    DeleteObject(fgBrush);

    RECT tr = { br.right + 6, rc.top, rc.right - pad, rc.bottom };
    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    DrawTextIn(dc, tr, u->prop.text, u->prop.fg, f, TRUE);
    DeleteObject(f);
}

static void PaintToggle(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.checkedState ? u->prop.checkedBg : u->prop.bg;
    COLORREF fg = u->prop.checkedState ? u->prop.checkedFg : u->prop.fg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);
    INT pad = u->prop.padding;
    RECT tr = { rc.left + pad, rc.top, rc.right - pad, rc.bottom };
    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    DrawTextIn(dc, tr, u->prop.text, fg, f, TRUE);
    DeleteObject(f);
}

static void PaintCombo(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    char text[256] = { 0 };
    if (u->prop.comboEditable && u->prop.text[0])
        lstrcpynA(text, u->prop.text, sizeof(text));
    else
    {
        char items[512];
        lstrcpynA(items, u->prop.comboItems, sizeof(items));
        char* line = items;
        INT index = 0;
        while (line && *line)
        {
            char* next = strchr(line, '\n');
            if (next) *next = 0;
            size_t n = strlen(line);
            while (n > 0 && line[n - 1] == '\r') line[--n] = 0;
            if (index == u->prop.selectedIndex) { lstrcpynA(text, line, sizeof(text)); break; }
            index++;
            line = next ? next + 1 : NULL;
        }
    }

    INT pad = u->prop.padding;
    RECT tr = { rc.left + pad + 2, rc.top, rc.right - 26, rc.bottom };
    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    DrawTextIn(dc, tr, text, u->prop.fg, f, TRUE);
    DeleteObject(f);

    INT cx = rc.right - 16, cy = (rc.top + rc.bottom) / 2;
    POINT pts[3] = { { cx - 5, cy - 2 }, { cx + 5, cy - 2 }, { cx, cy + 4 } };
    HBRUSH brush = CreateSolidBrush(u->prop.fg);
    HGDIOBJ old = SelectObject(dc, brush);
    Polygon(dc, pts, 3);
    SelectObject(dc, old);
    DeleteObject(brush);
}

static void PaintNumber(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    char text[64] = { 0 };
    sprintf_s(text, sizeof(text), "%.*f", u->prop.numberDecimals, u->prop.numberValue);
    INT pad = u->prop.padding;
    RECT tr = { rc.left + pad + 2, rc.top, rc.right - 20, rc.bottom };
    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    DrawTextIn(dc, tr, text, u->prop.fg, f, TRUE);
    DeleteObject(f);

    INT cx = rc.right - 10, cy = (rc.top + rc.bottom) / 2;
    POINT up[3] = { { cx - 4, cy - 2 }, { cx + 4, cy - 2 }, { cx, cy - 8 } };
    POINT dn[3] = { { cx - 4, cy + 2 }, { cx + 4, cy + 2 }, { cx, cy + 8 } };
    HBRUSH brush = CreateSolidBrush(u->prop.fg);
    HGDIOBJ old = SelectObject(dc, brush);
    Polygon(dc, up, 3);
    Polygon(dc, dn, 3);
    SelectObject(dc, old);
    DeleteObject(brush);
}

static void PaintSlider(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    double range = u->prop.sliderMax - u->prop.sliderMin;
    double ratio = range > 0 ? (u->prop.sliderValue - u->prop.sliderMin) / range : 0;
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;

    RECT tr = rc;
    InflateRect(&tr, -12, -12);
    HBRUSH back = CreateSolidBrush(RGB(210, 210, 210));
    FillRect(dc, &tr, back);
    DeleteObject(back);

    RECT fill = tr;
    if (u->prop.sliderOrient == 0)
        fill.right = tr.left + (LONG)((tr.right - tr.left) * ratio);
    else
        fill.top = tr.bottom - (LONG)((tr.bottom - tr.top) * ratio);
    HBRUSH accent = CreateSolidBrush(u->prop.fg);
    FillRect(dc, &fill, accent);
    DeleteObject(accent);

    INT cx = u->prop.sliderOrient == 0
        ? tr.left + (INT)((tr.right - tr.left) * ratio)
        : (tr.left + tr.right) / 2;
    INT cy = u->prop.sliderOrient == 0
        ? (tr.top + tr.bottom) / 2
        : tr.bottom - (INT)((tr.bottom - tr.top) * ratio);
    HBRUSH thumb = CreateSolidBrush(RGB(255, 255, 255));
    HGDIOBJ old = SelectObject(dc, thumb);
    Ellipse(dc, cx - 8, cy - 8, cx + 8, cy + 8);
    SelectObject(dc, old);
    DeleteObject(thumb);

    if (u->prop.sliderShowValue)
    {
        char buf[32];
        sprintf_s(buf, sizeof(buf), "%.3f", u->prop.sliderValue);
        RECT vr = rc;
        vr.left += 6;
        HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
        DrawTextIn(dc, vr, buf, u->prop.fg, f, TRUE);
        DeleteObject(f);
    }
}

static void PaintProgress(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    double range = u->prop.progressMax - u->prop.progressMin;
    double ratio = range > 0 ? (u->prop.progressValue - u->prop.progressMin) / range : 0;
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;

    RECT inner = rc;
    InflateRect(&inner, -3, -3);
    RECT fill = inner;
    if (u->prop.progressOrient == 0)
        fill.right = inner.left + (LONG)((inner.right - inner.left) * ratio);
    else
        fill.top = inner.bottom - (LONG)((inner.bottom - inner.top) * ratio);
    HBRUSH accent = CreateSolidBrush(u->prop.fg);
    FillRect(dc, &fill, accent);
    DeleteObject(accent);

    if (u->prop.progressShowText)
    {
        char buf[32];
        sprintf_s(buf, sizeof(buf), "%.0f%%", ratio * 100);
        HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
        DrawTextIn(dc, rc, buf, RGB(31, 31, 31), f, TRUE);
        DeleteObject(f);
    }
}

static void PaintImageBox(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    bool drawn = false;
    if (u->prop.imageSource[0])
    {
        char path[520];
        lstrcpynA(path, u->prop.imageSource, sizeof(path));
        if (lstrlenA(path) > 4 && lstrcmpiA(path + lstrlenA(path) - 4, ".bmp") == 0)
        {
            HBITMAP bmp = (HBITMAP)LoadImageA(NULL, path, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
            if (bmp != NULL)
            {
                HDC mem = CreateCompatibleDC(dc);
                HGDIOBJ old = SelectObject(mem, bmp);
                BITMAP bm;
                GetObject(bmp, sizeof(bm), &bm);
                SetStretchBltMode(dc, HALFTONE);
                StretchBlt(dc, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
                           mem, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
                SelectObject(mem, old);
                DeleteDC(mem);
                DeleteObject(bmp);
                drawn = true;
            }
        }
    }
    if (!drawn)
    {
        HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
        DrawTextIn(dc, rc, "图片框", RGB(140, 140, 140), f, TRUE);
        DeleteObject(f);
    }
}

static void PaintLink(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);
    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    DrawTextIn(dc, rc, u->prop.text[0] ? u->prop.text : "超链接", u->prop.fg, f, TRUE);
    DeleteObject(f);
}

static void PaintTip(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);
    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    RECT tr = rc;
    tr.left += u->prop.padding;
    tr.right -= u->prop.padding;
    DrawTextIn(dc, tr, u->prop.text[0] ? u->prop.text : "提示", u->prop.fg, f, TRUE);
    DeleteObject(f);
}

static void PaintSeparator(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    FillRect(dc, &rc, GetSysColorBrush(COLOR_WINDOW));
    if (!u->prop.labelTransparent)
    {
        HBRUSH b = CreateSolidBrush(bg);
        FillRect(dc, &rc, b);
        DeleteObject(b);
    }
    HBRUSH line = CreateSolidBrush(u->prop.sepColor);
    RECT lr = rc;
    if (u->prop.sepOrient == 1)
    {
        int cx = (rc.left + rc.right) / 2;
        int half = u->prop.sepThickness / 2;
        lr.left = cx - half;
        lr.right = lr.left + u->prop.sepThickness;
    }
    else
    {
        int cy = (rc.top + rc.bottom) / 2;
        int half = u->prop.sepThickness / 2;
        lr.top = cy - half;
        lr.bottom = lr.top + u->prop.sepThickness;
    }
    FillRect(dc, &lr, line);
    DeleteObject(line);
}

// 面板模式的布局：色块格子 + 右侧预览/两个图标按钮（屏幕取色、系统调色板）。
INT ColorPanelLayout(CUnit* u, const RECT& rc, RECT cells[16],
                     RECT* pickBtn, RECT* sysBtn, RECT* preview)
{
    const INT pad = 8;
    const INT cell = 24;
    COLORREF pal[16];
    INT n = ColorPickerPalette(u, pal, 16);

    for (INT i = 0; i < n && i < 16; i++)
    {
        INT x = rc.left + pad + (i % 8) * cell;
        INT y = rc.top + pad + (i / 8) * cell;
        RECT r = { x, y, x + 20, y + 20 };
        cells[i] = r;
    }

    INT w = rc.right - rc.left;
    INT bx = rc.left + pad + 8 * cell + 6;
    if (bx + 64 > rc.right - pad)
        bx = rc.right - pad - 64;
    if (bx < rc.left + pad)
        bx = rc.left + pad;

    if (preview != NULL)
    {
        RECT r = { bx, rc.top + pad, bx + 64, rc.top + pad + 26 };
        *preview = r;
    }
    if (pickBtn != NULL)
    {
        RECT r = { bx, rc.top + pad + 44, bx + 28, rc.top + pad + 68 };
        *pickBtn = r;
    }
    if (sysBtn != NULL)
    {
        RECT r = { bx + 32, rc.top + pad + 44, bx + 60, rc.top + pad + 68 };
        *sysBtn = r;
    }
    return n;
}

static void PaintColorIconCrosshair(HDC dc, const RECT& r, COLORREF color)
{
    INT cx = (r.left + r.right) / 2;
    INT cy = (r.top + r.bottom) / 2;
    INT rad = (r.right - r.left) / 2 - 6;
    if (rad < 3) rad = 3;
    HPEN pen = CreatePen(PS_SOLID, 2, color);
    HGDIOBJ old = SelectObject(dc, pen);
    Ellipse(dc, cx - rad, cy - rad, cx + rad, cy + rad);
    MoveToEx(dc, cx, r.top + 2, NULL);
    LineTo(dc, cx, cy - rad - 1);
    MoveToEx(dc, cx, cy + rad + 1, NULL);
    LineTo(dc, cx, r.bottom - 2);
    MoveToEx(dc, r.left + 2, cy, NULL);
    LineTo(dc, cx - rad - 1, cy);
    MoveToEx(dc, cx + rad + 1, cy, NULL);
    LineTo(dc, r.right - 2, cy);
    SelectObject(dc, old);
    DeleteObject(pen);
}

static void PaintColorIconGrid(HDC dc, const RECT& r, COLORREF color)
{
    INT pad = 6;
    INT w = (r.right - r.left) - pad * 2;
    INT h = (r.bottom - r.top) - pad * 2;
    INT gap = 3;
    INT bw = (w - gap) / 2;
    INT bh = (h - gap) / 2;
    HBRUSH b = CreateSolidBrush(color);
    RECT r1 = { r.left + pad, r.top + pad, r.left + pad + bw, r.top + pad + bh };
    RECT r2 = { r1.right + gap, r1.top, r1.right + gap + bw, r1.top + bh };
    RECT r3 = { r1.left, r1.bottom + gap, r1.right, r1.bottom + gap + bh };
    RECT r4 = { r2.left, r3.top, r2.right, r3.bottom };
    FillRect(dc, &r1, b);
    FillRect(dc, &r2, b);
    FillRect(dc, &r3, b);
    FillRect(dc, &r4, b);
    DeleteObject(b);
}

static void PaintColorPicker(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    char hex[16];
    sprintf_s(hex, sizeof(hex), "#%02X%02X%02X",
              GetRValue(u->prop.colorValue), GetGValue(u->prop.colorValue), GetBValue(u->prop.colorValue));

    if (u->prop.colorPanelMode)
    {
        RECT cells[16], pickBtn, sysBtn, preview;
        INT n = ColorPanelLayout(u, rc, cells, &pickBtn, &sysBtn, &preview);
        COLORREF pal[16];
        ColorPickerPalette(u, pal, 16);
        for (INT i = 0; i < n && i < 16; i++)
        {
            HBRUSH b = CreateSolidBrush(pal[i]);
            FillRect(dc, &cells[i], b);
            DeleteObject(b);
            FrameRect(dc, &cells[i], (HBRUSH)GetStockObject(GRAY_BRUSH));
        }

        HBRUSH pb = CreateSolidBrush(u->prop.colorValue);
        FillRect(dc, &preview, pb);
        DeleteObject(pb);
        FrameRect(dc, &preview, (HBRUSH)GetStockObject(GRAY_BRUSH));

        HFONT f = MakeFont(u->prop.fontSize, 0);
        RECT tr = { preview.left, preview.bottom + 2, preview.right, preview.bottom + 16 };
        DrawTextIn(dc, tr, hex, u->prop.fg, f, FALSE);
        DeleteObject(f);

        COLORREF iconColor = MixColor(u->prop.fg, RGB(255, 255, 255), 20);
        PaintColorIconCrosshair(dc, pickBtn, iconColor);
        PaintColorIconGrid(dc, sysBtn, iconColor);
        return;
    }

    INT pad = u->prop.padding;
    INT size = rc.bottom - rc.top - pad * 2;
    if (size > 40) size = 40;
    if (size < 8) size = 8;
    RECT sw = { rc.left + pad, rc.top + pad, rc.left + pad + size, rc.bottom - pad };

    HBRUSH b = CreateSolidBrush(u->prop.colorValue);
    HPEN p = CreatePen(PS_SOLID, 1, MixColor(u->prop.colorValue, RGB(0, 0, 0), 30));
    HGDIOBJ ob = SelectObject(dc, b);
    HGDIOBJ op = SelectObject(dc, p);
    RoundRect(dc, sw.left, sw.top, sw.right, sw.bottom, 8, 8);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(b);
    DeleteObject(p);

    HFONT f = MakeFont(u->prop.fontSize, 0);
    RECT tr = { sw.right + 8, rc.top, rc.right - pad - 18, rc.bottom };
    DrawTextIn(dc, tr, hex, u->prop.fg, f, TRUE);
    RECT ar = { rc.right - pad - 16, rc.top, rc.right - pad, rc.bottom };
    DrawTextIn(dc, ar, "...", MixColor(u->prop.fg, RGB(255, 255, 255), 45), f, TRUE);
    DeleteObject(f);
}

static void PaintDate(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);
    HFONT f = MakeFont(u->prop.fontSize, 0);
    RECT tr = rc;
    tr.left += u->prop.padding;
    tr.right -= u->prop.padding;
    DrawTextIn(dc, tr, u->prop.dateText, u->prop.fg, f, TRUE);
    RECT ar = rc;
    ar.left = ar.right - 18;
    DrawTextIn(dc, ar, "v", u->prop.fg, f, TRUE);
    DeleteObject(f);
}

static void PaintLoading(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);

    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int cx = rc.left + w / 2;
    int cy = rc.top + h / 2;
    int R = u->prop.spinRadius > 0 ? u->prop.spinRadius : (w < h ? w : h) / 3;
    if (R < 4) R = 4;
    int lw = u->prop.spinWidth > 0 ? u->prop.spinWidth : 3;
    if (lw > R * 2) lw = R * 2;
    if (lw < 1) lw = 1;

    if (u->prop.spinStyle == 1)
    {
        for (int i = 0; i < 8; i++)
        {
            double ang = (u->spinAngle + i * 45) * 3.141592653589793 / 180.0;
            int x = cx + (int)(cos(ang) * R);
            int y = cy - (int)(sin(ang) * R);
            int rr = lw + 1;
            HBRUSH b = CreateSolidBrush(MixColor(bg, u->prop.fg, 25 + i * 9));
            HGDIOBJ old = SelectObject(dc, b);
            Ellipse(dc, x - rr, y - rr, x + rr, y + rr);
            SelectObject(dc, old);
            DeleteObject(b);
        }
    }
    else if (u->prop.spinStyle == 2)
    {
        for (int i = 0; i < 3; i++)
        {
            int rr = R - i * (R / 4);
            if (rr < 4) break;
            HPEN pen = CreatePen(PS_SOLID, lw, MixColor(u->prop.fg, bg, 20 + i * 28));
            HGDIOBJ old = SelectObject(dc, pen);
            HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
            Ellipse(dc, cx - rr, cy - rr, cx + rr, cy + rr);
            SelectObject(dc, oldBrush);
            SelectObject(dc, old);
            DeleteObject(pen);
        }
    }
    else
    {
        double a1 = u->spinAngle * 3.141592653589793 / 180.0;
        double a2 = (u->spinAngle + 270) * 3.141592653589793 / 180.0;
        int x1 = cx + (int)(cos(a1) * R);
        int y1 = cy - (int)(sin(a1) * R);
        int x2 = cx + (int)(cos(a2) * R);
        int y2 = cy - (int)(sin(a2) * R);
        HPEN pen = CreatePen(PS_SOLID, lw, u->prop.fg);
        HGDIOBJ old = SelectObject(dc, pen);
        SetArcDirection(dc, AD_CLOCKWISE);
        Arc(dc, cx - R, cy - R, cx + R, cy + R, x1, y1, x2, y2);
        SelectObject(dc, old);
        DeleteObject(pen);
    }
}

static void PaintListBox(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    COLORREF border = u->prop.labelBorderless ? bg : u->prop.border;
    DrawSkin(dc, rc, bg, border, u->prop.radius);
    HFONT f = MakeFont(u->prop.fontSize, u->prop.fontBold);
    HGDIOBJ old = SelectObject(dc, f);
    int pad = u->prop.padding;
    if (pad < 0) pad = 0;
    int lh = u->prop.fontSize + 8;
    int y = rc.top + pad;
    char copy[4096];
    CopyUtf8(copy, sizeof(copy), u->prop.listItems);
    char* line = copy;
    int index = 0;
    while (line != NULL && *line != 0 && y + lh <= rc.bottom)
    {
        char* next = strchr(line, '\n');
        if (next != NULL) *next = 0;
        size_t n = strlen(line);
        while (n > 0 && line[n - 1] == '\r') line[--n] = 0;
        RECT r = rc;
        r.left += pad;
        r.right -= pad;
        r.top = y;
        r.bottom = y + lh;
        if (index == u->prop.listSelected)
        {
            HBRUSH sel = CreateSolidBrush(MixColor(bg, u->prop.fg, 18));
            FillRect(dc, &r, sel);
            DeleteObject(sel);
        }
        DrawTextIn(dc, r, line, u->prop.fg, f, FALSE);
        y += lh;
        index++;
        line = next ? next + 1 : NULL;
    }
    SelectObject(dc, old);
    DeleteObject(f);
}

static void PaintPager(CUnit* u, HDC dc, const RECT& rc)
{
    COLORREF bg = u->prop.labelTransparent ? u->parentBg : u->prop.bg;
    DrawSkin(dc, rc, bg, u->prop.border, u->prop.radius);
    int pages = u->prop.pagerMode ? u->prop.pagerPages
        : (u->prop.pagerTotal > 0 && u->prop.pagerSize > 0
           ? (u->prop.pagerTotal + u->prop.pagerSize - 1) / u->prop.pagerSize : 0);
    char buf[128];
    sprintf_s(buf, sizeof(buf), "<  第 %d / %d 页  >", u->prop.pagerPage + 1, pages);
    HFONT f = MakeFont(u->prop.fontSize, FALSE);
    DrawTextIn(dc, rc, buf, u->prop.fg, f, TRUE);
    DeleteObject(f);
}

void PaintUnit(CUnit* u, HDC dc, const RECT& rc)
{
    if (u == NULL || dc == NULL)
        return;

    HBRUSH parent = CreateSolidBrush(u->parentBg);
    FillRect(dc, &rc, parent);
    DeleteObject(parent);

    SetBkMode(dc, TRANSPARENT);

    switch (u->kind)
    {
    case K_WINDOW: PaintWindow(u, dc, rc); break;
    case K_PANEL:  PaintPanel(u, dc, rc); break;
    case K_BUTTON: PaintButton(u, dc, rc); break;
    case K_MENU:   PaintMenu(u, dc, rc); break;
    case K_STATUS: PaintStatusBar(u, dc, rc); break;
    case K_NOTIFY: PaintNotify(u, dc, rc); break;
    case K_TOOLBAR: PaintToolbar(u, dc, rc); break;
    case K_SHAPE: PaintShape(u, dc, rc); break;
    case K_DRAW: PaintDraw(u, dc, rc); break;
    case K_CHART: PaintChart(u, dc, rc); break;
    case K_ANIM: PaintAnim(u, dc, rc); break;
    case K_TRANS: PaintTrans(u, dc, rc); break;
    case K_FLASH: PaintFlash(u, dc, rc); break;
    case K_FLASH_PLAYER: PaintFlash(u, dc, rc); break;
    case K_GRID:
    case K_STACK:
    case K_DOCK:
    case K_WRAP:
    case K_CANVAS: PaintLayout(u, dc, rc); break;
    case K_BORDER: PaintLayout(u, dc, rc); break;
    case K_SCROLL: PaintLayout(u, dc, rc); break;
    case K_LABEL:
    {
        if (!u->prop.labelTransparent)
            DrawSkin(dc, rc, u->prop.bg, u->prop.labelBorderless ? u->prop.bg : u->prop.border, u->prop.radius);
        HFONT f = MakeFont(u->prop.fontSize, FALSE);
        DrawTextIn(dc, rc, u->prop.text, u->prop.fg, f, FALSE);
        DeleteObject(f);
        break;
    }
    case K_EDIT:   PaintEdit(u, dc, rc); break;
    case K_PASSWORD: PaintPassword(u, dc, rc); break;
    case K_RICHTEXT: PaintRichText(u, dc, rc); break;
    case K_CHECK:  PaintCheck(u, dc, rc); break;
    case K_RADIO:  PaintRadio(u, dc, rc); break;
    case K_TOGGLE: PaintToggle(u, dc, rc); break;
    case K_COMBO:  PaintCombo(u, dc, rc); break;
    case K_NUMBER: PaintNumber(u, dc, rc); break;
    case K_SLIDER: PaintSlider(u, dc, rc); break;
    case K_PROGRESS: PaintProgress(u, dc, rc); break;
    case K_LOADING: PaintLoading(u, dc, rc); break;
    case K_LISTBOX: PaintListBox(u, dc, rc); break;
    case K_LISTVIEW: PaintListBox(u, dc, rc); break;
    case K_TABLE: PaintListBox(u, dc, rc); break;
    case K_TREE: PaintListBox(u, dc, rc); break;
    case K_PAGER: PaintPager(u, dc, rc); break;
    case K_IMAGE: PaintImageBox(u, dc, rc); break;
    case K_LINK: PaintLink(u, dc, rc); break;
    case K_TIP: PaintTip(u, dc, rc); break;
    case K_SEPARATOR: PaintSeparator(u, dc, rc); break;
    case K_DATE: PaintDate(u, dc, rc); break;
    case K_CALENDAR: PaintCalendar(u, dc, rc); break;
    case K_COLORPICKER: PaintColorPicker(u, dc, rc); break;
    case K_TABS:   PaintTabs(u, dc, rc); break;
    case K_WEB:
    {
        DrawSkin(dc, rc, u->prop.bg, u->prop.border, u->prop.webRadius);
        HFONT f = MakeFont(u->prop.fontSize, FALSE);
        DrawTextIn(dc, rc, "WPF网页", u->prop.fg, f, FALSE);
        DeleteObject(f);
        break;
    }
    case K_GROUP:
    case K_EXPAND:
    case K_SPLIT:
    case K_POPUP:  PaintLayout(u, dc, rc); break;
    }
}
