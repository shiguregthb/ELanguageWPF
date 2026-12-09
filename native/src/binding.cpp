// ELanguageWPF - C07 数据绑定
//
// WPF数据集合（kind 41）是非可视数据源；列表视图/数据表格（kind 36/37）
// 可以通过「数据源」属性或「绑定数据集合」命令绑定到它，绑定后：
//   * 行数据从数据集合读取，不再要求把数据复制进「项目」；
//   * 可选再绑定一个 WPF分页条（kind 40），由分页条决定当前页；
//   * 数据集合增删改/排序后自动刷新（「自动刷新」= 真）；
//   * 绑定视图使用临时文件 + P_VIEW_IMPORT 走虚拟化路径，不受 4096 字节
//     「项目」文本长度限制（C08 的虚拟化列表基础）。
//
// 绑定是单向的：数据集合 -> 视图。绑定期内对视图做「加项目/置项目文本」
// 等编辑会破坏虚拟数据，因此这些命令在绑定期内直接忽略。
#include "elwp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

static CUnit* TargetFromArg(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    return UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
}

void BindingUnbind(CUnit* target);

// 原样复制（不做 GBK<->UTF-8 转换）；绑定数据已经是当前文本模式的字节。
static void CopyRaw(char* dst, size_t cap, const char* src)
{
    if (dst == NULL || cap == 0)
        return;
    dst[0] = 0;
    if (src == NULL)
        return;
    size_t n = strlen(src);
    if (n >= cap)
        n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

BOOL IsBindViewKind(INT kind)
{
    return kind == K_LISTVIEW || kind == K_TABLE;
}

// 目标（视图或分页条）绑定的数据集合；找不到返回 NULL。
CUnit* BindingResolveDataSet(CUnit* target)
{
    if (target == NULL || target->prop.bindUnitId == 0)
        return NULL;
    CUnit* ds = UnitByIds(target->prop.bindFormId, target->prop.bindUnitId);
    if (ds == NULL && target->prop.bindFormId == 0)
        ds = UnitByIds(target->formId, target->prop.bindUnitId);
    return (ds != NULL && ds->kind == K_DATASET) ? ds : NULL;
}

// 视图绑定的分页条；找不到返回 NULL。
CUnit* BindingResolvePager(CUnit* target)
{
    if (target == NULL || target->prop.bindPagerUnitId == 0)
        return NULL;
    CUnit* pager = UnitByIds(target->prop.bindPagerFormId, target->prop.bindPagerUnitId);
    if (pager == NULL && target->prop.bindPagerFormId == 0)
        pager = UnitByIds(target->formId, target->prop.bindPagerUnitId);
    return (pager != NULL && pager->kind == K_PAGER) ? pager : NULL;
}

BOOL BindingActive(CUnit* target)
{
    return target != NULL &&
           (target->prop.bindUnitId != 0 || target->prop.bindPagerUnitId != 0);
}

INT BindingSourceHwnd(CUnit* target)
{
    CUnit* ds = BindingResolveDataSet(target);
    return ds ? (INT)(INT_PTR)ds->hwnd : 0;
}

INT BindingPagerHwnd(CUnit* target)
{
    CUnit* pager = BindingResolvePager(target);
    return pager ? (INT)(INT_PTR)pager->hwnd : 0;
}

// ---------------------------------------------------------------------------
// 视图临时数据文件
//
// 每次刷新先写新文件，再原子替换稳定路径；WPF 端始终读稳定路径，
// 不会读到写了一半的内容。

static void EnsureBindPath(CUnit* view)
{
    if (view == NULL || view->viewDataFile[0] != 0)
        return;
    char tempPath[MAX_PATH] = { 0 };
    char tempFile[MAX_PATH] = { 0 };
    GetTempPathA(MAX_PATH, tempPath);
    if (GetTempFileNameA(tempPath, "elwb", 0, tempFile))
        CopyRaw(view->viewDataFile, sizeof(view->viewDataFile), tempFile);
}

static BOOL ReplaceBindFile(CUnit* view, const char* data, size_t len)
{
    if (view == NULL)
        return FALSE;
    EnsureBindPath(view);
    if (view->viewDataFile[0] == 0)
        return FALSE;

    char tempPath[MAX_PATH] = { 0 };
    char tempFile[MAX_PATH] = { 0 };
    GetTempPathA(MAX_PATH, tempPath);
    if (!GetTempFileNameA(tempPath, "elwb", 0, tempFile))
        return FALSE;

    FILE* f = fopen(tempFile, "wb");
    if (f == NULL)
        return FALSE;
    if (len > 0)
        fwrite(data, 1, len, f);
    fclose(f);

    if (MoveFileExA(tempFile, view->viewDataFile, MOVEFILE_REPLACE_EXISTING))
        return TRUE;

    // 极少数环境会锁住临时文件；退化为直写稳定路径。
    DeleteFileA(tempFile);
    f = fopen(view->viewDataFile, "wb");
    if (f == NULL)
        return FALSE;
    if (len > 0)
        fwrite(data, 1, len, f);
    fclose(f);
    return TRUE;
}

static char* RawToUtf8Dup(const char* raw)
{
    if (raw == NULL || raw[0] == 0)
        return _strdup("");
    if (g_utf8Mode)
        return _strdup(raw);

    int wlen = MultiByteToWideChar(936, 0, raw, -1, NULL, 0);
    if (wlen <= 0)
        return _strdup("");
    WCHAR* w = (WCHAR*)malloc(sizeof(WCHAR) * wlen);
    if (w == NULL)
        return _strdup("");
    MultiByteToWideChar(936, 0, raw, -1, w, wlen);
    int ulen = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char* utf8 = NULL;
    if (ulen > 0)
    {
        utf8 = (char*)malloc(ulen);
        if (utf8)
            WideCharToMultiByte(CP_UTF8, 0, w, -1, utf8, ulen, NULL, NULL);
    }
    free(w);
    return utf8 ? utf8 : _strdup("");
}

// ---------------------------------------------------------------------------
// 同步

static INT SyncView(CUnit* view, BOOL force)
{
    CUnit* ds = BindingResolveDataSet(view);
    if (view == NULL || ds == NULL)
        return 0;
    if (!force && view->prop.bindAutoRefresh == 0)
        return view->viewVirtualRows;

    INT total = DataSetRowCount(ds);
    INT start = 0;
    INT limit = -1;

    CUnit* pager = BindingResolvePager(view);
    if (pager != NULL)
    {
        INT size = pager->prop.pagerSize > 0 ? pager->prop.pagerSize : 20;
        INT pages = total > 0 ? (total + size - 1) / size : 0;
        INT page = pager->prop.pagerPage;
        if (page < 0)
            page = 0;
        if (pages > 0 && page >= pages)
            page = pages - 1;
        pager->prop.pagerPage = page;
        start = page * size;
        limit = size;
    }

    INT count = total - start;
    if (count < 0)
        count = 0;
    if (limit >= 0 && count > limit)
        count = limit;

    std::string utf8;
    std::string preview;
    char line[4096];
    for (INT i = 0; i < count; i++)
    {
        line[0] = 0;
        if (!DataSetRowLine(ds, start + i, line, sizeof(line)))
            break;
        char* u = RawToUtf8Dup(line);
        if (u != NULL)
        {
            utf8 += u;
            free(u);
        }
        utf8 += '\n';

        size_t n = strlen(line);
        if (preview.size() + n + 2 < sizeof(view->prop.listItems))
        {
            if (!preview.empty())
                preview += '\n';
            preview += line;
        }
    }

    if (!ReplaceBindFile(view, utf8.c_str(), utf8.size()))
        return 0;

    view->viewVirtualRows = count;
    view->viewVirtualHeader = 0;
    view->viewVirtualStructure = 0;
    CopyRaw(view->prop.listItems, sizeof(view->prop.listItems), preview.c_str());

    if (view->prop.bindAutoColumns != 0)
    {
        CopyRaw(view->prop.viewColumns, sizeof(view->prop.viewColumns), ds->prop.viewColumns);
        if (view->bridgeId)
            BridgeSet(view, P_VIEW_COLUMNS, 0, view->prop.viewColumns);
    }

    if (view->prop.listSelected >= count)
        view->prop.listSelected = count > 0 ? count - 1 : -1;
    if (view->prop.listSelected < -1)
        view->prop.listSelected = -1;

    if (view->bridgeId)
    {
        BridgeSet(view, P_VIEW_IMPORT, 0, view->viewDataFile);
        BridgeSet(view, P_LIST_SELECTED, view->prop.listSelected, "");
    }
    RefreshNativeListChild(view);
    InvalidateRect(view->hwnd, NULL, TRUE);
    return count;
}

static INT SyncPager(CUnit* pager, BOOL force)
{
    CUnit* ds = BindingResolveDataSet(pager);
    if (pager == NULL || pager->kind != K_PAGER || ds == NULL)
        return 0;
    if (!force && pager->prop.bindAutoRefresh == 0)
        return pager->prop.pagerTotal;

    INT rows = DataSetRowCount(ds);
    INT size = pager->prop.pagerSize > 0 ? pager->prop.pagerSize : 20;
    INT pages = rows > 0 ? (rows + size - 1) / size : 0;

    // 绑定数据集合后总页数由行数/每页条数自动计算，外部页数模式不再适用。
    pager->prop.pagerMode = 0;
    pager->prop.pagerTotal = rows;
    if (pager->prop.pagerPage < 0)
        pager->prop.pagerPage = 0;
    if (pages > 0 && pager->prop.pagerPage >= pages)
        pager->prop.pagerPage = pages - 1;
    if (pages == 0)
        pager->prop.pagerPage = 0;

    if (pager->bridgeId)
    {
        BridgeSet(pager, P_PAGER_MODE, pager->prop.pagerMode, "");
        BridgeSet(pager, P_PAGER_TOTAL, rows, "");
        BridgeSet(pager, P_PAGER_PAGE, pager->prop.pagerPage, "");
    }
    InvalidateRect(pager->hwnd, NULL, TRUE);
    return rows;
}

void RefreshBoundViews(CUnit* dataset)
{
    if (dataset == NULL || dataset->kind != K_DATASET)
        return;

    CUnit* units[ELWP_MAX_UNITS];
    INT n = SnapshotUnits(units, ELWP_MAX_UNITS);

    // 先更新分页条总页数，再刷新视图，避免视图拿到过期页码。
    for (INT i = 0; i < n; i++)
    {
        CUnit* u = units[i];
        if (u != NULL && u->kind == K_PAGER && BindingResolveDataSet(u) == dataset)
            SyncPager(u, FALSE);
    }
    for (INT i = 0; i < n; i++)
    {
        CUnit* u = units[i];
        if (u != NULL && IsBindViewKind(u->kind) && BindingResolveDataSet(u) == dataset)
            SyncView(u, FALSE);
    }
}

void RefreshViewsForPager(CUnit* pager)
{
    if (pager == NULL || pager->kind != K_PAGER)
        return;

    CUnit* units[ELWP_MAX_UNITS];
    INT n = SnapshotUnits(units, ELWP_MAX_UNITS);
    for (INT i = 0; i < n; i++)
    {
        CUnit* u = units[i];
        if (u != NULL && IsBindViewKind(u->kind) && BindingResolvePager(u) == pager)
            SyncView(u, TRUE);
    }
}

// ---------------------------------------------------------------------------
// 绑定 / 解绑 / 刷新

BOOL BindingBindHandle(CUnit* target, HWND hDataset)
{
    if (target == NULL)
        return FALSE;
    if (hDataset == NULL)
    {
        BindingUnbind(target);
        return TRUE;
    }
    CUnit* ds = UnitByHwnd(hDataset);
    if (ds == NULL || ds->kind != K_DATASET)
        return FALSE;

    target->prop.bindFormId = ds->formId;
    target->prop.bindUnitId = ds->unitId;

    if (IsBindViewKind(target->kind))
        SyncView(target, TRUE);
    else if (target->kind == K_PAGER)
    {
        SyncPager(target, TRUE);
        RefreshViewsForPager(target);
    }
    else
        return FALSE;
    return TRUE;
}

BOOL BindingBindId(CUnit* target, INT unitId)
{
    if (target == NULL)
        return FALSE;
    if (unitId <= 0)
    {
        BindingUnbind(target);
        return TRUE;
    }
    target->prop.bindFormId = target->formId;
    target->prop.bindUnitId = (DWORD)unitId;

    CUnit* ds = UnitByIds(target->formId, target->prop.bindUnitId);
    if (ds != NULL && ds->kind == K_DATASET)
    {
        if (IsBindViewKind(target->kind))
            SyncView(target, TRUE);
        else if (target->kind == K_PAGER)
        {
            SyncPager(target, TRUE);
            RefreshViewsForPager(target);
        }
    }
    return TRUE;
}

BOOL BindingBindPagerHandle(CUnit* target, HWND hPager)
{
    if (target == NULL || !IsBindViewKind(target->kind))
        return FALSE;
    if (hPager == NULL)
    {
        target->prop.bindPagerFormId = 0;
        target->prop.bindPagerUnitId = 0;
        SyncView(target, TRUE);
        return TRUE;
    }
    CUnit* pager = UnitByHwnd(hPager);
    if (pager == NULL || pager->kind != K_PAGER)
        return FALSE;

    target->prop.bindPagerFormId = pager->formId;
    target->prop.bindPagerUnitId = pager->unitId;
    SyncPager(pager, TRUE);
    SyncView(target, TRUE);
    return TRUE;
}

BOOL BindingBindPagerId(CUnit* target, INT unitId)
{
    if (target == NULL || !IsBindViewKind(target->kind))
        return FALSE;
    if (unitId <= 0)
    {
        target->prop.bindPagerFormId = 0;
        target->prop.bindPagerUnitId = 0;
        SyncView(target, TRUE);
        return TRUE;
    }
    target->prop.bindPagerFormId = target->formId;
    target->prop.bindPagerUnitId = (DWORD)unitId;
    CUnit* pager = UnitByIds(target->formId, target->prop.bindPagerUnitId);
    if (pager != NULL && pager->kind == K_PAGER)
    {
        SyncPager(pager, TRUE);
        SyncView(target, TRUE);
    }
    return TRUE;
}

void BindingUnbind(CUnit* target)
{
    if (target == NULL)
        return;

    BOOL wasView = IsBindViewKind(target->kind);
    target->prop.bindFormId = 0;
    target->prop.bindUnitId = 0;
    target->prop.bindPagerFormId = 0;
    target->prop.bindPagerUnitId = 0;

    if (!wasView)
        return;

    if (target->viewDataFile[0])
    {
        DeleteFileA(target->viewDataFile);
        target->viewDataFile[0] = 0;
    }
    target->viewVirtualRows = 0;
    target->viewVirtualHeader = 0;
    target->viewVirtualStructure = 0;
    target->prop.listItems[0] = 0;
    target->prop.listSelected = -1;

    if (target->bridgeId)
    {
        BridgeSet(target, P_LIST_ITEMS, 0, "");
        BridgeSet(target, P_LIST_SELECTED, -1, "");
    }
    RefreshNativeListChild(target);
    InvalidateRect(target->hwnd, NULL, TRUE);
}

void BindingSync(CUnit* target)
{
    if (target == NULL)
        return;
    if (IsBindViewKind(target->kind))
    {
        CUnit* pager = BindingResolvePager(target);
        if (pager != NULL)
            SyncPager(pager, FALSE);
        CUnit* ds = BindingResolveDataSet(target);
        if (ds != NULL)
            SyncView(target, FALSE);
    }
    else if (target->kind == K_PAGER)
    {
        CUnit* ds = BindingResolveDataSet(target);
        if (ds != NULL)
            SyncPager(target, FALSE);
        RefreshViewsForPager(target);
    }
}

INT BindingRefresh(CUnit* target)
{
    if (target == NULL)
        return 0;
    if (IsBindViewKind(target->kind))
        return SyncView(target, TRUE);
    if (target->kind == K_PAGER)
    {
        INT rows = SyncPager(target, TRUE);
        RefreshViewsForPager(target);
        return rows;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// 成员命令

extern "C" void __cdecl Cmd_BindDataSet(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    CUnit* target = TargetFromArg(pArgInf);
    BOOL ok = FALSE;
    if (target != NULL && nArgCount > 1)
        ok = BindingBindHandle(target, (HWND)(INT_PTR)pArgInf[1].m_int);
    pRet->m_bool = ok;
    pRet->m_dtDataType = SDT_BOOL;
}

extern "C" void __cdecl Cmd_RefreshBinding(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* target = TargetFromArg(pArgInf);
    pRet->m_int = BindingRefresh(target);
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_UnbindDataSet(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)pRet;
    (void)nArgCount;
    BindingUnbind(TargetFromArg(pArgInf));
}

extern "C" void __cdecl Cmd_GetBindSource(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    pRet->m_int = BindingSourceHwnd(TargetFromArg(pArgInf));
    pRet->m_dtDataType = SDT_INT;
}
