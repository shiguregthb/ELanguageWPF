// ELanguageWPF - WPF数据集合
//
// 属性块里的「项目」仍是 4096 字节（用于工程保存/设计期），运行期增删改
// 使用 CUnit::dsRows 的动态 vector；因此 C08 虚拟化列表可以绑定远大于
// 属性块容量的数据。超出 4096 字节的部分不会写回属性块（重启后需重新加载）。
#include "elwp.h"
#include <string>
#include <vector>
#include <algorithm>
#include <stdlib.h>

static CUnit* DsUnit(PMDATA_INF pArgInf)
{
    if (!pArgInf) return NULL;
    CUnit* u = UnitByIds(pArgInf[0].m_unit.m_dwFormID, pArgInf[0].m_unit.m_dwUnitID);
    return (u && u->kind == K_DATASET) ? u : NULL;
}
static const char* DsText(INT n, PMDATA_INF a, INT i)
{ return (n > i && a && a[i].m_pText) ? a[i].m_pText : ""; }

// 取动态行存储；首次访问时从属性块「项目」初始化。
static std::vector<std::string>* DsVector(CUnit* u, BOOL create)
{
    if (u == NULL || u->kind != K_DATASET)
        return NULL;
    if (u->dsRows == NULL && create)
    {
        std::vector<std::string>* v = new std::vector<std::string>();
        const char* p = u->prop.listItems;
        while (p && *p)
        {
            const char* e = strchr(p, '\n');
            size_t n = e ? (size_t)(e - p) : strlen(p);
            while (n > 0 && p[n - 1] == '\r') n--;
            v->push_back(std::string(p, n));
            p = e ? e + 1 : NULL;
        }
        u->dsRows = v;
    }
    return (std::vector<std::string>*)u->dsRows;
}

// 把动态数据写回属性块（只保留放得下的行）并通知绑定视图。
static void DsPersist(CUnit* u)
{
    std::vector<std::string>* v = DsVector(u, TRUE);
    if (v == NULL) return;
    u->prop.listItems[0] = 0;
    size_t pos = 0;
    for (size_t i = 0; i < v->size(); i++)
    {
        size_t n = (*v)[i].size();
        if (pos + n + 2 >= sizeof(u->prop.listItems)) break;
        if (i) u->prop.listItems[pos++] = '\n';
        memcpy(u->prop.listItems + pos, (*v)[i].c_str(), n);
        pos += n;
        u->prop.listItems[pos] = 0;
    }
    if (u->bridgeId) BridgeSet(u, P_LIST_ITEMS, 0, u->prop.listItems);
    InvalidateRect(u->hwnd, NULL, TRUE);
    RefreshBoundViews(u);
}

INT DataSetRowCount(CUnit* u)
{
    std::vector<std::string>* v = DsVector(u, TRUE);
    return v ? (INT)v->size() : 0;
}

BOOL DataSetRowLine(CUnit* u, INT index, char* out, size_t cap)
{
    if (out == NULL || cap == 0) return FALSE;
    out[0] = 0;
    std::vector<std::string>* v = DsVector(u, TRUE);
    if (v == NULL || index < 0 || index >= (INT)v->size()) return FALSE;
    const std::string& s = (*v)[index];
    size_t n = s.size();
    if (n >= cap) n = cap - 1;
    memcpy(out, s.c_str(), n);
    out[n] = 0;
    return TRUE;
}

void DataSetDispose(CUnit* u)
{
    if (u == NULL || u->dsRows == NULL) return;
    delete (std::vector<std::string>*)u->dsRows;
    u->dsRows = NULL;
}

