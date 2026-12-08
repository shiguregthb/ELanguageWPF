// ELanguageWPF 3 - 设计期/回退期自绘
#include "elwp.h"
#include <stdio.h>
#include <string.h>

#define MENU_MAX_ITEMS 32
#define MENU_ITEM_CAP  128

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
                if (items[count][0] && !indented)
                    count++;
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
    if (u == NULL)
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
    case K_IMAGE: lstrcpynA(out, "图片框", (int)cap); break;
    case K_LINK: lstrcpynA(out, "超链接", (int)cap); break;
    case K_TIP: lstrcpynA(out, "提示", (int)cap); break;
    case K_SEPARATOR: lstrcpynA(out, "分隔线", (int)cap); break;
    case K_DATE: lstrcpynA(out, "2026-12-09", (int)cap); break;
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

static void PaintMenu(CUnit* u, HDC dc, const RECT& rc)
{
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
    case K_IMAGE: PaintImageBox(u, dc, rc); break;
    case K_LINK: PaintLink(u, dc, rc); break;
    case K_TIP: PaintTip(u, dc, rc); break;
    case K_SEPARATOR: PaintSeparator(u, dc, rc); break;
    case K_DATE: PaintDate(u, dc, rc); break;
    case K_TABS:   PaintTabs(u, dc, rc); break;
    case K_GROUP:
    case K_EXPAND:
    case K_SPLIT:
    case K_POPUP:  PaintLayout(u, dc, rc); break;
    }
}