static int DsCols(CUnit* u)
{
    int n = 1;
    for (const char* p = u->prop.viewColumns; p && *p; p++) if (*p == ',') n++;
    return n;
}
static void DsCell(CUnit* u, int row, int col, char* out, size_t cap)
{
    out[0] = 0;
    std::vector<std::string>* v = DsVector(u, TRUE);
    if (v == NULL || row < 0 || row >= (int)v->size()) return;
    std::string s = (*v)[row];
    size_t start = 0;
    for (int i = 0; i < col; i++)
    {
        size_t tab = s.find('\t', start);
        if (tab == std::string::npos) return;
        start = tab + 1;
    }
    size_t end = s.find('\t', start);
    if (end == std::string::npos) end = s.size();
    std::string cell = s.substr(start, end - start);
    CopyGbk(out, cap, cell.c_str());
}
static void DsSetCell(CUnit* u, int row, int col, const char* value)
{
    std::vector<std::string>* v = DsVector(u, TRUE);
    if (v == NULL || row < 0 || row >= (int)v->size()) return;
    std::string s = (*v)[row];
    std::vector<std::string> cells;
    size_t start = 0;
    while (true)
    {
        size_t tab = s.find('\t', start);
        cells.push_back(tab == std::string::npos ? s.substr(start) : s.substr(start, tab - start));
        if (tab == std::string::npos) break;
        start = tab + 1;
    }
    while ((int)cells.size() <= col) cells.push_back("");
    cells[col] = value ? value : "";
    std::string joined;
    for (size_t i = 0; i < cells.size(); i++)
    {
        if (i) joined += '\t';
        joined += cells[i];
    }
    (*v)[row] = joined;
    DsPersist(u);
}

extern "C" void __cdecl Cmd_DataSetHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)n; CUnit* u = DsUnit(a); pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0; pRet->m_dtDataType = SDT_INT; }
extern "C" void __cdecl Cmd_DataSetRows(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)n; CUnit* u = DsUnit(a); pRet->m_int = u ? DataSetRowCount(u) : 0; pRet->m_dtDataType = SDT_INT; }
extern "C" void __cdecl Cmd_DataSetCols(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)n; CUnit* u = DsUnit(a); pRet->m_int = u ? DsCols(u) : 0; pRet->m_dtDataType = SDT_INT; }
extern "C" void __cdecl Cmd_DataSetGet(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ CUnit* u = DsUnit(a); char cell[512] = {0}; if (u && n > 2) DsCell(u, a[1].m_int, a[2].m_int, cell, sizeof(cell)); pRet->m_pText = CloneGbkText(cell); pRet->m_dtDataType = SDT_TEXT; }
extern "C" void __cdecl Cmd_DataSetSet(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; CUnit* u = DsUnit(a); if (u && n > 3) DsSetCell(u, a[1].m_int, a[2].m_int, a[3].m_pText); }
extern "C" void __cdecl Cmd_DataSetAddRow(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; CUnit* u = DsUnit(a); const char* t = DsText(n, a, 1); if (!u || !*t) return; std::vector<std::string>* v = DsVector(u, TRUE); v->push_back(t); DsPersist(u); }
extern "C" void __cdecl Cmd_DataSetInsertRow(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; CUnit* u = DsUnit(a); if (!u || n < 3) return; std::vector<std::string>* v = DsVector(u, TRUE); int i = a[1].m_int; if (i < 0) i = 0; if (i > (int)v->size()) i = (int)v->size(); v->insert(v->begin() + i, a[2].m_pText ? a[2].m_pText : ""); DsPersist(u); }
extern "C" void __cdecl Cmd_DataSetRemoveRow(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; CUnit* u = DsUnit(a); if (!u || n < 2) return; std::vector<std::string>* v = DsVector(u, TRUE); int i = a[1].m_int; if (i >= 0 && i < (int)v->size()) { v->erase(v->begin() + i); DsPersist(u); } }
extern "C" void __cdecl Cmd_DataSetClear(PMDATA_INF pRet, INT n, PMDATA_INF a)
{ (void)pRet; (void)n; CUnit* u = DsUnit(a); if (u) { std::vector<std::string>* v = DsVector(u, TRUE); v->clear(); DsPersist(u); } }
extern "C" void __cdecl Cmd_DataSetSort(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = DsUnit(a);
    if (!u || n < 2) return;
    int col = a[1].m_int;
    BOOL asc = (n > 2) ? (a[2].m_bool != 0) : TRUE;
    std::vector<std::string>* v = DsVector(u, TRUE);
    std::stable_sort(v->begin(), v->end(), [col, asc](const std::string& x, const std::string& y) {
        auto cell = [col](const std::string& s) {
            size_t start = 0;
            for (int i = 0; i < col; i++) { size_t t = s.find('\t', start); if (t == std::string::npos) return std::string(); start = t + 1; }
            size_t end = s.find('\t', start);
            return s.substr(start, end == std::string::npos ? std::string::npos : end - start);
        };
        std::string a = cell(x), b = cell(y);
        return asc ? a < b : a > b;
    });
    DsPersist(u);
}
