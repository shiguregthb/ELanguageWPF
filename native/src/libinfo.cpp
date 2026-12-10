// ELanguageWPF 3 - 支持库元数据、命令表、属性表、事件表
#include "elwp.h"
#include <string.h>

// ---------------------------------------------------------------------------
// 命令实现（unit.cpp）

extern "C" void __cdecl Cmd_GetWindowHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetPanelHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetButtonHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetMenuHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetGridHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetStackHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetDockHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetWrapHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetCanvasHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetBorderHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetScrollHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetGroupHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetTabsHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetExpandHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetSplitHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetPopupHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetLabelHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetEditHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetPasswordHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetRichTextHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetCheckHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetChecked(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetRadioHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetToggleHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetComboHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetComboSel(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetComboText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_AddComboItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ClearComboItems(PMDATA_INF, INT, PMDATA_INF);extern "C" void __cdecl Cmd_ComboSetItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ComboInsertItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ComboRemoveItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ComboGetItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ComboCount(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ComboSetItemUtf8(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ComboAddItemUtf8(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ComboGetItemUtf8(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetNumber(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetNumber(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetNumberText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetNumberHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetSliderHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetSlider(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetSlider(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetSliderText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetProgressHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetProgress(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetProgress(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetProgressText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetImageHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetImageSource(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetImageSource(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetImageSequences(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ReloadImage(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetLinkHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetLinkText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetLinkText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_OpenLink(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetTipHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetSeparatorHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetDateHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetDate(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetDate(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_OpenDate(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetDateTimestamp(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetCalendarHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetCalendarDate(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetCalendarDate(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetCalendarTimestamp(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetColorPickerHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetColor(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetColor(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetColorHex(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_OpenColorPicker(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetLoadingHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_StartLoading(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_StopLoading(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetLoadingState(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetListBoxHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetListCount(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetListSelected(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetListSelected(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_AddListItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_InsertListItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_RemoveListItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ClearListItems(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetListItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetListItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetViewColumnCount(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_InsertViewColumn(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetViewColumnTitle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_RemoveViewColumn(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetViewColumnTitle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetViewColumnWidth(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ImportVirtualTable(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TableStat(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TableFilter(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TableClearFilter(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TableMatch(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TableFind(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TableGetCell(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TableSetCell(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TableSort(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TreeParseJson(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataParseJson(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataJsonText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataJsonArrayCount(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataJsonMemberCount(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataParseXml(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataXmlText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataXmlAttr(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataXmlNodeCount(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataClear(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataJsonInt(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataJsonDouble(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataJsonBool(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataJsonExists(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataXmlExists(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PagerHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PagerPage(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PagerSetPage(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PagerSize(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PagerSetSize(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PagerSetTotal(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PagerSetPages(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PagerPages(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetRows(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetCols(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetGet(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetSet(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetAddRow(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetInsertRow(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetRemoveRow(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetClear(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataSetSort(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_BindDataSet(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_RefreshBinding(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_UnbindDataSet(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetBindSource(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_PopupContextMenu(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_StatusHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_StatusText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_StatusSetText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_StatusRightText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_StatusSetRightText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_NotifyHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_NotifyShow(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_NotifyHide(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_NotifySetTitle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_NotifySetText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_NotifyState(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TrayHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TrayShow(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TrayHide(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TraySetIcon(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TraySetTip(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TraySetMenu(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TrayPopup(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ToolbarHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ToolbarCount(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ToolbarItem(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ShapeHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ShapeFill(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ShapeSetFill(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ShapeStroke(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ShapeSetStroke(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaOpen(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaPlay(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaPause(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaStop(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaSeekTime(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaSeekFrame(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaTime(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaFrame(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaDuration(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaFrames(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaExportCurrent(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaExportFrame(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_MediaSetVolume(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebHandle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebNavigate(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebBack(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebForward(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebReload(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebStop(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebDevTools(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebExecute(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebContinue(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebRedirect(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebFulfill(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebExport(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebClear(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebFilter(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebSetRedirect(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebAddRedirect(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebRemoveRedirect(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebClearRedirect(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebGetRedirect(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ZlibCompress(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ZlibUncompress(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_RegexReplace(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_RegexExtract(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ContentGet(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ContentGetAll(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ContentReplace(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_BinReplace(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SelfCheck(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SelfCheckPtr(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_LastError(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_LastMatchCount(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_DataHead(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebFetch(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebStatus(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WebError(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SplitConfig(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WpfInfo(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WpfWarning(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WpfError(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WpfQuestion(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WpfOpenFile(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WpfSaveFile(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_WpfSelectFolder(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ShowTip(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_HideTip(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetTipText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetUtf8Mode(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetUtf8Mode(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TextToUtf8(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_Utf8ToText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetUtf8TextBin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetUtf8TextBin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetUtf8TitleBin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetUtf8TitleBin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetUtf8ItemsBin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetUtf8ItemsBin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetUtf8TabItemsBin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetUtf8TabItemsBin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_TextToUtf8Bin(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ExportText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ImportText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ExportRtf(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ImportRtf(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_AppendText(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_Clear(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_AppendRtf(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_SetRtf(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_AppendImage(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetRtf(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_EditTabItems(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_EditMenuItems(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetTitle(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_GetText(PMDATA_INF, INT, PMDATA_INF);

// ---------------------------------------------------------------------------
// 固定属性（索引 0-7，由易语言系统处理）

#define FIXED_PROPS \
    { _WT("左边"),     _WT("left"),         NULL, UD_INT,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("顶边"),     _WT("top"),          NULL, UD_INT,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("宽度"),     _WT("width"),        NULL, UD_INT,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("高度"),     _WT("height"),       NULL, UD_INT,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("标记"),     _WT("tag"),          NULL, UD_TEXT,   _PROP_OS(OS_ALL), NULL }, \
    { _WT("可视"),     _WT("visible"),      NULL, UD_BOOL,   _PROP_OS(OS_ALL), NULL }, \
    { _WT("禁止"),     _WT("disable"),      NULL, UD_BOOL,   _PROP_OS(OS_ALL), NULL }, \
    { _WT("鼠标指针"), _WT("MousePointer"), NULL, UD_CURSOR, _PROP_OS(OS_ALL), NULL }

// 特效属性块（WPF窗口 / WPF按钮 共用）
static char s_effectPick[] = "无\0" "投影\0" "外发光\0" "模糊\0" "\0";
static char s_imagePick[]  = "填充\0" "适应\0" "居中\0" "\0";
static char s_pngPick[]    = "图片文件(*.png;*.jpg;*.jpeg;*.bmp;*.gif)|*.png;*.jpg;*.jpeg;*.bmp;*.gif|所有文件(*.*)|*.*";
static char s_icoPick[]    = "图标文件(*.ico;*.bmp)|*.ico;*.bmp|所有文件(*.*)|*.*";
static char s_videoPick[]  = "视频文件(*.mov;*.mp4;*.mkv;*.avi;*.webm;*.gif)|*.mov;*.mp4;*.mkv;*.avi;*.webm;*.gif|所有文件(*.*)|*.*";
static char s_iconPick[]   = "图标文件(*.ico;*.png;*.bmp;*.jpg)|*.ico;*.png;*.bmp;*.jpg|所有文件(*.*)|*.*";
static char s_orientPick[] = "水平\0" "垂直\0" "\0";
static char s_alignPick[]  = "靠左\0" "居中\0" "靠右\0" "\0";
static char s_valignPick[] = "顶部\0" "居中\0" "底部\0" "\0";
static char s_stackPick[]  = "垂直\0" "水平\0" "\0";
static char s_dockPick[]   = "填充\0" "左\0" "上\0" "右\0" "下\0" "\0";
static char s_tabPosPick[] = "上方\0" "下方\0" "左侧\0" "右侧\0" "\0";
static char s_tabTextPick[]= "横排\0" "竖排\0" "\0";
static char s_calModePick[] = "单日\0" "日期范围\0" "多选\0" "\0";

#define EFFECT_PROPS \
    { _WT("组件效果"),     _WT("windowEffect"),  _WT("0=无 1=投影 2=外发光 3=模糊"), \
      UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick }, \
    { _WT("特效颜色"),     _WT("effectColor"),   _WT("投影/发光/模糊的颜色"), \
      UD_COLOR,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("特效模糊"),     _WT("effectBlur"),    _WT("模糊半径（投影模糊、发光半径、模糊强度共用）"), \
      UD_INT,      _PROP_OS(OS_ALL), NULL }, \
    { _WT("特效深度"),     _WT("effectDepth"),   _WT("投影偏移距离"), \
      UD_INT,      _PROP_OS(OS_ALL), NULL }, \
    { _WT("特效方向"),     _WT("effectDir"),     _WT("投影方向，0-360 度"), \
      UD_INT,      _PROP_OS(OS_ALL), NULL }, \
    { _WT("特效不透明度"), _WT("effectOpacity"), _WT("0-100"), \
      UD_INT,      _PROP_OS(OS_ALL), NULL }, \
    { _WT("动画"),         _WT("animate"),       _WT("打开淡入、按钮悬停/按下过渡"), \
      UD_BOOL,     _PROP_OS(OS_ALL), NULL }

// 布局组件共用的外观属性
#define LAYOUT_SKIN_PROPS \
    { _WT("背景色"),       _WT("backColor"),   NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL }, \
    { _WT("边框色"),       _WT("borderColor"), NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL }, \
    { _WT("圆角"),         _WT("radius"),      _WT("像素"),           UD_INT,   _PROP_OS(OS_ALL), NULL }, \
    { _WT("内边距"),       _WT("padding"),     _WT("像素"),           UD_INT,   _PROP_OS(OS_ALL), NULL }, \
    { _WT("背景不透明度"), _WT("bgOpacity"),   _WT("0-100，只影响背景"), UD_INT, _PROP_OS(OS_ALL), NULL }, \
    { _WT("跟随DPI"),      _WT("dpiScale"),    _WT("跟随窗口 DPI 缩放"), UD_BOOL, _PROP_OS(OS_ALL), NULL }

// 组件磨砂：模糊窗口内容作为背景；模糊半径与标签一致
#define FROST_PROPS \
    { _WT("磨砂"),     _WT("frost"),     _WT("背景模糊/磨砂效果"), UD_BOOL, _PROP_OS(OS_ALL), NULL }, \
    { _WT("模糊半径"), _WT("frostBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL }

// 已有「磨砂」开关的组件（容器/按钮/菜单）只需补模糊半径
#define FROST_BLUR_PROP \
    { _WT("模糊半径"), _WT("frostBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL }

// 所有子组件共用的“布局附加属性”，由父布局容器读取（追加在属性表末尾）
#define ATTACHED_LAYOUT_PROPS \
    { _WT("行"),   _WT("gridRow"),      _WT("网格布局中的行，-1 = 自动"), UD_INT, _PROP_OS(OS_ALL), NULL }, \
    { _WT("列"),   _WT("gridCol"),      _WT("网格布局中的列，-1 = 自动"), UD_INT, _PROP_OS(OS_ALL), NULL }, \
    { _WT("跨行"), _WT("gridRowSpan"),  _WT("占几行"), UD_INT, _PROP_OS(OS_ALL), NULL }, \
    { _WT("跨列"), _WT("gridColSpan"),  _WT("占几列"), UD_INT, _PROP_OS(OS_ALL), NULL }, \
    { _WT("停靠"), _WT("dock"),         _WT("停靠布局中的位置"), UD_PICK_INT, _PROP_OS(OS_ALL), s_dockPick }, \
    { _WT("页"),   _WT("page"),         _WT("所属标签页（0 基）"), UD_INT, _PROP_OS(OS_ALL), NULL }

static UNIT_PROPERTY s_winProps[] =
{
    FIXED_PROPS,
    { _WT("标题"),         _WT("title"),        _WT("窗口标题栏文字"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("背景色"),       _WT("backColor"),    NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"),       _WT("foreColor"),    NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("圆角"),         _WT("radius"),       _WT("像素"),           UD_INT,   _PROP_OS(OS_ALL), NULL },
    { _WT("无边框"),       _WT("borderless"),   _WT("隐藏标题栏"),     UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框色"),       _WT("borderColor"),  NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("隐藏宿主窗体"), _WT("hideHostForm"), _WT("运行时自动隐藏 _启动窗口"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    EFFECT_PROPS,
    { _WT("底图"),         _WT("imageFile"),    _WT("PNG 图片文件；设置后自动关闭窗口效果"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("底图模式"),     _WT("imageMode"),    _WT("0=填充 1=适应 2=居中"), UD_PICK_INT, _PROP_OS(OS_ALL), s_imagePick },
    { _WT("可移动"),       _WT("movable"),      _WT("是否允许用户拖动窗口"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("最小化按钮"),   _WT("btnMin"),       _WT("显示标题栏最小化按钮"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("最大化按钮"),   _WT("btnMax"),       _WT("显示标题栏最大化/还原按钮"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("关闭按钮"),     _WT("btnClose"),     _WT("显示标题栏关闭按钮"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("跟随DPI"),      _WT("dpiScale"),     _WT("按系统 DPI 缩放；关=按原生像素"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("背景不透明度"), _WT("bgOpacity"),    _WT("0-100，只影响背景"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("磨砂"),         _WT("frosted"),      _WT("背景模糊/磨砂效果"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("磨砂边宽"),     _WT("frostWidth"),   _WT("实体区域到窗口边的距离；仅实体区域模式生效"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),         _WT("fontSize"),     _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),         _WT("fontName"),     _WT("字体名称"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),         _WT("fontBold"),     NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),         _WT("fontItalic"),   NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),       _WT("fontUnderline"),NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("实体区域"),     _WT("solidRegion"),  _WT("内容区不参与磨砂，只处理标题栏/边框（更省性能）"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("实体区域圆角"), _WT("solidRadius"),  _WT("-1=跟随窗口圆角，0=直角，1-64=指定像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("图标"),         _WT("iconFile"),     _WT("标题栏左侧图标（PNG/ICO/BMP）"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_iconPick },
    { _WT("透明窗口"),     _WT("transparent"),  _WT("开=窗口圆角/阴影/磨砂（默认开）；WebView2 两种模式都可用"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
};

static UNIT_PROPERTY s_panelProps[] =
{
    FIXED_PROPS,
    { _WT("背景色"), _WT("backColor"),   NULL,        UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("边框色"), _WT("borderColor"), NULL,        UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("圆角"),   _WT("radius"),      _WT("像素"), UD_INT,   _PROP_OS(OS_ALL), NULL },
    { _WT("内边距"), _WT("padding"),     _WT("像素"), UD_INT,   _PROP_OS(OS_ALL), NULL },
    { _WT("底图"),   _WT("imageFile"),   _WT("PNG 图片文件（可空）"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("底图模式"), _WT("imageMode"), _WT("0=填充 1=适应 2=居中"), UD_PICK_INT, _PROP_OS(OS_ALL), s_imagePick },
    { _WT("背景不透明度"), _WT("bgOpacity"), _WT("0-100，只影响背景"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("磨砂"),   _WT("frosted"),    _WT("背景模糊/磨砂效果"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("跟随DPI"), _WT("dpiScale"),   _WT("跟随窗口 DPI 缩放"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    FROST_BLUR_PROP
};

static UNIT_PROPERTY s_buttonProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),   _WT("caption"),    NULL,        UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("背景色"), _WT("backColor"),  NULL,        UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"), _WT("foreColor"),  NULL,        UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("圆角"),   _WT("radius"),     _WT("像素"), UD_INT,   _PROP_OS(OS_ALL), NULL },
    { _WT("启用"),   _WT("enabled"),    NULL,        UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),   _WT("fontSize"),   _WT("像素"), UD_INT,   _PROP_OS(OS_ALL), NULL },
    EFFECT_PROPS,
    { _WT("底图"),   _WT("imageFile"),  _WT("PNG 图片文件（可空）"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("底图模式"), _WT("imageMode"), _WT("0=填充 1=适应 2=居中"), UD_PICK_INT, _PROP_OS(OS_ALL), s_imagePick },
    { _WT("背景不透明度"), _WT("bgOpacity"), _WT("0-100，只影响背景"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("磨砂"),   _WT("frosted"),    _WT("背景模糊/磨砂效果"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("跟随DPI"), _WT("dpiScale"),   _WT("跟随窗口 DPI 缩放"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),   _WT("fontName"),   _WT("字体名称"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),   _WT("fontBold"),   NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),   _WT("fontItalic"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"), _WT("fontUnderline"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"), _WT("靠左/居中/靠右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("垂直对齐"), _WT("textValign"), _WT("顶部/居中/底部"), UD_PICK_INT, _PROP_OS(OS_ALL), s_valignPick },
    ATTACHED_LAYOUT_PROPS,
    FROST_BLUR_PROP
};

static UNIT_PROPERTY s_menuProps[] =
{
    FIXED_PROPS,
    { _WT("菜单项"), _WT("items"),      _WT("每行一个；行首两个空格=子项"), UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),   _WT("fontSize"),   _WT("像素"),           UD_INT,   _PROP_OS(OS_ALL), NULL },
    { _WT("背景色"), _WT("backColor"),  NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"), _WT("foreColor"),  NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("圆角"),   _WT("radius"),     _WT("像素"),           UD_INT,   _PROP_OS(OS_ALL), NULL },
    { _WT("方向"),   _WT("orientation"),_WT("0=水平 1=垂直"),  UD_PICK_INT, _PROP_OS(OS_ALL), s_orientPick },
    { _WT("底图"),   _WT("imageFile"),  _WT("PNG 菜单栏底图"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("底图模式"), _WT("imageMode"),_WT("0=填充 1=适应 2=铺满"), UD_PICK_INT, _PROP_OS(OS_ALL), s_imagePick },
    { _WT("背景不透明度"), _WT("bgOpacity"), _WT("0-100，只影响菜单背景"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("磨砂"),   _WT("frosted"),    _WT("背景模糊/磨砂效果"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("置入标题栏"), _WT("inTitleBar"), _WT("菜单显示在 WPF 窗口标题栏内"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("跟随DPI"), _WT("dpiScale"), _WT("跟随窗口 DPI 缩放"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("对齐"),   _WT("align"),     _WT("靠左 / 居中 / 靠右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("字体"),   _WT("fontName"),  _WT("字体名称"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),   _WT("fontBold"),  NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),   _WT("fontItalic"),NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"), _WT("fontUnderline"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    FROST_BLUR_PROP,
    { _WT("菜单模式"), _WT("menuMode"), _WT("0=菜单栏 1=右键菜单"), UD_PICK_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("目标组件"), _WT("contextTarget"), _WT("右键菜单绑定的组件句柄（运行期）"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("目标组件ID"), _WT("contextTargetId"), _WT("右键菜单绑定的组件 ID（同一窗体）"), UD_INT, _PROP_OS(OS_ALL), NULL }
};

// ---------------------------------------------------------------------------
// 布局组件（A05-A09）

static UNIT_PROPERTY s_gridProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    { _WT("列定义"), _WT("columns"), _WT("逗号分隔：100=固定像素，1*=比例，auto=自动；留空=两等列"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("行定义"), _WT("rows"),    _WT("逗号分隔，规则同列定义；留空=按子组件自动分行"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("列间距"), _WT("gapX"),    _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("行间距"), _WT("gapY"),    _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_stackProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    { _WT("方向"),   _WT("orientation"), _WT("垂直 / 水平"), UD_PICK_INT, _PROP_OS(OS_ALL), s_stackPick },
    { _WT("间距"),   _WT("spacing"),     _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("拉伸"),   _WT("stretch"),     _WT("子组件拉伸到容器宽度/高度"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_dockProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_wrapProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    { _WT("方向"),     _WT("orientation"), _WT("垂直 / 水平"), UD_PICK_INT, _PROP_OS(OS_ALL), s_stackPick },
    { _WT("水平间距"), _WT("gapX"),        _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("垂直间距"), _WT("gapY"),        _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_canvasProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_borderProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_labelProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),   _WT("text"),      NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),   _WT("fontName"),  NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),   _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),   _WT("bold"),      NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),   _WT("italic"),    NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"), _WT("underline"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("水平对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("垂直对齐"), _WT("textValign"), _WT("上/中/下"), UD_PICK_INT, _PROP_OS(OS_ALL), s_valignPick },
    LAYOUT_SKIN_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("无边框"),   _WT("borderless"),   NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("底图"),     _WT("imageFile"),   _WT("PNG/JPG 图片"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("底图模式"), _WT("imageMode"),   _WT("填充/适应/居中"), UD_PICK_INT, _PROP_OS(OS_ALL), s_imagePick },
    { _WT("磨砂"),     _WT("frost"),       _WT("底图模糊 + 半透明底色"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("模糊半径"), _WT("frostBlur"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),      _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),   _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
};
static UNIT_PROPERTY s_scrollProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

// B02 编辑框：单行/多行输入，原生回退用标准 EDIT 子窗口。
static UNIT_PROPERTY s_editProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),     _WT("text"),       NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("提示文字"), _WT("hint"),       _WT("文本为空时显示的提示"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),   NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),       NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),     NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("水平对齐"), _WT("textAlign"),  _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("垂直对齐"), _WT("textValign"), _WT("上/中/下"), UD_PICK_INT, _PROP_OS(OS_ALL), s_valignPick },
    { _WT("多行"),     _WT("multiline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("只读"),     _WT("readOnly"),   NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("最大长度"), _WT("maxLength"),  _WT("字符数，0 = 不限"), UD_INT, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), _WT("背景透明，边框保持不透明"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

// B03 密码框：单行密码输入，掩码字符可改。
static UNIT_PROPERTY s_passwordProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),     _WT("text"),        NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("提示文字"), _WT("hint"),        _WT("文本为空时显示的提示"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),    NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),    _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),        NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),      NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("密码字符"), _WT("passwordChar"), _WT("掩码字符，默认 ●"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("只读"),     _WT("readOnly"),    NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("最大长度"), _WT("maxLength"),   _WT("字符数，0 = 不限"), UD_INT, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),      _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),   _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), _WT("背景透明，边框保持不透明"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

// B04 富文本框：多行富文本编辑（原生回退为纯文本多行 EDIT）。
static UNIT_PROPERTY s_richTextProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),     _WT("text"),      NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("提示文字"), _WT("hint"),      _WT("文本为空时显示的提示"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),      NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),    NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("水平对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("垂直对齐"), _WT("textValign"), _WT("上/中/下"), UD_PICK_INT, _PROP_OS(OS_ALL), s_valignPick },
    { _WT("只读"),     _WT("readOnly"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),    _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), _WT("背景透明，边框保持不透明"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

// B05 复选框：文字 + 选中框，可带背景/磨砂。
static UNIT_PROPERTY s_checkProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),     _WT("text"),      NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("选中"),     _WT("checked"),   NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),      NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),    NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("启用"),     _WT("enabled"),   NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),    _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), _WT("背景透明，边框保持不透明"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

// B06 单选按钮：组内互斥。
static UNIT_PROPERTY s_radioProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),     _WT("text"),      NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("选中"),     _WT("checked"),   NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("组名"),     _WT("group"),     _WT("同组单选按钮互斥；空=按父容器分组"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),      NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),    NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("启用"),     _WT("enabled"),   NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),    _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), _WT("背景透明，边框保持不透明"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_toggleProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),     _WT("text"),      NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("选中"),     _WT("checked"),   NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),      NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),    NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("选中前景色"), _WT("checkedForeColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("选中背景色"), _WT("checkedBackColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),    _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), _WT("背景透明，边框保持不透明"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_comboProps[] =
{
    FIXED_PROPS,
    { _WT("项目"),     _WT("items"),      _WT("一行一个项目"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("选中项"),   _WT("selectedIndex"), NULL, UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("可编辑"),   _WT("editable"),   NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("文本"),     _WT("text"),       _WT("可编辑时的文本"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),   NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),       NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),     NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"),  _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_numberProps[] =
{
    FIXED_PROPS,
    { _WT("数值"),     _WT("value"),      NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("最小值"),   _WT("min"),        NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("最大值"),   _WT("max"),        NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("步长"),     _WT("step"),       NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("小数位"),   _WT("decimals"),   _WT("0-6"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),   NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),       NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),     NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"),  _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_sliderProps[] =
{
    FIXED_PROPS,
    { _WT("最小值"),   _WT("min"),        NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("最大值"),   _WT("max"),        NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("数值"),     _WT("value"),      NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("步长"),     _WT("step"),       NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("方向"),     _WT("orientation"),_WT("0=水平 1=垂直"), UD_PICK_INT, _PROP_OS(OS_ALL), s_orientPick },
    { _WT("显示数值"), _WT("showValue"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),   NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),       NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),     NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"),  _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_progressProps[] =
{
    FIXED_PROPS,
    { _WT("最小值"),   _WT("min"),        NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("最大值"),   _WT("max"),        NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("数值"),     _WT("value"),      NULL, UD_DOUBLE, _PROP_OS(OS_ALL), NULL },
    { _WT("方向"),     _WT("orientation"),_WT("0=水平 1=垂直"), UD_PICK_INT, _PROP_OS(OS_ALL), s_orientPick },
    { _WT("显示文本"), _WT("showText"),   NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("不确定"),   _WT("indeterminate"), _WT("跑马灯"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("系统样式"), _WT("systemStyle"), _WT("默认真，使用系统进度条"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("背景图片"), _WT("bgImage"),    _WT("未加载图片，PNG/GIF（可为空）"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("填充图片"), _WT("fillImage"),  _WT("已加载图片，PNG/GIF（可为空）"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("位置图片"), _WT("thumbImage"), _WT("当前位置提示图片，PNG/GIF（可为空）"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("图片模式"), _WT("imageMode"),  _WT("0=拉伸 1=等比填充"), UD_PICK_INT, _PROP_OS(OS_ALL), s_imagePick },
    { _WT("字体"),     _WT("fontName"),   NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),       NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),     NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"),  _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static char s_spinStylePick[] = "环形\0" "圆点\0" "脉冲\0" "\0";

static UNIT_PROPERTY s_loadingProps[] =
{
    FIXED_PROPS,
    { _WT("样式"),     _WT("style"),      _WT("0=环形 1=圆点 2=脉冲"), UD_PICK_INT, _PROP_OS(OS_ALL), s_spinStylePick },
    { _WT("线宽"),     _WT("lineWidth"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("半径"),     _WT("radiusPx"),   _WT("0=自动"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("旋转速度"), _WT("speed"),      _WT("度/秒"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("自动播放"), _WT("autoPlay"),   NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"),   _WT("foreColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_dataProps[] =
{
    FIXED_PROPS
};

static UNIT_PROPERTY s_datasetProps[] =
{
    FIXED_PROPS,
    { _WT("项目"),   _WT("items"),   _WT("一行一个项目，列之间 TAB 分隔"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("列定义"), _WT("columns"), _WT("名称:120,说明:260"), UD_TEXT, _PROP_OS(OS_ALL), NULL }
};

static UNIT_PROPERTY s_statusProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),     _WT("text"),      _WT("左侧状态文本"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("右侧文本"), _WT("rightText"), _WT("状态栏右侧文本"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),      NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),    NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS,
    ATTACHED_LAYOUT_PROPS
};

static char s_shapeTypePick[] = "矩形\0" "椭圆\0" "线\0" "路径\0" "\0";
static char s_lineDirPick[] = "水平\0" "垂直\0" "斜线\0" "\0";
static UNIT_PROPERTY s_shapeProps[] =
{
    FIXED_PROPS,
    { _WT("形状"),     _WT("shapeType"),  _WT("矩形/椭圆/线/路径"), UD_PICK_INT, _PROP_OS(OS_ALL), s_shapeTypePick },
    { _WT("填充色"),   _WT("fillColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("线条色"),   _WT("strokeColor"),NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("线宽"),     _WT("strokeWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("圆角"),     _WT("radius"),     _WT("矩形使用"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("路径数据"), _WT("pathData"),   _WT("WPF Path mini-language，如 M 0,0 L 100,0 L 100,100 Z"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("不透明度"), _WT("opacity"),    _WT("0-100，只影响填充"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("线方向"),   _WT("lineDir"),    _WT("0=水平 1=垂直 2=斜线"), UD_PICK_INT, _PROP_OS(OS_ALL), s_lineDirPick },
    ATTACHED_LAYOUT_PROPS
};

static char s_mediaStretchPick[] = "适应\0" "填充\0" "原始\0" "拉伸\0" "\0";
static UNIT_PROPERTY s_mediaProps[] =
{
    FIXED_PROPS,
    { _WT("文件"),       _WT("file"),       _WT("视频文件；支持 Alpha MOV（ProRes 4444/QTRLE/PNG）"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_videoPick },
    { _WT("自动播放"),   _WT("autoplay"),   NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("循环"),       _WT("loop"),       NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("静音"),       _WT("mute"),       NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("音量"),       _WT("volume"),     _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("显示控件"),   _WT("controls"),   _WT("播放/时间轴/时间/帧"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("帧模式"),     _WT("frameMode"),  _WT("显示帧号而不是时间"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("比例"),       _WT("stretch"),    _WT("适应/填充/原始/拉伸"), UD_PICK_INT, _PROP_OS(OS_ALL), s_mediaStretchPick },
    { _WT("当前时间"),   _WT("time"),       _WT("毫秒；设置=跳转"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("当前帧"),     _WT("frame"),      _WT("设置=跳转到帧"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("总时间"),     _WT("duration"),   _WT("毫秒（只读）"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("总帧数"),     _WT("frames"),     _WT("只读"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("透明背景"),   _WT("transparent"),_WT("Alpha 视频透出下层"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS
};

static UNIT_PROPERTY s_webProps[] =
{
    FIXED_PROPS,
    { _WT("网址"),       _WT("url"),       _WT("初始地址"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("开发者工具"), _WT("devTools"),  _WT("允许 F12 / 打开 DevTools"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("用户数据目录"), _WT("userDataFolder"), _WT("空=默认"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("抓包"),       _WT("capture"),   _WT("记录请求/响应"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("过滤"),       _WT("filter"),    _WT("URL 通配符，分号分隔；空=全部"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("重定向"),     _WT("redirect"),  _WT("原URL|新URL，一行一个"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("拦截"),       _WT("intercept"), _WT("暂停请求，等事件回调再放行/改包"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("注入脚本"),   _WT("inject"),    _WT("页面创建时执行"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("圆角"),       _WT("radius"),    _WT("像素；网页显示区按圆角裁剪，0 = 直角"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS
};

static char s_notifyTypePick[] = "信息\0" "成功\0" "警告\0" "错误\0" "\0";
static UNIT_PROPERTY s_trayProps[] =
{
    FIXED_PROPS,
    { _WT("图标"),     _WT("icon"),      _WT("ICO/BMP 文件；留空用系统默认图标"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_icoPick },
    { _WT("提示文字"), _WT("tip"),       _WT("鼠标悬停提示"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("菜单项"),   _WT("menuItems"), _WT("右键菜单，一行一个；支持 * / # / -"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("显示"),     _WT("visible"),   NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL }
};

static UNIT_PROPERTY s_toolbarProps[] =
{
    FIXED_PROPS,
    { _WT("项目"),     _WT("items"),     _WT("一行一个；支持 * 勾选 / # 禁用 / - 分隔线 / @图标|文字"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("图标大小"), _WT("iconSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("显示文字"), _WT("showText"),  NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("方向"),     _WT("orientation"), _WT("0=水平 1=垂直"), UD_PICK_INT, _PROP_OS(OS_ALL), s_orientPick },
    { _WT("间距"),     _WT("spacing"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),      NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),    NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS,
    ATTACHED_LAYOUT_PROPS
};

static UNIT_PROPERTY s_notifyProps[] =
{
    FIXED_PROPS,
    { _WT("标题"),       _WT("title"),      NULL, UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("文本"),       _WT("text"),       NULL, UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("类型"),       _WT("notifyType"), _WT("0=信息 1=成功 2=警告 3=错误"), UD_PICK_INT, _PROP_OS(OS_ALL), s_notifyTypePick },
    { _WT("图标"),       _WT("icon"),       _WT("可选 PNG/BMP 图标；留空用类型图标"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("可关闭"),     _WT("closable"),   NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("自动关闭"),   _WT("autoClose"),  _WT("毫秒，0=不自动"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),       _WT("fontName"),   NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),       _WT("fontSize"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),       _WT("bold"),       NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),       _WT("italic"),     NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),     _WT("underline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"),   _WT("textAlign"),  _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),     _WT("foreColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),     _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"),   _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("透明背景"),   _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS,
    ATTACHED_LAYOUT_PROPS
};

static UNIT_PROPERTY s_pagerProps[] =
{
    FIXED_PROPS,
    { _WT("分页模式"), _WT("pagerMode"), _WT("0=自动计算 1=外部计算"), UD_PICK_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("当前页"),   _WT("page"),      _WT("0 基"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("每页条数"), _WT("pageSize"),  NULL, UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("总条数"),   _WT("total"),     NULL, UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("总页数"),   _WT("totalPages"),_WT("外部模式使用"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  NULL, UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"),   _WT("foreColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("背景色"),   _WT("backColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("数据源"),   _WT("dataSource"),   _WT("数据集合句柄；运行期由「绑定数据集合」命令设置"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("数据源ID"), _WT("dataSourceId"), _WT("数据集合组件 ID；同一窗体内设计期绑定"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("自动刷新"), _WT("autoRefresh"),  _WT("数据集合增删改/排序后自动刷新"), UD_BOOL, _PROP_OS(OS_ALL), NULL }
};

static UNIT_PROPERTY s_listProps[] =
{
    FIXED_PROPS,
    { _WT("项目"),     _WT("items"),      _WT("一行一个项目"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("选中项"),   _WT("selectedIndex"), NULL, UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("多选"),     _WT("multiSelect"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("显示滚动条"), _WT("showScroll"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),   NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),       NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),     NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"),  _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_viewProps[] ={
    FIXED_PROPS,
    { _WT("项目"),     _WT("items"),      _WT("一行一个项目，列之间用 TAB 分隔"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("列定义"),   _WT("columns"),    _WT("名称:120,说明:260"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("选中项"),   _WT("selectedIndex"), NULL, UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("多选"),     _WT("multiSelect"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("显示滚动条"), _WT("showScroll"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("显示模式"), _WT("viewMode"),   _WT("0=列表 1=详情"), UD_PICK_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),   NULL, UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),   _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),       NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),     NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"),  NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"),   _WT("foreColor"),  NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS,
    { _WT("交替背景色"), _WT("altRowColor"), _WT("数据表格奇数行背景"), UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("可编辑"), _WT("editable"), _WT("数据表格允许双击编辑单元格"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("显示行号"), _WT("showRowNo"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("数据源"),      _WT("dataSource"),   _WT("数据集合句柄；运行期由「绑定数据集合」命令设置"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("数据源ID"),    _WT("dataSourceId"), _WT("数据集合组件 ID；同一窗体内设计期绑定"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("自动列"),      _WT("autoColumns"),  _WT("绑定后自动套用数据集合的列定义"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("自动刷新"),    _WT("autoRefresh"),  _WT("数据集合增删改/排序后自动刷新"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("分页条"),      _WT("pager"),        _WT("分页条句柄；设置后只显示当前页"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("分页条ID"),    _WT("pagerId"),      _WT("分页条组件 ID；同一窗体内设计期绑定"), UD_INT, _PROP_OS(OS_ALL), NULL }
};

static char s_imageModePick[] = "填充\0" "适应\0" "居中\0" "平铺\0" "\0";
static UNIT_PROPERTY s_imageProps[] =
{
    FIXED_PROPS,
    { _WT("图片地址"), _WT("source"),   _WT("本地路径或 http(s) 网络地址"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("显示模式"), _WT("imageMode"),_WT("填充/适应/居中/平铺"), UD_PICK_INT, _PROP_OS(OS_ALL), s_imageModePick },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS,
    { _WT("动画"), _WT("animation"), _WT("GAF 的 timeline 名/ID，如 IDLE、ATTACK；空=自动选择"), UD_TEXT, _PROP_OS(OS_ALL), NULL }
};

static UNIT_PROPERTY s_linkProps[] =
{
    FIXED_PROPS,
    { _WT("文本"),     _WT("text"),      NULL, UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("链接地址"), _WT("url"),       NULL, UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),      NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),    NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("已访问色"), _WT("visitedColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("悬停色"),   _WT("hoverColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_tipProps[] =
{
    FIXED_PROPS,
    { _WT("提示文本"), _WT("text"),      NULL, UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("自动隐藏"), _WT("autoHide"),  _WT("毫秒；0=不自动隐藏"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("字体"),     _WT("fontName"),  NULL, UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),     _WT("fontSize"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("粗体"),     _WT("bold"),      NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("斜体"),     _WT("italic"),    NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("下划线"),   _WT("underline"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("文本对齐"), _WT("textAlign"), _WT("左/中/右"), UD_PICK_INT, _PROP_OS(OS_ALL), s_alignPick },
    { _WT("前景色"),   _WT("foreColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("无边框"),   _WT("borderless"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("边框粗细"), _WT("borderWidth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),     _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"),_WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),  _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("透明背景"), _WT("transparentBg"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_separatorProps[] =
{
    FIXED_PROPS,
    { _WT("方向"),     _WT("orient"),    _WT("0=水平 1=垂直"), UD_PICK_INT, _PROP_OS(OS_ALL), s_orientPick },
    { _WT("线宽"),     _WT("thickness"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("线条颜色"), _WT("lineColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS
};

static UNIT_PROPERTY s_dateProps[] =
{
    FIXED_PROPS,
    { _WT("日期"),     _WT("date"),      _WT("yyyy-MM-dd"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("格式"),     _WT("format"),    _WT("显示格式"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("最小日期"), _WT("minDate"),   _WT("yyyy-MM-dd"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("最大日期"), _WT("maxDate"),   _WT("yyyy-MM-dd"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("显示周数"), _WT("showWeek"),  NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("可编辑"),   _WT("editable"),  NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_calendarProps[] =
{
    FIXED_PROPS,
    { _WT("选中日期"), _WT("date"),      _WT("yyyy-MM-dd"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("最小日期"), _WT("minDate"),   _WT("yyyy-MM-dd"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("最大日期"), _WT("maxDate"),   _WT("yyyy-MM-dd"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("显示周数"), _WT("showWeek"),  NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("显示今天"), _WT("showToday"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("选择模式"), _WT("selectMode"),_WT("单日/日期范围/多选"), UD_PICK_INT, _PROP_OS(OS_ALL), s_calModePick },
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_colorProps[] =
{
    FIXED_PROPS,
    { _WT("颜色"),       _WT("color"),     _WT("COLORREF 颜色值"), UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("透明度"),     _WT("alpha"),     _WT("0-255"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("显示透明度"), _WT("showAlpha"), _WT("调色板里显示透明度滑杆"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("预设色板"),   _WT("presets"),   _WT("#RRGGBB，每行一个；空=内置色板"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),       _WT("fontSize"),  _WT("颜色文本字号"), UD_INT, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS,
    { _WT("面板模式"), _WT("panelMode"), _WT("真=直接在组件里显示整块取色面板"), UD_BOOL, _PROP_OS(OS_ALL), NULL }
};

static UNIT_PROPERTY s_groupProps[] =
{
    FIXED_PROPS,
    { _WT("标题"),   _WT("title"),     _WT("分组标题"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),   _WT("fontSize"),  _WT("像素"),     UD_INT,  _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"), _WT("foreColor"), NULL,            UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    { _WT("组件效果"), _WT("effect"),      _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),   _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_tabsProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    { _WT("当前页（0 基）"), _WT("tabIndex"), _WT("从 0 开始的页索引"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("标签项"), _WT("tabItems"), _WT("每行一个标签；默认 标签1/2/3"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("表头方向"), _WT("headerPos"), _WT("上方/下方/左侧/右侧"), UD_PICK_INT, _PROP_OS(OS_ALL), s_tabPosPick },
    { _WT("表头文字"), _WT("textVert"), _WT("横排/竖排"), UD_PICK_INT, _PROP_OS(OS_ALL), s_tabTextPick },
    { _WT("隐藏表头"), _WT("hideHeader"), NULL, UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("表头背景色"), _WT("headerBg"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("表头选中色"), _WT("headerSel"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("表头文字色"), _WT("headerFg"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("表头图片"), _WT("headerImage"), _WT("PNG 表头底图"), UD_FILE_NAME, _PROP_OS(OS_ALL), s_pngPick },
    { _WT("标签页底色"), _WT("pageBg"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("默认配色"), _WT("defaultColors"), _WT("真=使用内置默认配色，忽略上面颜色"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("表头宽度"), _WT("headerWidth"), _WT("像素，0=自动"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("表头高度"), _WT("headerHeight"), _WT("像素，0=自动"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("管理标签页"), _WT("manageTabs"), _WT("设为“真”打开标题管理窗口（自动复位）"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("显示翻页按钮"), _WT("headerNav"), _WT("表头两端显示 ◀ ▶/▲ ▼"), UD_BOOL, _PROP_OS(OS_ALL), NULL },
    { _WT("组件效果"), _WT("effect"),      _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),   _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_expandProps[] =
{
    FIXED_PROPS,
    { _WT("标题"),   _WT("title"),     _WT("展开面板标题"), UD_TEXT, _PROP_OS(OS_ALL), NULL },
    { _WT("字号"),   _WT("fontSize"),  _WT("像素"),         UD_INT,  _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"), _WT("foreColor"), NULL,                UD_COLOR, _PROP_OS(OS_ALL), NULL },
    LAYOUT_SKIN_PROPS,
    { _WT("展开"),   _WT("expanded"),  _WT("是否展开"),     UD_BOOL, _PROP_OS(OS_ALL), NULL },
    ATTACHED_LAYOUT_PROPS,
    { _WT("组件效果"), _WT("effect"),      _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),   _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

static UNIT_PROPERTY s_splitProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    FROST_PROPS
};

static UNIT_PROPERTY s_popupProps[] =
{
    FIXED_PROPS,
    LAYOUT_SKIN_PROPS,
    ATTACHED_LAYOUT_PROPS,
    { _WT("组件效果"), _WT("effect"),      _WT("0=无 1=投影 2=外发光 3=模糊"), UD_PICK_INT, _PROP_OS(OS_ALL), s_effectPick },
    { _WT("效果颜色"), _WT("effectColor"), NULL, UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("效果模糊"), _WT("effectBlur"),  _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果深度"), _WT("effectDepth"), _WT("像素"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果方向"), _WT("effectDir"),   _WT("0-360"), UD_INT, _PROP_OS(OS_ALL), NULL },
    { _WT("效果不透明度"), _WT("effectOpacity"), _WT("0-100"), UD_INT, _PROP_OS(OS_ALL), NULL },
    FROST_PROPS
};

// ---------------------------------------------------------------------------
// 事件

static EVENT_ARG_INFO2 s_sizeArgs[] =
{
    { _WT("宽度"), _WT("改变后的宽度"), 0, SDT_INT },
    { _WT("高度"), _WT("改变后的高度"), 0, SDT_INT },
};

static EVENT_ARG_INFO2 s_menuArgs[] =
{
    { _WT("索引"), _WT("顶层菜单项索引（从 0 开始）；子项单击时仍是其顶层父项的索引"), 0, SDT_INT },
    { _WT("文本"), _WT("顶层项为自身文本；子项为 父项/子项，例如 文件/新建"), 0, SDT_TEXT },
};

static EVENT_INFO2 s_winEvents[] =
{
    { _WT("尺寸被改变"), _WT("组件尺寸发生变化后触发"), EV_IS_VER2, 2, s_sizeArgs, _SDT_NULL },
};

static EVENT_INFO2 s_panelEvents[] =
{
    { _WT("被单击"), _WT("在面板空白处单击时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
};

static EVENT_INFO2 s_labelEvents[] =
{
    { _WT("被单击"), _WT("标签被单击时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
};

static EVENT_ARG_INFO2 s_textArgs[] =
{
    { _WT("文本"), _WT("改变后的文本"), 0, SDT_TEXT },
};

static EVENT_INFO2 s_editEvents[] =
{
    { _WT("文本被改变"), _WT("编辑框内容变化后触发，参数为新文本"), EV_IS_VER2, 1, s_textArgs, _SDT_NULL },
    { _WT("按下回车"),   _WT("单行编辑框按回车、或多行编辑框按 Ctrl+回车时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
};

static EVENT_INFO2 s_richTextEvents[] =
{
    { _WT("文本被改变"), _WT("富文本框内容变化后触发，参数为新文本"), EV_IS_VER2, 1, s_textArgs, _SDT_NULL },
};

static EVENT_ARG_INFO2 s_checkArgs[] =
{
    { _WT("选中"), _WT("1=选中 0=未选中"), 0, SDT_INT },
};

static EVENT_INFO2 s_checkEvents[] =
{
    { _WT("选中被改变"), _WT("选中状态变化后触发，参数 1=选中 0=未选中"), EV_IS_VER2, 1, s_checkArgs, _SDT_NULL },
};

static EVENT_ARG_INFO2 s_comboSelArgs[] =
{
    { _WT("索引"), _WT("当前选中项索引（0 基）"), 0, SDT_INT },
};

static EVENT_INFO2 s_comboEvents[] =
{
    { _WT("选中项被改变"), _WT("组合框选中项变化后触发"), EV_IS_VER2, 1, s_comboSelArgs, _SDT_NULL },
    { _WT("文本被改变"),   _WT("可编辑组合框的文本变化后触发"), EV_IS_VER2, 1, s_textArgs, _SDT_NULL },
};

static EVENT_ARG_INFO2 s_listArgs[] =
{
    { _WT("索引"), _WT("当前选中项索引（0 基）"), 0, SDT_INT },
    { _WT("文本"), _WT("当前选中项文本"), 0, SDT_TEXT },
};

static EVENT_INFO2 s_listEvents[] =
{
    { _WT("选择改变"), _WT("列表框选中项变化后触发"), EV_IS_VER2, 2, s_listArgs, _SDT_NULL },
};
static EVENT_INFO2 s_pageEvents[] =
{
    { _WT("页码改变"), _WT("当前页码变化后触发，参数为 0 基页码"), EV_IS_VER2, 1, s_comboSelArgs, _SDT_NULL },
};
static EVENT_INFO2 s_notifyEvents[] =
{
    { _WT("被单击"), _WT("通知条正文被单击时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
    { _WT("关闭"),   _WT("点击关闭按钮或自动关闭时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
};
static EVENT_INFO2 s_toolbarEvents[] =
{
    { _WT("项目被单击"), _WT("工具栏项目被单击时触发，参数为索引和文本"), EV_IS_VER2, 2, s_listArgs, _SDT_NULL },
};
static EVENT_INFO2 s_shapeEvents[] =
{
    { _WT("被单击"), _WT("形状被单击时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
};
static EVENT_ARG_INFO2 s_mediaPosArgs[] =
{
    { _WT("时间"), _WT("当前毫秒"), 0, SDT_INT },
    { _WT("帧"),   _WT("当前帧号"), 0, SDT_INT },
};
static EVENT_ARG_INFO2 s_mediaErrArgs[] =
{
    { _WT("错误"), _WT("错误信息"), 0, SDT_TEXT },
};
static EVENT_ARG_INFO2 s_webTextArgs[] =
{
    { _WT("文本"), _WT("URL/JSON/消息"), 0, SDT_TEXT },
};
static EVENT_INFO2 s_webEvents[] =
{
    { _WT("导航完成"), _WT("参数为 URL"), EV_IS_VER2, 1, s_webTextArgs, _SDT_NULL },
    { _WT("网络请求"), _WT("参数为请求 JSON（含 id/url/method）"), EV_IS_VER2, 1, s_webTextArgs, _SDT_NULL },
    { _WT("网络响应"), _WT("参数为响应 JSON（含 id/status/headers）"), EV_IS_VER2, 1, s_webTextArgs, _SDT_NULL },
    { _WT("控制台"),   _WT("参数为控制台文本"), EV_IS_VER2, 1, s_webTextArgs, _SDT_NULL },
    { _WT("错误"),     _WT("参数为错误文本"), EV_IS_VER2, 1, s_webTextArgs, _SDT_NULL },
};
static EVENT_INFO2 s_mediaEvents[] =
{
    { _WT("打开完成"), _WT("参数为总毫秒/总帧数"), EV_IS_VER2, 2, s_mediaPosArgs, _SDT_NULL },
    { _WT("位置改变"), _WT("参数为当前毫秒/当前帧"), EV_IS_VER2, 2, s_mediaPosArgs, _SDT_NULL },
    { _WT("播放完成"), _WT("播放到结尾"), EV_IS_VER2, 0, NULL, _SDT_NULL },
    { _WT("错误"),     _WT("打开/解码/导出失败"), EV_IS_VER2, 1, s_mediaErrArgs, _SDT_NULL },
};
static EVENT_INFO2 s_trayEvents[] =
{
    { _WT("被单击"),     _WT("托盘图标左键单击"), EV_IS_VER2, 0, NULL, _SDT_NULL },
    { _WT("被双击"),     _WT("托盘图标左键双击"), EV_IS_VER2, 0, NULL, _SDT_NULL },
    { _WT("菜单项被单击"), _WT("托盘右键菜单项被单击"), EV_IS_VER2, 2, s_listArgs, _SDT_NULL },
};

static EVENT_ARG_INFO2 s_numberArgs[] =
{
    { _WT("数值"), _WT("当前数值"), 0, SDT_DOUBLE },
};

static EVENT_INFO2 s_numberEvents[] =
{
    { _WT("数值被改变"), _WT("数值框数值变化后触发"), EV_IS_VER2, 1, s_numberArgs, _SDT_NULL },
};

static EVENT_ARG_INFO2 s_boolArgs[] =
{
    { _WT("成功"), _WT("真=加载成功"), 0, SDT_BOOL },
};

static EVENT_INFO2 s_imageEvents[] =
{
    { _WT("被单击"), _WT("图片框被单击时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
    { _WT("加载完成"), _WT("图片加载完成时触发"), EV_IS_VER2, 1, s_boolArgs, _SDT_NULL },
};

static EVENT_INFO2 s_linkEvents[] =
{
    { _WT("被单击"), _WT("超链接被单击时触发，参数=链接地址"), EV_IS_VER2, 1, s_textArgs, _SDT_NULL },
};

static EVENT_INFO2 s_dateEvents[] =
{
    { _WT("日期改变"), _WT("日期选择改变后触发，参数为新日期文本"), EV_IS_VER2, 1, s_textArgs, _SDT_NULL },
};

static EVENT_INFO2 s_calendarEvents[] =
{
    { _WT("日期改变"), _WT("日历选中日期改变后触发，参数为新日期文本"), EV_IS_VER2, 1, s_textArgs, _SDT_NULL },
};

static EVENT_INFO2 s_colorEvents[] =
{
    { _WT("颜色改变"), _WT("颜色改变后触发，参数为 #RRGGBB 文本"), EV_IS_VER2, 1, s_textArgs, _SDT_NULL },
};

static EVENT_INFO2 s_buttonEvents[] =
{
    { _WT("被单击"), _WT("按钮被单击时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
};

static EVENT_INFO2 s_menuEvents[] =
{
    { _WT("菜单项被单击"), _WT("菜单栏中的菜单项被单击时触发"), EV_IS_VER2, 2, s_menuArgs, _SDT_NULL },
};

static EVENT_ARG_INFO2 s_indexArgs[] =
{
    { _WT("值"), _WT("新的索引/状态/位置"), 0, SDT_INT },
};

static EVENT_INFO2 s_tabsEvents[] =
{
    { _WT("页改变"), _WT("当前页变化后触发，参数为新的页索引"), EV_IS_VER2, 1, s_indexArgs, _SDT_NULL },
};

static EVENT_INFO2 s_expandEvents[] =
{
    { _WT("展开改变"), _WT("展开/收起后触发，参数 1=展开 0=收起"), EV_IS_VER2, 1, s_indexArgs, _SDT_NULL },
};

static EVENT_INFO2 s_splitEvents[] =
{
    { _WT("位置改变"), _WT("拖动结束后触发，参数为新位置（屏幕像素）"), EV_IS_VER2, 1, s_indexArgs, _SDT_NULL },
};

// ---------------------------------------------------------------------------
// 命令表：成员命令 category = -1；全局命令按类别分组（1=Unicode、2=对话框、3=数据与文本）

static ARG_INFO s_textArg[] =
{
    { _WT("文本"), _WT("要加入/设置的文本"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_rtfArg[] =
{
    { _WT("RTF"), _WT("RTF 格式的富文本内容"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_imageArg[] =
{
    { _WT("图片文件"), _WT("要加入的图片文件路径（png/jpg/bmp/gif/tif）"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_boolArg[] =
{
    { _WT("启用"), _WT("真 = 所有文本按 UTF-8 处理（Unicode）"), 0, 0, SDT_BOOL, 0, 0 },
};
static ARG_INFO s_handleArg[] =
{
    { _WT("组件句柄"), _WT("用组件的 取XXX句柄 命令取得"), 0, 0, SDT_INT, 0, 0 },
};
static ARG_INFO s_dialogMsgArgs[] =
{
    { _WT("内容"), _WT("消息框正文"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("标题"), _WT("消息框标题；不填用默认标题"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("超时"), _WT("毫秒；0=不超时，到点自动关闭并返回 2（取消）"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_dialogQuestionArgs[] =
{
    { _WT("内容"), _WT("询问框正文"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("标题"), _WT("询问框标题；不填用默认标题"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("按钮"), _WT("0=确定 1=是/否 2=是/否/取消"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
    { _WT("超时"), _WT("毫秒；0=不超时，到点自动关闭并返回 2（取消）"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_openFileArgs[] =
{
    { _WT("标题"), _WT("对话框标题"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("过滤器"), _WT("如 文本文件 (*.txt)|*.txt|所有文件 (*.*)|*.*"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("初始目录"), _WT("打开时的目录"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
};
static ARG_INFO s_saveFileArgs[] =
{
    { _WT("标题"), _WT("对话框标题"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("过滤器"), _WT("如 文本文件 (*.txt)|*.txt|所有文件 (*.*)|*.*"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("默认文件名"), _WT("保存时的默认文件名"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
};
static ARG_INFO s_folderArgs[] =
{
    { _WT("标题"), _WT("选择文件夹对话框标题"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("初始目录"), _WT("打开时的目录"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
};
static ARG_INFO s_binArg[] =
{
    { _WT("UTF8字节集"), _WT("UTF-8 编码的字节集"), 0, 0, SDT_BIN, 0, 0 },
};
static ARG_INFO s_handleBinArgs[] =
{
    { _WT("组件句柄"), _WT("用组件的 取XXX句柄 命令取得"), 0, 0, SDT_INT, 0, 0 },
    { _WT("UTF8字节集"), _WT("UTF-8 编码的字节集"), 0, 0, SDT_BIN, 0, 0 },
};
static ARG_INFO s_indexArg[] =
{
    { _WT("索引"), _WT("项目索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
};

static ARG_INFO s_timestampArg[] =
{
    // 默认 10 位（秒）：旧工程/不填参数时也返回秒级时间戳；要毫秒显式写 13。
    { _WT("位数"), _WT("10=秒（默认），13=毫秒；不填按 10 处理"), 0, 0, SDT_INT, 10, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_colorArg[] =
{
    { _WT("颜色"), _WT("COLORREF 整数（可用 十六到十 或系统颜色值）"), 0, 0, SDT_INT, 0, 0 },
};
static ARG_INFO s_textIntArg[] =
{
    { _WT("文本"), _WT("文件路径/文本"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("整数"), _WT("帧号/数值"), 0, 0, SDT_INT, 0, 0 },
};
static ARG_INFO s_webFulfillArgs[] =
{
    { _WT("请求ID"), _WT("抓包事件返回的 id"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("状态码"), _WT("如 200"), 0, 0, SDT_INT, 0, 0 },
    { _WT("响应头"), _WT("每行 Key: Value"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("响应体"), _WT("文本；建议 <400 字节"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_webRedirectArgs[] =
{
    { _WT("请求ID"), _WT("抓包事件返回的 id"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("新URL"), _WT("重定向目标"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_webRuleArgs[] =
{
    { _WT("原URL"), _WT("URL 通配符，如 *logo.png*"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("新URL"), _WT("新地址；写 @D:\file 表示用本地文件替换"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_binDataArg[] =
{
    { _WT("数据"), _WT("字节集"), 0, 0, SDT_BIN, 0, 0 },
};
static ARG_INFO s_webFetchArgs[] =
{
    { _WT("网址"), _WT("要访问的 URL"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("附加头"), _WT("一行一个 Name: Value，可空"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("超时"), _WT("毫秒；0=默认 30000"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_binIntArgs[] =
{
    { _WT("数据"), _WT("字节集"), 0, 0, SDT_BIN, 0, 0 },
    { _WT("字节数"), _WT("要显示多少字节，1-64"), 0, 0, SDT_INT, 0, 0 },
};
static ARG_INFO s_contentGetArgs[] =
{
    { _WT("文本"), _WT("整段原文（10-20MB 也可以）"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("模板"), _WT("把要取的部分换成占位符【】。例：name=\"【】\" 或 <title id=\"【】\">"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("序号"), _WT("取第几个（从 1 开始，默认 1）"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_binReplaceArgs[] =
{
    { _WT("字节集"), _WT("原始字节（例如 WPF_Zlib解压 的结果，含段头/段间标记）"), 0, 0, SDT_BIN, 0, 0 },
    { _WT("前标签"), _WT("起始标签的字节集，例如 到字节集(“ name=”“)"), 0, 0, SDT_BIN, 0, 0 },
    { _WT("后标签"), _WT("结束标签的字节集，例如 到字节集(”“)”)，在“前标签”之后查找"), 0, 0, SDT_BIN, 0, 0 },
    { _WT("新值"), _WT("替换进去的字节集；UTF-8 场景传 转换为UTF8(中文)；空=删除中间内容"), 0, 0, SDT_BIN, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("次数"), _WT("替换前几个；0 或省略=全部"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_contentReplaceArgs[] =
{
    { _WT("文本"), _WT("整段原文"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("模板"), _WT("把要替换的部分换成占位符【】。例：catchrate=\"【】\""), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("新值"), _WT("用来替换占位处内容的新文本（可空=删除）"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("次数"), _WT("替换前几个；0 或省略=全部"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_contentGetAllArgs[] =
{
    { _WT("文本"), _WT("整段原文"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("模板"), _WT("把要取的部分换成占位符【】；返回所有匹配，每行一个"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_regexReplaceArgs[] =
{
    { _WT("文本"), _WT("要处理的文本；10-20MB 也可以（指针直传，不受桥接文本长度限制）"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("模式"), _WT(".NET 正则表达式，例如 <(\\w+)> 或 (?<n>\\d+)；替换串/分组见下"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("替换"), _WT("替换文本：$0=整段匹配，$1=第1个分组，${name}=命名分组；空=删除匹配"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("选项"), _WT("i=忽略大小写，m=多行(^$按行)，s=.也匹配换行，x=忽略模式空白；可组合如 im；空=默认"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
};
static ARG_INFO s_regexExtractArgs[] =
{
    { _WT("文本"), _WT("要处理的文本；10-20MB 也可以"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("模式"), _WT(".NET 正则表达式，建议把要提取的部分写成分组"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("分组"), _WT("空=整段匹配；数字=第N个分组（从1开始）；文本=命名分组，如 url"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
    { _WT("选项"), _WT("i=忽略大小写，m=多行，s=.也匹配换行，x=忽略模式空白；可组合；空=默认"), 0, 0, SDT_TEXT, 0, AS_HAS_DEFAULT_VALUE | AS_DEFAULT_VALUE_IS_EMPTY },
};
static ARG_INFO s_indexTextArgs[] =
{
    { _WT("索引"), _WT("项目索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("文本"), _WT("项目文本"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_viewInsertArgs[] =
{
    { _WT("索引"), _WT("插入位置（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("标题"), _WT("列标题"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("宽度"), _WT("列宽像素"), 0, 0, SDT_INT, 120, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_indexWidthArgs[] =
{
    { _WT("索引"), _WT("列索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("宽度"), _WT("列宽像素"), 0, 0, SDT_INT, 120, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_importViewArgs[] =
{
    { _WT("数据"), _WT("多行文本/CSV 数据"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("结构"), _WT("0=沿用列定义+TAB；1=第一行作表头；2=CSV 逗号分列"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_tableStatArgs[] =
{
    { _WT("列"), _WT("列索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("模式"), _WT("0=求和 1=平均 2=最大 3=最小 4=计数"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_tableFilterArgs[] =
{
    { _WT("列"), _WT("列索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("关键字"), _WT("筛选文本"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("模式"), _WT("0=包含 1=等于 2=不等于 3=开头 4=结尾"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_tableMatchArgs[] =
{
    { _WT("列"), _WT("列索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("值"), _WT("要匹配的文本"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("模式"), _WT("0=精确 1=包含"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_tableFindArgs[] =
{
    { _WT("关键字"), _WT("查找文本"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("起始行"), _WT("从 0 开始"), 0, 0, SDT_INT, 0, AS_HAS_DEFAULT_VALUE },
    { _WT("列"), _WT("-1=所有列"), 0, 0, SDT_INT, -1, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_rowColArgs[] =
{
    { _WT("行"), _WT("行索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("列"), _WT("列索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
};
static ARG_INFO s_rowColTextArgs[] =
{
    { _WT("行"), _WT("行索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("列"), _WT("列索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("文本"), _WT("单元格文本"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_sortArgs[] =
{
    { _WT("列"), _WT("排序列索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("升序"), _WT("真=升序 假=降序"), 0, 0, SDT_BOOL, 1, AS_HAS_DEFAULT_VALUE },
};
static ARG_INFO s_pathAttrArgs[] =
{
    { _WT("路径"), _WT("元素路径，如 root/item[2]"), 0, 0, SDT_TEXT, 0, 0 },
    { _WT("属性"), _WT("属性名"), 0, 0, SDT_TEXT, 0, 0 },
};
static ARG_INFO s_indexBinArgs[] =
{
    { _WT("索引"), _WT("项目索引（0 基）"), 0, 0, SDT_INT, 0, 0 },
    { _WT("UTF8字节集"), _WT("UTF-8 编码的项目文本"), 0, 0, SDT_BIN, 0, 0 },
};
static ARG_INFO s_doubleArg[] =
{
    { _WT("数值"), _WT("要设置的数值"), 0, 0, SDT_DOUBLE, 0, 0 },
};

static CMD_INFO s_cmds[] =
{
    { _WT("取窗口句柄"), _WT("GetWindowHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取容器句柄"), _WT("GetPanelHandle"),  _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取按钮句柄"), _WT("GetButtonHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取菜单句柄"), _WT("GetMenuHandle"),   _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取网格句柄"), _WT("GetGridHandle"),   _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取堆叠句柄"), _WT("GetStackHandle"),  _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取停靠句柄"), _WT("GetDockHandle"),   _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取换行句柄"), _WT("GetWrapHandle"),   _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取画布句柄"), _WT("GetCanvasHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("管理菜单项"), _WT("EditMenuItems"),   _WT("打开菜单项编辑器（新增顶层/子项/删除）"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取标题"),     _WT("GetTitle"),        _WT("返回窗口标题"),     -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取文本"),     _WT("GetText"),         _WT("返回按钮/编辑框的文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取边框句柄"), _WT("GetBorderHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取滚动句柄"), _WT("GetScrollHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取分组句柄"), _WT("GetGroupHandle"),  _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取标签页句柄"), _WT("GetTabsHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取展开句柄"), _WT("GetExpandHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取分割句柄"), _WT("GetSplitHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取弹出层句柄"), _WT("GetPopupHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT,  0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("管理标签页"), _WT("EditTabItems"), _WT("打开标签页标题编辑器，返回标签项文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取标签句柄"), _WT("GetLabelHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取编辑框句柄"), _WT("GetEditHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取密码框句柄"), _WT("GetPasswordHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取富文本框句柄"), _WT("GetRichTextHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取复选框句柄"), _WT("GetCheckHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取选中"),     _WT("GetChecked"),     _WT("返回是否选中"),     -1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取单选按钮句柄"), _WT("GetRadioHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("加入文本"), _WT("AppendText"), _WT("在现有内容末尾加入文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("清空"), _WT("Clear"), _WT("清空编辑框/富文本框内容"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("加入RTF"), _WT("AppendRtf"), _WT("在富文本框末尾加入 RTF 内容"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_rtfArg },
    { _WT("加入图片"), _WT("AppendImage"), _WT("在富文本框末尾加入图片文件"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_imageArg },
    { _WT("取RTF"), _WT("GetRtf"), _WT("返回富文本框的 RTF 内容"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置RTF"), _WT("SetRtf"), _WT("用 RTF 内容替换富文本框内容"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_rtfArg },
    { _WT("取切换按钮句柄"), _WT("GetToggleHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置UTF8模式"), _WT("SetUtf8Mode"), _WT("全局文本编码：真=UTF-8/Unicode，假=GBK 兼容模式（需在创建窗口前调用）"), 1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_boolArg },
    { _WT("取UTF8模式"), _WT("GetUtf8Mode"), _WT("返回当前全局文本编码模式"), 1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("转换为UTF8"), _WT("TextToUtf8"), _WT("把 GBK 文本转换为 UTF-8 字节文本"), 1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("转换为GBK"), _WT("Utf8ToText"), _WT("把 UTF-8 字节文本转换为 GBK 文本"), 1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("转换为UTF8字节集"), _WT("TextToUtf8Bin"), _WT("把 GBK 文本转换为 UTF-8 字节集，可直接传给 置UTF8文本字节/标题字节"), 1, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取UTF8文本字节"), _WT("GetUtf8TextBin"), _WT("返回组件文本的 UTF-8 字节集"), 1, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 1, s_handleArg },
    { _WT("置UTF8文本字节"), _WT("SetUtf8TextBin"), _WT("用 UTF-8 字节集设置组件文本"), 1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_handleBinArgs },
    { _WT("取UTF8标题字节"), _WT("GetUtf8TitleBin"), _WT("返回组件标题的 UTF-8 字节集"), 1, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 1, s_handleArg },
    { _WT("置UTF8标题字节"), _WT("SetUtf8TitleBin"), _WT("用 UTF-8 字节集设置组件标题"), 1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_handleBinArgs },
    { _WT("取UTF8菜单项字节"), _WT("GetUtf8ItemsBin"), _WT("返回菜单项的 UTF-8 字节集"), 1, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 1, s_handleArg },
    { _WT("置UTF8菜单项字节"), _WT("SetUtf8ItemsBin"), _WT("用 UTF-8 字节集设置菜单项"), 1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_handleBinArgs },
    { _WT("取UTF8标签项字节"), _WT("GetUtf8TabItemsBin"), _WT("返回标签页标题项的 UTF-8 字节集"), 1, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 1, s_handleArg },
    { _WT("置UTF8标签项字节"), _WT("SetUtf8TabItemsBin"), _WT("用 UTF-8 字节集设置标签页标题项"), 1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_handleBinArgs },
    { _WT("导出文本"), _WT("ExportText"), _WT("把编辑框/富文本框内容以 UTF-8 导出到文件"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("导入文本"), _WT("ImportText"), _WT("从 UTF-8 文件导入文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("导出RTF"), _WT("ExportRtf"), _WT("把富文本框 RTF 导出到文件"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("导入RTF"), _WT("ImportRtf"), _WT("从 RTF 文件导入富文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取组合框句柄"), _WT("GetComboHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取选中项"), _WT("GetComboSel"), _WT("返回选中项索引（0 基）"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取文本"), _WT("GetComboText"), _WT("返回选中项文本/可编辑文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("加入项目"), _WT("AddComboItem"), _WT("在项目列表末尾加入一项"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("清空项目"), _WT("ClearComboItems"), _WT("清空项目列表"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置项目"), _WT("SetComboItem"), _WT("设置指定索引的项目文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_indexTextArgs },
    { _WT("插入项目"), _WT("InsertComboItem"), _WT("在指定索引插入项目"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_indexTextArgs },
    { _WT("删除项目"), _WT("RemoveComboItem"), _WT("删除指定索引的项目"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取项目"), _WT("GetComboItem"), _WT("返回指定索引的项目文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取项目数"), _WT("GetComboCount"), _WT("返回项目数量"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置UTF8项目"), _WT("SetComboItemUtf8"), _WT("用 UTF-8 字节集设置指定索引的项目"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_indexBinArgs },
    { _WT("加入UTF8项目"), _WT("AddComboItemUtf8"), _WT("在末尾加入 UTF-8 字节集项目"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_binArg },
    { _WT("取UTF8项目"), _WT("GetComboItemUtf8"), _WT("返回指定索引项目的 UTF-8 字节集"), -1, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取数值"), _WT("GetNumber"), _WT("返回数值框当前数值"), -1, 0, SDT_DOUBLE, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置数值"), _WT("SetNumber"), _WT("设置数值框当前数值（自动限制在最小值/最大值之间）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_doubleArg },
    { _WT("取文本"), _WT("GetNumberText"), _WT("返回格式化后的数值文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取数值框句柄"), _WT("GetNumberHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取滑块句柄"), _WT("GetSliderHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取数值"), _WT("GetSlider"), _WT("返回滑块当前数值"), -1, 0, SDT_DOUBLE, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置数值"), _WT("SetSlider"), _WT("设置滑块当前数值（自动限制在最小值/最大值之间）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_doubleArg },
    { _WT("取文本"), _WT("GetSliderText"), _WT("返回滑块数值文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取进度条句柄"), _WT("GetProgressHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取进度"), _WT("GetProgress"), _WT("返回当前进度值"), -1, 0, SDT_DOUBLE, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置进度"), _WT("SetProgress"), _WT("设置当前进度值（自动限制在最小/最大值之间）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_doubleArg },
    { _WT("取进度文本"), _WT("GetProgressText"), _WT("返回进度文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取图片框句柄"), _WT("GetImageHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置图片"), _WT("SetImageSource"), _WT("设置图片地址（本地路径或 http(s)）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取图片地址"), _WT("GetImageSource"), _WT("返回当前图片地址"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("重新加载"), _WT("ReloadImage"), _WT("重新加载当前图片"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取超链接句柄"), _WT("GetLinkHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取文本"), _WT("GetLinkText"), _WT("返回超链接文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置文本"), _WT("SetLinkText"), _WT("设置超链接文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("打开链接"), _WT("OpenLink"), _WT("用默认浏览器打开当前链接"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取提示句柄"), _WT("GetTipHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("显示提示"), _WT("ShowTip"), _WT("显示提示气泡"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("隐藏提示"), _WT("HideTip"), _WT("隐藏提示气泡"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置提示文本"), _WT("SetTipText"), _WT("设置提示文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("导出动画序列表"), _WT("GetImageSequences"), _WT("返回本地 GAF 的 sequences 表：代码块名 + TAB + 帧数"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取分隔线句柄"), _WT("GetSeparatorHandle"), _WT("返回分隔线窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取日期句柄"), _WT("GetDateHandle"), _WT("返回日期选择窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取日期"), _WT("GetDate"), _WT("返回当前日期文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置日期"), _WT("SetDate"), _WT("设置当前日期文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("打开日历"), _WT("OpenDate"), _WT("打开日期下拉日历"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取日期时间戳"), _WT("GetDateTimestamp"), _WT("返回日期 0 点的时间戳：默认 10 位（秒），参数填 13 返回 13 位（毫秒）"), -1, 0, SDT_INT64, 0, LVL_SIMPLE, 0, 0, 1, s_timestampArg },
    { _WT("取日历句柄"), _WT("GetCalendarHandle"), _WT("返回日历窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取日期"), _WT("GetCalendarDate"), _WT("返回日历当前选中日期文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置日期"), _WT("SetCalendarDate"), _WT("设置日历选中日期文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取日期时间戳"), _WT("GetCalendarTimestamp"), _WT("返回日历选中日期 0 点的时间戳：默认 10 位（秒），参数填 13 返回 13 位（毫秒）"), -1, 0, SDT_INT64, 0, LVL_SIMPLE, 0, 0, 1, s_timestampArg },
    { _WT("取颜色选择器句柄"), _WT("GetColorPickerHandle"), _WT("返回颜色选择器窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取颜色"), _WT("GetColor"), _WT("返回当前颜色（COLORREF 整数）"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置颜色"), _WT("SetColor"), _WT("设置当前颜色（COLORREF 整数）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_colorArg },
    { _WT("打开调色板"), _WT("OpenColorPicker"), _WT("打开预设色板/系统调色板"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取色值"), _WT("GetColorHex"), _WT("返回当前颜色的十六进制文本，如 #3A6EA5"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取等待动画句柄"), _WT("GetLoadingHandle"), _WT("返回等待动画窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("开始动画"), _WT("StartLoading"), _WT("开始播放等待动画"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("停止动画"), _WT("StopLoading"), _WT("停止播放等待动画"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取动画状态"), _WT("GetLoadingState"), _WT("返回 1=正在播放 0=已停止"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取列表框句柄"), _WT("GetListBoxHandle"), _WT("返回列表框窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取项目数"), _WT("GetListCount"), _WT("返回项目数量"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取选中项"), _WT("GetListSelected"), _WT("返回选中项索引（-1 无）"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置选中项"), _WT("SetListSelected"), _WT("设置选中项索引（-1 取消）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("加项目"), _WT("AddListItem"), _WT("在末尾添加项目"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("插入项目"), _WT("InsertListItem"), _WT("在指定索引插入项目"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_indexTextArgs },
    { _WT("删除项目"), _WT("RemoveListItem"), _WT("删除指定索引项目"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("清空项目"), _WT("ClearListItems"), _WT("清空所有项目"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取项目文本"), _WT("GetListItem"), _WT("返回指定索引项目文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("置项目文本"), _WT("SetListItem"), _WT("设置指定索引项目文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_indexTextArgs },
    { _WT("取列数"), _WT("GetViewColumnCount"), _WT("返回列表视图列数"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },    { _WT("插入列"), _WT("InsertViewColumn"), _WT("在指定位置插入一列"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 3, s_viewInsertArgs },
    { _WT("置列标题"), _WT("SetViewColumnTitle"), _WT("设置指定列的标题"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_indexTextArgs },
    { _WT("删除列"), _WT("RemoveViewColumn"), _WT("删除指定列"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取列标题"), _WT("GetViewColumnTitle"), _WT("返回指定列的标题"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("置列宽"), _WT("SetViewColumnWidth"), _WT("设置指定列的宽度"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_indexWidthArgs },
    { _WT("导入虚表"), _WT("ImportVirtualTable"), _WT("导入多行文本作为虚表数据。结构：0=沿用列定义+按 TAB 分列；1=第一行作为表头（列宽沿用列定义）；2=按 CSV 逗号分列（列标题沿用列定义）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_importViewArgs },
    { _WT("统计列"), _WT("TableStat"), _WT("统计指定列：模式 0=求和 1=平均 2=最大 3=最小 4=计数"), -1, 0, SDT_DOUBLE, 0, LVL_SIMPLE, 0, 0, 2, s_tableStatArgs },
    { _WT("筛选"), _WT("TableFilter"), _WT("按列筛选：模式 0=包含 1=等于 2=不等于 3=开头 4=结尾；返回命中行数"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 3, s_tableFilterArgs },
    { _WT("取消筛选"), _WT("TableClearFilter"), _WT("清除数据表格筛选"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("匹配"), _WT("TableMatch"), _WT("在指定列查找值：模式 0=精确 1=包含；返回行索引或 -1"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 3, s_tableMatchArgs },
    { _WT("查找"), _WT("TableFind"), _WT("从起始行查找文本；列=-1 时查所有列；返回行索引或 -1"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 3, s_tableFindArgs },
    { _WT("取单元格文本"), _WT("TableGetCell"), _WT("返回指定行/列单元格文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 2, s_rowColArgs },
    { _WT("置单元格文本"), _WT("TableSetCell"), _WT("设置指定行/列单元格文本（普通项目数据）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 3, s_rowColTextArgs },
    { _WT("排序"), _WT("TableSort"), _WT("按列排序：参数 2 真=升序 假=降序（普通项目数据）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_sortArgs },
    { _WT("解析JSON"), _WT("TreeParseJson"), _WT("把 JSON 对象/数组解析成树节点（键名/数组下标为节点）"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("解析JSON"), _WT("DataParseJson"), _WT("解析 JSON 文本并保存到数据工具；成功返回真"), -1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取JSON文本"), _WT("DataJsonText"), _WT("按路径取 JSON 文本；路径如 data.items[0].name，字符串去引号，数字/布尔原样返回"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取JSON数组长度"), _WT("DataJsonArrayCount"), _WT("按路径取 JSON 数组长度；路径为空表示根数组"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取JSON成员数"), _WT("DataJsonMemberCount"), _WT("按路径取 JSON 对象成员数；路径为空表示根对象"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("解析XML"), _WT("DataParseXml"), _WT("解析 XML 文本并保存到数据工具；成功返回真"), -1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取XML文本"), _WT("DataXmlText"), _WT("按路径取 XML 元素文本；路径如 root/item[2]/name"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取XML属性"), _WT("DataXmlAttr"), _WT("按路径和属性名取 XML 属性；路径如 root/item[2]"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 2, s_pathAttrArgs },
    { _WT("取XML节点数"), _WT("DataXmlNodeCount"), _WT("按路径统计 XML 同级节点数；路径如 root/item"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("清空"), _WT("DataClear"), _WT("释放当前数据类中保存的 JSON/XML 文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取JSON整数"), _WT("DataJsonInt"), _WT("按路径取 JSON 数字并转整数；路径如 data.count"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取JSON小数"), _WT("DataJsonDouble"), _WT("按路径取 JSON 数字并转小数；路径如 data.price"), -1, 0, SDT_DOUBLE, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取JSON逻辑"), _WT("DataJsonBool"), _WT("按路径取 JSON 布尔值；路径如 data.enabled"), -1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("JSON是否存在"), _WT("DataJsonExists"), _WT("按路径判断 JSON 成员/数组元素是否存在"), -1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("XML是否存在"), _WT("DataXmlExists"), _WT("按路径判断 XML 元素是否存在"), -1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取分页条句柄"), _WT("PagerHandle"), _WT("返回分页条窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取当前页"), _WT("PagerPage"), _WT("返回当前页码（0 基）"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置当前页"), _WT("PagerSetPage"), _WT("设置当前页码（0 基）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取每页条数"), _WT("PagerSize"), _WT("返回每页条数"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置每页条数"), _WT("PagerSetSize"), _WT("设置每页条数"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("置总条数"), _WT("PagerSetTotal"), _WT("设置总条数（自动模式）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("置总页数"), _WT("PagerSetPages"), _WT("设置总页数（外部模式）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取总页数"), _WT("PagerPages"), _WT("返回总页数"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取数据集合句柄"), _WT("DataSetHandle"), _WT("返回数据集合句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取行数"), _WT("DataSetRows"), _WT("返回当前数据集合的行数"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取列数"), _WT("DataSetCols"), _WT("返回列数，按列定义中的逗号分隔项计算"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取单元格"), _WT("DataSetGet"), _WT("取指定行/列文本，行列均 0 基；列之间用 TAB 分隔"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 2, s_rowColArgs },
    { _WT("置单元格"), _WT("DataSetSet"), _WT("设置指定行/列文本，行列均 0 基；超出列数会自动补空列"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 3, s_rowColTextArgs },
    { _WT("加行"), _WT("DataSetAddRow"), _WT("在末尾添加一行，列用 TAB 分隔"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("插入行"), _WT("DataSetInsertRow"), _WT("在指定行索引前插入一行，列用 TAB 分隔"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_indexTextArgs },
    { _WT("删除行"), _WT("DataSetRemoveRow"), _WT("删除指定行索引的数据"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("清空"), _WT("DataSetClear"), _WT("清空所有行，保留列定义"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("排序"), _WT("DataSetSort"), _WT("按指定列文本排序；参数 2 真=升序，假=降序"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_sortArgs },
    { _WT("绑定数据集合"), _WT("BindDataSet"), _WT("绑定到 WPF数据集合：传入数据集合句柄；列表视图/表格/分页条可用。成功返回真"), -1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 1, s_handleArg },
    { _WT("刷新绑定"), _WT("RefreshBinding"), _WT("立即从数据集合重新读取行/列；返回视图行数或分页条总条数"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("解除绑定"), _WT("UnbindDataSet"), _WT("解除与数据集合/分页条的绑定，并清空绑定视图的虚拟数据"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取绑定数据源"), _WT("GetBindSource"), _WT("返回当前绑定的数据集合句柄；未绑定返回 0"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("WPF信息框"), _WT("WpfInfo"), _WT("弹出信息框；返回 1=确定；超时>0 时到点自动取消返回 2"), 2, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 3, s_dialogMsgArgs },
    { _WT("WPF警告框"), _WT("WpfWarning"), _WT("弹出警告框；返回 1=确定；超时>0 时到点自动取消返回 2"), 2, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 3, s_dialogMsgArgs },
    { _WT("WPF错误框"), _WT("WpfError"), _WT("弹出错误框；返回 1=确定；超时>0 时到点自动取消返回 2"), 2, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 3, s_dialogMsgArgs },
    { _WT("WPF询问框"), _WT("WpfQuestion"), _WT("弹出询问框；按钮 0=确定 1=是/否 2=是/否/取消；返回 1 确定 / 2 取消 / 6 是 / 7 否；超时>0 时到点自动取消返回 2"), 2, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 4, s_dialogQuestionArgs },
    { _WT("WPF打开文件"), _WT("WpfOpenFile"), _WT("打开文件对话框；返回路径，取消返回空文本"), 2, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 3, s_openFileArgs },
    { _WT("WPF保存文件"), _WT("WpfSaveFile"), _WT("保存文件对话框；返回路径，取消返回空文本"), 2, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 3, s_saveFileArgs },
    { _WT("WPF选择文件夹"), _WT("WpfSelectFolder"), _WT("选择文件夹对话框；返回路径，取消返回空文本"), 2, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 2, s_folderArgs },
    { _WT("弹出右键菜单"), _WT("PopupContextMenu"), _WT("在目标组件当前位置弹出右键菜单（WPF）"), -1, 0, SDT_BOOL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取状态栏句柄"), _WT("StatusHandle"), _WT("返回状态栏窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取文本"), _WT("StatusText"), _WT("返回状态栏左侧文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置文本"), _WT("StatusSetText"), _WT("设置状态栏左侧文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取右侧文本"), _WT("StatusRightText"), _WT("返回状态栏右侧文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置右侧文本"), _WT("StatusSetRightText"), _WT("设置状态栏右侧文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取通知条句柄"), _WT("NotifyHandle"), _WT("返回通知条窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("显示通知"), _WT("NotifyShow"), _WT("显示通知条并重新开始自动关闭计时"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("隐藏通知"), _WT("NotifyHide"), _WT("隐藏通知条"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置标题"), _WT("NotifySetTitle"), _WT("设置通知条标题"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("置文本"), _WT("NotifySetText"), _WT("设置通知条正文"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("取通知状态"), _WT("NotifyState"), _WT("返回 1=显示中 0=已隐藏"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取托盘句柄"), _WT("TrayHandle"), _WT("返回托盘图标组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("显示托盘"), _WT("TrayShow"), _WT("显示托盘图标"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("隐藏托盘"), _WT("TrayHide"), _WT("隐藏托盘图标"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置图标"), _WT("TraySetIcon"), _WT("设置托盘图标文件（ICO/BMP）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("置提示"), _WT("TraySetTip"), _WT("设置托盘悬停提示"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("置菜单"), _WT("TraySetMenu"), _WT("设置右键菜单文本（一行一个，支持 * / # / -）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("弹出托盘菜单"), _WT("TrayPopup"), _WT("在鼠标位置弹出托盘右键菜单"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取工具栏句柄"), _WT("ToolbarHandle"), _WT("返回工具栏窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取项目数"), _WT("ToolbarCount"), _WT("返回工具栏项目数"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取项目文本"), _WT("ToolbarItem"), _WT("返回指定索引的项目文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取形状句柄"), _WT("ShapeHandle"), _WT("返回形状窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取填充色"), _WT("ShapeFill"), _WT("返回填充色 COLORREF"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置填充色"), _WT("ShapeSetFill"), _WT("设置填充色 COLORREF"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_colorArg },
    { _WT("取线条色"), _WT("ShapeStroke"), _WT("返回线条色 COLORREF"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置线条色"), _WT("ShapeSetStroke"), _WT("设置线条色 COLORREF"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_colorArg },
    { _WT("取播放器句柄"), _WT("MediaHandle"), _WT("返回播放器窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("打开媒体"), _WT("MediaOpen"), _WT("打开视频文件"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("播放"), _WT("MediaPlay"), _WT("开始/继续播放"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("暂停"), _WT("MediaPause"), _WT("暂停播放"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("停止"), _WT("MediaStop"), _WT("停止并回到开头"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("跳转到时间"), _WT("MediaSeekTime"), _WT("毫秒"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("跳转到帧"), _WT("MediaSeekFrame"), _WT("0 基帧号"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取当前时间"), _WT("MediaTime"), _WT("毫秒"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取当前帧"), _WT("MediaFrame"), _WT("0 基帧号"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取总时间"), _WT("MediaDuration"), _WT("毫秒"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取总帧数"), _WT("MediaFrames"), _WT("只读"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("导出当前帧"), _WT("MediaExportCurrent"), _WT("保存为 PNG（保留 Alpha）"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("导出帧"), _WT("MediaExportFrame"), _WT("路径, 帧号"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_textIntArg },
    { _WT("置音量"), _WT("MediaSetVolume"), _WT("0-100"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_indexArg },
    { _WT("取网页句柄"), _WT("WebHandle"), _WT("返回网页窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("导航"), _WT("WebNavigate"), _WT("打开 URL"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("后退"), _WT("WebBack"), NULL, -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("前进"), _WT("WebForward"), NULL, -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("刷新"), _WT("WebReload"), NULL, -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("停止加载"), _WT("WebStop"), NULL, -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("打开开发者工具"), _WT("WebDevTools"), _WT("F12 DevTools"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("执行脚本"), _WT("WebExecute"), _WT("在页面执行 JS"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("继续请求"), _WT("WebContinue"), _WT("放行被拦截请求"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("重定向请求"), _WT("WebRedirect"), _WT("请求ID, 新URL"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 2, s_webRedirectArgs },
    { _WT("伪造响应"), _WT("WebFulfill"), _WT("请求ID, 状态码, 响应头, 响应体"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 4, s_webFulfillArgs },
    { _WT("导出抓包"), _WT("WebExport"), _WT("保存为 JSONL/文本"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("清空抓包"), _WT("WebClear"), NULL, -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("置过滤"), _WT("WebFilter"), _WT("URL 通配符，分号分隔"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("置重定向"), _WT("WebSetRedirect"), _WT("整段替换规则；一行一条 原URL|新URL"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("加重定向"), _WT("WebAddRedirect"), _WT("追加一条规则；成功返回 1"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 2, s_webRuleArgs },
    { _WT("删除重定向"), _WT("WebRemoveRedirect"), _WT("删掉原URL相同的规则；返回删除条数"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 1, s_textArg },
    { _WT("清空重定向"), _WT("WebClearRedirect"), _WT("删掉全部规则"), -1, 0, _SDT_NULL, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取重定向"), _WT("WebGetRedirect"), _WT("返回当前规则文本"), -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("WPF_Zlib压缩"), _WT("ZlibCompress"), _WT("字节集 -> zlib 流（0x78 9C）"), 3, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 1, s_binDataArg },
    { _WT("WPF_Zlib解压"), _WT("ZlibUncompress"), _WT("支持 zlib / 裸 deflate / gzip"), 3, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 1, s_binDataArg },
    { _WT("WPF_正则替换"), _WT("RegexReplace"), _WT("按 .NET 正则替换文本。替换串支持 $0（整段）、$1（第1组）、${name}（命名组）；选项 i/m/s/x 可组合。返回替换后的文本；匹配次数用 WPF_匹配数 取，失败原因用 WPF_压缩错误 取。文本按当前 UTF-8/GBK 模式自动解码，不会乱码。"), 3, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 4, s_regexReplaceArgs },
    { _WT("WPF_正则提取"), _WT("RegexExtract"), _WT("按 .NET 正则提取所有匹配，返回文本：每处匹配一行（CRLF 分隔）。分组 空=整段、数字=第N组、文本=命名组；选项 i/m/s/x 可组合。匹配数用 WPF_匹配数 取，失败原因用 WPF_压缩错误 取。文本按当前编码模式自动解码，不会乱码。"), 3, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 4, s_regexExtractArgs },
    { _WT("WPF_正则傻瓜式提取"), _WT("SimpleExtract"), _WT("傻瓜式提取：模板里用【】标出要取的部分，例 name=\"【】\"；序号 省略=第1个、>0=第N个、0=全部（每行一个）。不用写正则；结果数量见 WPF_匹配数，失败原因见 WPF_压缩错误。"), 3, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 3, s_contentGetArgs },
    { _WT("WPF_字节集替换"), _WT("BinaryReplace"), _WT("按“前标签/后标签”两段字节集定位并替换中间内容（纯字节处理，不是正则）。在 前标签 之后找 后标签；找不到就不替换、原样返回。适合改完配置再 WPF_Zlib压缩 写回，段头/段间标记保持不变。UTF-8 场景：标签用 到字节集(ASCII)，新值用 转换为UTF8(中文)。返回替换后的字节集，替换次数见 WPF_匹配数。"), 3, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 5, s_binReplaceArgs },
    { _WT("WPF_正则傻瓜式替换"), _WT("SimpleReplace"), _WT("傻瓜式替换：模板里用【】标出要替换的部分，例 catchrate=\"【】\"；把占位处内容换成 新值，次数 0 或省略=全部、>0=前N个。不用写正则；返回替换后的完整文本，替换次数见 WPF_匹配数。"), 3, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 4, s_contentReplaceArgs },
    { _WT("WPF_压缩错误"), _WT("LastError"), _WT("上一次 Zlib/正则 调用的错误（原名 取最后错误，避免重名）"), 3, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("WPF_匹配数"), _WT("LastMatchCount"), _WT("上一次 WPF_正则替换 / WPF_正则提取 的匹配次数"), 3, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("WPF_数据头"), _WT("DataHead"), _WT("返回字节集前 N 字节的十六进制与总长度"), 3, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 2, s_binIntArgs },
    { _WT("WPF_网页访问"), _WT("WpfFetch"), _WT("模拟浏览器 GET，返回原始字节集"), 4, 0, SDT_BIN, 0, LVL_SIMPLE, 0, 0, 3, s_webFetchArgs },
    { _WT("WPF_网页状态"), _WT("WpfFetchStatus"), _WT("最近一次 WPF_网页访问 的 HTTP 状态码"), 4, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("WPF_网页错误"), _WT("WpfFetchError"), _WT("最近一次 WPF_网页访问 的错误信息"), 4, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("WPF_自检"), _WT("SelfCheck"), _WT("内部自检：bit0=已连上易语言回调，bit1=能申请内存，bit8-15=构建号"), 3, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("WPF_自检指针"), _WT("SelfCheckPtr"), _WT("内部自检：返回一次 64 字节分配的指针值（0=申请失败）"), 3, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("WPF_拆段文本"), _WT("SplitConfig"), _WT("去掉 4 字节段头和段间二进制标记，返回纯文本"), 3, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 1, s_binDataArg },
};

static PFN_EXECUTE_CMD s_cmdFuncs[] =
{
    Cmd_GetWindowHandle,
    Cmd_GetPanelHandle,
    Cmd_GetButtonHandle,
    Cmd_GetMenuHandle,
    Cmd_GetGridHandle,
    Cmd_GetStackHandle,
    Cmd_GetDockHandle,
    Cmd_GetWrapHandle,
    Cmd_GetCanvasHandle,
    Cmd_EditMenuItems,
    Cmd_GetTitle,
    Cmd_GetText,
    Cmd_GetBorderHandle,
    Cmd_GetScrollHandle,
    Cmd_GetGroupHandle,
    Cmd_GetTabsHandle,
    Cmd_GetExpandHandle,
    Cmd_GetSplitHandle,
    Cmd_GetPopupHandle,
    Cmd_EditTabItems,
    Cmd_GetLabelHandle,
    Cmd_GetEditHandle,
    Cmd_GetPasswordHandle,
    Cmd_GetRichTextHandle,
    Cmd_GetCheckHandle,
    Cmd_GetChecked,
    Cmd_GetRadioHandle,
    Cmd_AppendText,
    Cmd_Clear,
    Cmd_AppendRtf,
    Cmd_AppendImage,
    Cmd_GetRtf,
    Cmd_SetRtf,
    Cmd_GetToggleHandle,
    Cmd_SetUtf8Mode,
    Cmd_GetUtf8Mode,
    Cmd_TextToUtf8,
    Cmd_Utf8ToText,
    Cmd_TextToUtf8Bin,
    Cmd_GetUtf8TextBin,
    Cmd_SetUtf8TextBin,
    Cmd_GetUtf8TitleBin,
    Cmd_SetUtf8TitleBin,
    Cmd_GetUtf8ItemsBin,
    Cmd_SetUtf8ItemsBin,
    Cmd_GetUtf8TabItemsBin,
    Cmd_SetUtf8TabItemsBin,
    Cmd_ExportText,
    Cmd_ImportText,
    Cmd_ExportRtf,
    Cmd_ImportRtf,
    Cmd_GetComboHandle,
    Cmd_GetComboSel,
    Cmd_GetComboText,
    Cmd_AddComboItem,
    Cmd_ClearComboItems,
    Cmd_ComboSetItem,
    Cmd_ComboInsertItem,
    Cmd_ComboRemoveItem,
    Cmd_ComboGetItem,
    Cmd_ComboCount,
    Cmd_ComboSetItemUtf8,
    Cmd_ComboAddItemUtf8,
    Cmd_ComboGetItemUtf8,
    Cmd_GetNumber,
    Cmd_SetNumber,
    Cmd_GetNumberText,
    Cmd_GetNumberHandle,
    Cmd_GetSliderHandle,
    Cmd_GetSlider,
    Cmd_SetSlider,
    Cmd_GetSliderText,
    Cmd_GetProgressHandle,
    Cmd_GetProgress,
    Cmd_SetProgress,
    Cmd_GetProgressText,
    Cmd_GetImageHandle,
    Cmd_SetImageSource,
    Cmd_GetImageSource,
    Cmd_ReloadImage,
    Cmd_GetLinkHandle,
    Cmd_GetLinkText,
    Cmd_SetLinkText,
    Cmd_OpenLink,
    Cmd_GetTipHandle,
    Cmd_ShowTip,
    Cmd_HideTip,
    Cmd_SetTipText,
    Cmd_GetImageSequences,
    Cmd_GetSeparatorHandle,
    Cmd_GetDateHandle,
    Cmd_GetDate,
    Cmd_SetDate,
    Cmd_OpenDate,
    Cmd_GetDateTimestamp,
    Cmd_GetCalendarHandle,
    Cmd_GetCalendarDate,
    Cmd_SetCalendarDate,
    Cmd_GetCalendarTimestamp,
    Cmd_GetColorPickerHandle,
    Cmd_GetColor,
    Cmd_SetColor,
    Cmd_OpenColorPicker,
    Cmd_GetColorHex,
    Cmd_GetLoadingHandle,
    Cmd_StartLoading,
    Cmd_StopLoading,
    Cmd_GetLoadingState,
    Cmd_GetListBoxHandle,
    Cmd_GetListCount,
    Cmd_GetListSelected,
    Cmd_SetListSelected,
    Cmd_AddListItem,
    Cmd_InsertListItem,
    Cmd_RemoveListItem,
    Cmd_ClearListItems,
    Cmd_GetListItem,
    Cmd_SetListItem,
    Cmd_GetViewColumnCount,
    Cmd_SetViewColumnTitle,
    Cmd_RemoveViewColumn,
    Cmd_GetViewColumnTitle,
    Cmd_SetViewColumnWidth,
    Cmd_ImportVirtualTable,
    Cmd_TableStat,
    Cmd_TableFilter,
    Cmd_TableClearFilter,
    Cmd_TableMatch,
    Cmd_TableFind,
    Cmd_TableGetCell,
    Cmd_TableSetCell,
    Cmd_TableSort,
    Cmd_TreeParseJson,
    Cmd_DataParseJson,
    Cmd_DataJsonText,
    Cmd_DataJsonArrayCount,
    Cmd_DataJsonMemberCount,
    Cmd_DataParseXml,
    Cmd_DataXmlText,
    Cmd_DataXmlAttr,
    Cmd_DataXmlNodeCount,
    Cmd_DataClear,
    Cmd_DataJsonInt,
    Cmd_DataJsonDouble,
    Cmd_DataJsonBool,
    Cmd_DataJsonExists,
    Cmd_DataXmlExists,
    Cmd_PagerHandle,
    Cmd_PagerPage,
    Cmd_PagerSetPage,
    Cmd_PagerSize,
    Cmd_PagerSetSize,
    Cmd_PagerSetTotal,
    Cmd_PagerSetPages,
    Cmd_PagerPages,
    Cmd_DataSetHandle,
    Cmd_DataSetRows,
    Cmd_DataSetCols,
    Cmd_DataSetGet,
    Cmd_DataSetSet,
    Cmd_DataSetAddRow,
    Cmd_DataSetInsertRow,
    Cmd_DataSetRemoveRow,
    Cmd_DataSetClear,
    Cmd_DataSetSort,
    Cmd_BindDataSet,
    Cmd_RefreshBinding,
    Cmd_UnbindDataSet,
    Cmd_GetBindSource,
    Cmd_WpfInfo,
    Cmd_WpfWarning,
    Cmd_WpfError,
    Cmd_WpfQuestion,
    Cmd_WpfOpenFile,
    Cmd_WpfSaveFile,
    Cmd_WpfSelectFolder,
    Cmd_PopupContextMenu,
    Cmd_StatusHandle,
    Cmd_StatusText,
    Cmd_StatusSetText,
    Cmd_StatusRightText,
    Cmd_StatusSetRightText,
    Cmd_NotifyHandle,
    Cmd_NotifyShow,
    Cmd_NotifyHide,
    Cmd_NotifySetTitle,
    Cmd_NotifySetText,
    Cmd_NotifyState,
    Cmd_TrayHandle,
    Cmd_TrayShow,
    Cmd_TrayHide,
    Cmd_TraySetIcon,
    Cmd_TraySetTip,
    Cmd_TraySetMenu,
    Cmd_TrayPopup,
    Cmd_ToolbarHandle,
    Cmd_ToolbarCount,
    Cmd_ToolbarItem,
    Cmd_ShapeHandle,
    Cmd_ShapeFill,
    Cmd_ShapeSetFill,
    Cmd_ShapeStroke,
    Cmd_ShapeSetStroke,
    Cmd_MediaHandle,
    Cmd_MediaOpen,
    Cmd_MediaPlay,
    Cmd_MediaPause,
    Cmd_MediaStop,
    Cmd_MediaSeekTime,
    Cmd_MediaSeekFrame,
    Cmd_MediaTime,
    Cmd_MediaFrame,
    Cmd_MediaDuration,
    Cmd_MediaFrames,
    Cmd_MediaExportCurrent,
    Cmd_MediaExportFrame,
    Cmd_MediaSetVolume,
    Cmd_WebHandle,
    Cmd_WebNavigate,
    Cmd_WebBack,
    Cmd_WebForward,
    Cmd_WebReload,
    Cmd_WebStop,
    Cmd_WebDevTools,
    Cmd_WebExecute,
    Cmd_WebContinue,
    Cmd_WebRedirect,
    Cmd_WebFulfill,
    Cmd_WebExport,
    Cmd_WebClear,
    Cmd_WebFilter,
    Cmd_WebSetRedirect,
    Cmd_WebAddRedirect,
    Cmd_WebRemoveRedirect,
    Cmd_WebClearRedirect,
    Cmd_WebGetRedirect,
    Cmd_ZlibCompress,
    Cmd_ZlibUncompress,
    Cmd_RegexReplace,
    Cmd_RegexExtract,
    Cmd_ContentGet,
    Cmd_BinReplace,
    Cmd_ContentReplace,
    Cmd_LastError,
    Cmd_LastMatchCount,
    Cmd_DataHead,
    Cmd_WebFetch,
    Cmd_WebStatus,
    Cmd_WebError,
    Cmd_SelfCheck,
    Cmd_SelfCheckPtr,
    Cmd_SplitConfig,
};

static const char* const s_cmdNames[] =
{
    "Cmd_GetWindowHandle",
    "Cmd_GetPanelHandle",
    "Cmd_GetButtonHandle",
    "Cmd_GetMenuHandle",
    "Cmd_GetGridHandle",
    "Cmd_GetStackHandle",
    "Cmd_GetDockHandle",
    "Cmd_GetWrapHandle",
    "Cmd_GetCanvasHandle",
    "Cmd_EditMenuItems",
    "Cmd_GetTitle",
    "Cmd_GetText",
    "Cmd_GetBorderHandle",
    "Cmd_GetScrollHandle",
    "Cmd_GetGroupHandle",
    "Cmd_GetTabsHandle",
    "Cmd_GetExpandHandle",
    "Cmd_GetSplitHandle",
    "Cmd_GetPopupHandle",
    "Cmd_EditTabItems",
    "Cmd_GetLabelHandle",
    "Cmd_GetEditHandle",
    "Cmd_GetPasswordHandle",
    "Cmd_GetRichTextHandle",
    "Cmd_GetCheckHandle",
    "Cmd_GetChecked",
    "Cmd_GetRadioHandle",
    "Cmd_AppendText",
    "Cmd_Clear",
    "Cmd_AppendRtf",
    "Cmd_AppendImage",
    "Cmd_GetRtf",
    "Cmd_SetRtf",
    "Cmd_GetToggleHandle",
    "Cmd_SetUtf8Mode",
    "Cmd_GetUtf8Mode",
    "Cmd_TextToUtf8",
    "Cmd_Utf8ToText",
    "Cmd_TextToUtf8Bin",
    "Cmd_GetUtf8TextBin",
    "Cmd_SetUtf8TextBin",
    "Cmd_GetUtf8TitleBin",
    "Cmd_SetUtf8TitleBin",
    "Cmd_GetUtf8ItemsBin",
    "Cmd_SetUtf8ItemsBin",
    "Cmd_GetUtf8TabItemsBin",
    "Cmd_SetUtf8TabItemsBin",
    "Cmd_ExportText",
    "Cmd_ImportText",
    "Cmd_ExportRtf",
    "Cmd_ImportRtf",
    "Cmd_GetComboHandle",
    "Cmd_GetComboSel",
    "Cmd_GetComboText",
    "Cmd_AddComboItem",
    "Cmd_ClearComboItems",
    "Cmd_ComboSetItem",
    "Cmd_ComboInsertItem",
    "Cmd_ComboRemoveItem",
    "Cmd_ComboGetItem",
    "Cmd_ComboCount",
    "Cmd_ComboSetItemUtf8",
    "Cmd_ComboAddItemUtf8",
    "Cmd_ComboGetItemUtf8",
    "Cmd_GetNumber",
    "Cmd_SetNumber",
    "Cmd_GetNumberText",
    "Cmd_GetNumberHandle",
    "Cmd_GetSliderHandle",
    "Cmd_GetSlider",
    "Cmd_SetSlider",
    "Cmd_GetSliderText",
    "Cmd_GetProgressHandle",
    "Cmd_GetProgress",
    "Cmd_SetProgress",
    "Cmd_GetProgressText",
    "Cmd_GetImageHandle",
    "Cmd_SetImageSource",
    "Cmd_GetImageSource",
    "Cmd_ReloadImage",
    "Cmd_GetLinkHandle",
    "Cmd_GetLinkText",
    "Cmd_SetLinkText",
    "Cmd_OpenLink",
    "Cmd_GetTipHandle",
    "Cmd_ShowTip",
    "Cmd_HideTip",
    "Cmd_SetTipText",
    "Cmd_GetImageSequences",
    "Cmd_GetSeparatorHandle",
    "Cmd_GetDateHandle",
    "Cmd_GetDate",
    "Cmd_SetDate",
    "Cmd_OpenDate",
    "Cmd_GetDateTimestamp",
    "Cmd_GetCalendarHandle",
    "Cmd_GetCalendarDate",
    "Cmd_SetCalendarDate",
    "Cmd_GetCalendarTimestamp",
    "Cmd_GetColorPickerHandle",
    "Cmd_GetColor",
    "Cmd_SetColor",
    "Cmd_OpenColorPicker",
    "Cmd_GetColorHex",
    "Cmd_GetLoadingHandle",
    "Cmd_StartLoading",
    "Cmd_StopLoading",
    "Cmd_GetLoadingState",
    "Cmd_GetListBoxHandle",
    "Cmd_GetListCount",
    "Cmd_GetListSelected",
    "Cmd_SetListSelected",
    "Cmd_AddListItem",
    "Cmd_InsertListItem",
    "Cmd_RemoveListItem",
    "Cmd_ClearListItems",
    "Cmd_GetListItem",
    "Cmd_SetListItem",
    "Cmd_GetViewColumnCount",
    "Cmd_SetViewColumnTitle",
    "Cmd_RemoveViewColumn",
    "Cmd_GetViewColumnTitle",
    "Cmd_SetViewColumnWidth",
    "Cmd_ImportVirtualTable",
    "Cmd_TableStat",
    "Cmd_TableFilter",
    "Cmd_TableClearFilter",
    "Cmd_TableMatch",
    "Cmd_TableFind",
    "Cmd_TableGetCell",
    "Cmd_TableSetCell",
    "Cmd_TableSort",
    "Cmd_TreeParseJson",
    "Cmd_DataParseJson",
    "Cmd_DataJsonText",
    "Cmd_DataJsonArrayCount",
    "Cmd_DataJsonMemberCount",
    "Cmd_DataParseXml",
    "Cmd_DataXmlText",
    "Cmd_DataXmlAttr",
    "Cmd_DataXmlNodeCount",
    "Cmd_DataClear",
    "Cmd_DataJsonInt",
    "Cmd_DataJsonDouble",
    "Cmd_DataJsonBool",
    "Cmd_DataJsonExists",
    "Cmd_DataXmlExists",
    "Cmd_PagerHandle",
    "Cmd_PagerPage",
    "Cmd_PagerSetPage",
    "Cmd_PagerSize",
    "Cmd_PagerSetSize",
    "Cmd_PagerSetTotal",
    "Cmd_PagerSetPages",
    "Cmd_PagerPages",
    "Cmd_DataSetHandle",
    "Cmd_DataSetRows",
    "Cmd_DataSetCols",
    "Cmd_DataSetGet",
    "Cmd_DataSetSet",
    "Cmd_DataSetAddRow",
    "Cmd_DataSetInsertRow",
    "Cmd_DataSetRemoveRow",
    "Cmd_DataSetClear",
    "Cmd_DataSetSort",
    "Cmd_BindDataSet",
    "Cmd_RefreshBinding",
    "Cmd_UnbindDataSet",
    "Cmd_GetBindSource",
    "Cmd_WpfInfo",
    "Cmd_WpfWarning",
    "Cmd_WpfError",
    "Cmd_WpfQuestion",
    "Cmd_WpfOpenFile",
    "Cmd_WpfSaveFile",
    "Cmd_WpfSelectFolder",
    "Cmd_PopupContextMenu",
    "Cmd_StatusHandle",
    "Cmd_StatusText",
    "Cmd_StatusSetText",
    "Cmd_StatusRightText",
    "Cmd_StatusSetRightText",
    "Cmd_NotifyHandle",
    "Cmd_NotifyShow",
    "Cmd_NotifyHide",
    "Cmd_NotifySetTitle",
    "Cmd_NotifySetText",
    "Cmd_NotifyState",
    "Cmd_TrayHandle",
    "Cmd_TrayShow",
    "Cmd_TrayHide",
    "Cmd_TraySetIcon",
    "Cmd_TraySetTip",
    "Cmd_TraySetMenu",
    "Cmd_TrayPopup",
    "Cmd_ToolbarHandle",
    "Cmd_ToolbarCount",
    "Cmd_ToolbarItem",
    "Cmd_ShapeHandle",
    "Cmd_ShapeFill",
    "Cmd_ShapeSetFill",
    "Cmd_ShapeStroke",
    "Cmd_ShapeSetStroke",
    "Cmd_MediaHandle",
    "Cmd_MediaOpen",
    "Cmd_MediaPlay",
    "Cmd_MediaPause",
    "Cmd_MediaStop",
    "Cmd_MediaSeekTime",
    "Cmd_MediaSeekFrame",
    "Cmd_MediaTime",
    "Cmd_MediaFrame",
    "Cmd_MediaDuration",
    "Cmd_MediaFrames",
    "Cmd_MediaExportCurrent",
    "Cmd_MediaExportFrame",
    "Cmd_MediaSetVolume",
    "Cmd_WebHandle",
    "Cmd_WebNavigate",
    "Cmd_WebBack",
    "Cmd_WebForward",
    "Cmd_WebReload",
    "Cmd_WebStop",
    "Cmd_WebDevTools",
    "Cmd_WebExecute",
    "Cmd_WebContinue",
    "Cmd_WebRedirect",
    "Cmd_WebFulfill",
    "Cmd_WebExport",
    "Cmd_WebClear",
    "Cmd_WebFilter",
    "Cmd_WebSetRedirect",
    "Cmd_WebAddRedirect",
    "Cmd_WebRemoveRedirect",
    "Cmd_WebClearRedirect",
    "Cmd_WebGetRedirect",
    "Cmd_ZlibCompress",
    "Cmd_ZlibUncompress",
    "Cmd_RegexReplace",
    "Cmd_RegexExtract",
    "Cmd_ContentGet",
    "Cmd_BinReplace",
    "Cmd_ContentReplace",
    "Cmd_LastError",
    "Cmd_LastMatchCount",
    "Cmd_DataHead",
    "Cmd_WebFetch",
    "Cmd_WebStatus",
    "Cmd_WebError",
    "Cmd_SelfCheck",
    "Cmd_SelfCheckPtr",
    "Cmd_SplitConfig",
};

static INT s_winCmdIdx[]    = { 0, 10 };
static INT s_panelCmdIdx[]  = { 1 };
static INT s_buttonCmdIdx[] = { 2, 11 };
static INT s_menuCmdIdx[]   = { 3, 9, 177 };
static INT s_statusCmdIdx[] = { 178, 179, 180, 181, 182 };
static INT s_notifyCmdIdx[] = { 183, 184, 185, 186, 187, 188 };
static INT s_trayCmdIdx[] = { 189, 190, 191, 192, 193, 194, 195 };
static INT s_toolbarCmdIdx[] = { 196, 197, 198 };
static INT s_shapeCmdIdx[] = { 199, 200, 201, 202, 203 };
static INT s_mediaCmdIdx[] = { 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217 };
static INT s_webCmdIdx[] = { 218, 219, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236 };
static INT s_gridCmdIdx[]   = { 4 };
static INT s_stackCmdIdx[]  = { 5 };
static INT s_dockCmdIdx[]   = { 6 };
static INT s_wrapCmdIdx[]   = { 7 };
static INT s_canvasCmdIdx[] = { 8 };
static INT s_borderCmdIdx[] = { 12 };
static INT s_scrollCmdIdx[] = { 13 };
static INT s_groupCmdIdx[]  = { 14 };
static INT s_tabsCmdIdx[]   = { 15, 19 };
static INT s_expandCmdIdx[] = { 16 };
static INT s_splitCmdIdx[]  = { 17 };
static INT s_popupCmdIdx[]  = { 18 };
static INT s_labelCmdIdx[]  = { 20 };
static INT s_editCmdIdx[]   = { 21, 11, 27, 28, 47, 48 };
static INT s_passwordCmdIdx[] = { 22, 11, 27, 28, 47, 48 };
static INT s_richTextCmdIdx[] = { 23, 11, 27, 28, 29, 30, 31, 32, 47, 48, 49, 50 };
static INT s_checkCmdIdx[] = { 24, 25 };    // 取复选框句柄 / 取选中
static INT s_radioCmdIdx[] = { 26, 25 };    // 取单选按钮句柄 / 取选中
static INT s_toggleCmdIdx[] = { 33, 25 };   // 取切换按钮句柄 / 取选中
static INT s_comboCmdIdx[] = { 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63 };
static INT s_numberCmdIdx[] = { 67, 64, 65, 66 };
static INT s_sliderCmdIdx[] = { 68, 69, 70, 71 };
static INT s_progressCmdIdx[] = { 72, 73, 74, 75 };
static INT s_imageBoxCmdIdx[] = { 76, 77, 78, 79, 88 };
static INT s_linkCmdIdx[] = { 80, 81, 82, 83 };
static INT s_tipCmdIdx[] = { 84, 85, 86, 87 };
static INT s_sepCmdIdx[] = { 89 };
static INT s_dateCmdIdx[] = { 90, 91, 92, 93, 94 };
static INT s_calendarCmdIdx[] = { 95, 96, 97, 98 };
static INT s_colorCmdIdx[] = { 99, 100, 103, 101, 102 };
static INT s_loadingCmdIdx[] = { 104, 105, 106, 107 };
static INT s_listCmdIdx[] = { 108, 109, 110, 111, 112, 113, 114, 115, 116, 117 };
static INT s_treeCmdIdx[] = { 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 133 };
static INT s_dataCmdIdx[] = { 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147 };
static INT s_pagerCmdIdx[] = { 148, 149, 150, 151, 152, 153, 154, 155, 166, 167, 168, 169 };
static INT s_datasetCmdIdx[] = { 156, 157, 158, 159, 160, 161, 162, 163, 164, 165 };
static INT s_viewCmdIdx[] = { 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 166, 167, 168, 169 };
static INT s_tableCmdIdx[] = { 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 166, 167, 168, 169 };

// ---------------------------------------------------------------------------
// 数据类型

static LIB_DATA_TYPE_INFO s_dataTypes[] =
{
    {
        _WT("WPF窗口"), _WT("WpfWindow"), _WT("原生 WPF 窗口：菜单/容器/按钮的真正宿主"),
        2, s_winCmdIdx, LDT_WIN_UNIT, 1001,
        1, s_winEvents,
        41, s_winProps,
        Interface_Window,
        0, NULL,
    },
    {
        _WT("WPF容器"), _WT("WpfPanel"), _WT("WPF 圆角面板容器"),
        1, s_panelCmdIdx, LDT_WIN_UNIT, 1002,
        1, s_panelEvents,
        24, s_panelProps,
        Interface_Panel,
        0, NULL,
    },
    {
        _WT("WPF按钮"), _WT("WpfButton"), _WT("WPF 按钮"),
        2, s_buttonCmdIdx, LDT_WIN_UNIT, 1003,
        1, s_buttonEvents,
        39, s_buttonProps,
        Interface_Button,
        0, NULL,
    },
    {
        _WT("WPF菜单"), _WT("WpfMenu"), _WT("WPF 菜单栏/右键菜单（勾选/禁用/分隔线/图标）"),
        3, s_menuCmdIdx, LDT_WIN_UNIT, 1004,
        1, s_menuEvents,
        35, s_menuProps,
        Interface_Menu,
        0, NULL,
    },
    {
        _WT("WPF网格布局"), _WT("WpfGrid"), _WT("按行/列摆放子组件的网格布局"),
        1, s_gridCmdIdx, LDT_WIN_UNIT, 1005,
        1, s_panelEvents,
        26, s_gridProps,
        Interface_Grid,
        0, NULL,
    },
    {
        _WT("WPF堆叠布局"), _WT("WpfStack"), _WT("垂直/水平依次排列子组件的堆叠布局"),
        1, s_stackCmdIdx, LDT_WIN_UNIT, 1006,
        1, s_panelEvents,
        25, s_stackProps,
        Interface_Stack,
        0, NULL,
    },
    {
        _WT("WPF停靠布局"), _WT("WpfDock"), _WT("子组件按 左/上/右/下/填充 停靠的布局"),
        1, s_dockCmdIdx, LDT_WIN_UNIT, 1007,
        1, s_panelEvents,
        22, s_dockProps,
        Interface_Dock,
        0, NULL,
    },
    {
        _WT("WPF换行布局"), _WT("WpfWrap"), _WT("排满一行后自动换行的布局"),
        1, s_wrapCmdIdx, LDT_WIN_UNIT, 1008,
        1, s_panelEvents,
        25, s_wrapProps,
        Interface_Wrap,
        0, NULL,
    },
    {
        _WT("WPF画布"), _WT("WpfCanvas"), _WT("保持子组件绝对坐标的画布容器"),
        1, s_canvasCmdIdx, LDT_WIN_UNIT, 1009,
        1, s_panelEvents,
        22, s_canvasProps,
        Interface_Canvas,
        0, NULL,
    },
    {
        _WT("WPF边框"), _WT("WpfBorder"), _WT("带背景/边框/圆角的装饰边框（不改变子组件位置）"),
        1, s_borderCmdIdx, LDT_WIN_UNIT, 1010,
        1, s_panelEvents,
        22, s_borderProps,
        Interface_Border,
        0, NULL,
    },
    {
        _WT("WPF滚动视图"), _WT("WpfScroll"), _WT("纵向滚动容器：裁剪子组件，滚轮/滚动条滚动"),
        1, s_scrollCmdIdx, LDT_WIN_UNIT, 1011,
        1, s_panelEvents,
        22, s_scrollProps,
        Interface_Scroll,
        0, NULL,
    },
    {
        _WT("WPF分组框"), _WT("WpfGroup"), _WT("带标题的圆角分组框"),
        1, s_groupCmdIdx, LDT_WIN_UNIT, 1012,
        1, s_panelEvents,
        31, s_groupProps,
        Interface_Group,
        0, NULL,
    },
    {
        _WT("WPF标签页"), _WT("WpfTabs"), _WT("顶部标签栏，点击标签触发「页改变」"),
        2, s_tabsCmdIdx, LDT_WIN_UNIT, 1013,
        1, s_tabsEvents,
        43, s_tabsProps,
        Interface_Tabs,
        0, NULL,
    },
    {
        _WT("WPF展开面板"), _WT("WpfExpand"), _WT("可展开/收起的标题面板，收起时隐藏内部组件"),
        1, s_expandCmdIdx, LDT_WIN_UNIT, 1014,
        1, s_expandEvents,
        32, s_expandProps,
        Interface_Expand,
        0, NULL,
    },
    {
        _WT("WPF分割条"), _WT("WpfSplit"), _WT("可拖动分割条，拖动结束触发「位置改变」"),
        1, s_splitCmdIdx, LDT_WIN_UNIT, 1015,
        1, s_splitEvents,
        22, s_splitProps,
        Interface_Split,
        0, NULL,
    },
    {
        _WT("WPF弹出层"), _WT("WpfPopup"), _WT("置顶显示/隐藏的浮层容器"),
        1, s_popupCmdIdx, LDT_WIN_UNIT, 1016,
        1, s_panelEvents,
        28, s_popupProps,
        Interface_Popup,
        0, NULL,
    },
    {
        _WT("WPF标签"), _WT("WpfLabel"), _WT("显示文字的标签"),
        1, s_labelCmdIdx, LDT_WIN_UNIT, 1017,
        1, s_labelEvents,
        41, s_labelProps,
        Interface_Label,
        0, NULL,
    },
    {
        _WT("WPF编辑框"), _WT("WpfEdit"), _WT("单行/多行文本输入框"),
        6, s_editCmdIdx, LDT_WIN_UNIT, 1018,
        2, s_editEvents,
        43, s_editProps,
        Interface_Edit,
        0, NULL,
    },
    {
        _WT("WPF密码框"), _WT("WpfPassword"), _WT("单行密码输入框"),
        6, s_passwordCmdIdx, LDT_WIN_UNIT, 1019,
        2, s_editEvents,
        40, s_passwordProps,
        Interface_Password,
        0, NULL,
    },
    {
        _WT("WPF富文本框"), _WT("WpfRichText"), _WT("多行富文本编辑框"),
        12, s_richTextCmdIdx, LDT_WIN_UNIT, 1020,
        1, s_richTextEvents,
        41, s_richTextProps,
        Interface_RichText,
        0, NULL,
    },
    {
        _WT("WPF复选框"), _WT("WpfCheck"), _WT("文字 + 选中框"),
        2, s_checkCmdIdx, LDT_WIN_UNIT, 1021,
        1, s_checkEvents,
        41, s_checkProps,
        Interface_Check,
        0, NULL,
    },
    {
        _WT("WPF单选按钮"), _WT("WpfRadio"), _WT("组内互斥的单选按钮"),
        2, s_radioCmdIdx, LDT_WIN_UNIT, 1022,
        1, s_checkEvents,
        42, s_radioProps,
        Interface_Radio,
        0, NULL,
    },
    {
        _WT("WPF切换按钮"), _WT("WpfToggle"), _WT("可保持选中状态的按钮"),
        2, s_toggleCmdIdx, LDT_WIN_UNIT, 1023,
        1, s_checkEvents,
        42, s_toggleProps,
        Interface_Toggle,
        0, NULL,
    },
    {
        _WT("WPF组合框"), _WT("WpfCombo"), _WT("下拉选择框，可编辑"),
        13, s_comboCmdIdx, LDT_WIN_UNIT, 1024,
        2, s_comboEvents,
        42, s_comboProps,
        Interface_Combo,
        0, NULL,
    },
    {
        _WT("WPF数值框"), _WT("WpfNumber"), _WT("数值输入框，带上下调整"),
        4, s_numberCmdIdx, LDT_WIN_UNIT, 1025,
        1, s_numberEvents,
        43, s_numberProps,
        Interface_Number,
        0, NULL,
    },
    {
        _WT("WPF滑块"), _WT("WpfSlider"), _WT("水平/垂直滑动条"),
        4, s_sliderCmdIdx, LDT_WIN_UNIT, 1026,
        1, s_numberEvents,
        44, s_sliderProps,
        Interface_Slider,
        0, NULL,
    },
    {
        _WT("WPF进度条"), _WT("WpfProgress"), _WT("系统样式/自定义图片进度条"),
        4, s_progressCmdIdx, LDT_WIN_UNIT, 1027,
        1, s_numberEvents,
        49, s_progressProps,
        Interface_Progress,
        0, NULL,
    },
    {
        _WT("WPF图片框"), _WT("WpfImage"), _WT("本地/网络图片，支持 GIF/APNG/GAF"),
        5, s_imageBoxCmdIdx, LDT_WIN_UNIT, 1028,
        2, s_imageEvents,
        34, s_imageProps,
        Interface_Image,
        0, NULL,
    },
    {
        _WT("WPF超链接"), _WT("WpfLink"), _WT("可单击的文本链接"),
        4, s_linkCmdIdx, LDT_WIN_UNIT, 1029,
        1, s_linkEvents,
        42, s_linkProps,
        Interface_Link,
        0, NULL,
    },
    {
        _WT("WPF提示"), _WT("WpfTip"), _WT("可显示/隐藏的提示气泡"),
        4, s_tipCmdIdx, LDT_WIN_UNIT, 1030,
        0, NULL,
        40, s_tipProps,
        Interface_Tip,
        0, NULL,
    },
    {
        _WT("WPF分隔线"), _WT("WpfSeparator"), _WT("水平/垂直分隔线"),
        1, s_sepCmdIdx, LDT_WIN_UNIT, 1031,
        0, NULL,
        23, s_separatorProps,
        Interface_Separator,
        0, NULL,
    },
    {
        _WT("WPF日期选择"), _WT("WpfDate"), _WT("日期选择框，支持最小/最大日期"),
        5, s_dateCmdIdx, LDT_WIN_UNIT, 1032,
        1, s_dateEvents,
        28, s_dateProps,
        Interface_Date,
        0, NULL,
    },
    {
        _WT("WPF日历"), _WT("WpfCalendar"), _WT("月历视图，支持单日/范围/多选"),
        4, s_calendarCmdIdx, LDT_WIN_UNIT, 1033,
        1, s_calendarEvents,
        28, s_calendarProps,
        Interface_Calendar,
        0, NULL,
    },
    {
        _WT("WPF颜色选择器"), _WT("WpfColorPicker"), _WT("颜色选择器：色块 + 预设色板/系统调色板"),
        5, s_colorCmdIdx, LDT_WIN_UNIT, 1034,
        1, s_colorEvents,
        28, s_colorProps,
        Interface_ColorPicker,
        0, NULL,
    },
    {
        _WT("WPF等待动画"), _WT("WpfLoading"), _WT("环形/圆点/脉冲等待动画，可开始/停止"),
        4, s_loadingCmdIdx, LDT_WIN_UNIT, 1035,
        0, NULL,
        29, s_loadingProps,
        Interface_Loading,
        0, NULL,
    },
    {
        _WT("WPF列表框"), _WT("WpfListBox"), _WT("多行项目列表，支持选中/增删改"),
        10, s_listCmdIdx, LDT_WIN_UNIT, 1036,
        1, s_listEvents,
        42, s_listProps,
        Interface_ListBox,
        0, NULL,
    },
    {
        _WT("WPF列表视图"), _WT("WpfListView"), _WT("列表/详情模式，多列显示，可绑定数据集合"),
        21, s_viewCmdIdx, LDT_WIN_UNIT, 1037,
        1, s_listEvents,
        52, s_viewProps,
        Interface_ListView,
        0, NULL,
    },
    {
        _WT("WPF数据表格"), _WT("WpfTable"), _WT("只读多列数据表格，支持虚表导入/列管理/统计筛选/数据绑定"),
        29, s_tableCmdIdx, LDT_WIN_UNIT, 1038,
        1, s_listEvents,
        52, s_viewProps,
        Interface_Table,
        0, NULL,
    },
    {
        _WT("WPF树型框"), _WT("WpfTree"), _WT("缩进文本树，支持选中/增删改/JSON 解析"),
        11, s_treeCmdIdx, LDT_WIN_UNIT, 1039,
        1, s_listEvents,
        42, s_listProps,
        Interface_Tree,
        0, NULL,
    },
    {
        _WT("WPF数据类"), _WT("WpfDataClass"), _WT("公用 JSON/XML 类：解析后按路径取文本/数值/属性/节点数；不可见，方法见命令备注"),
        14, s_dataCmdIdx, LDT_WIN_UNIT, 1040,
        0, NULL,
        8, s_dataProps,
        Interface_DataTool,
        0, NULL,
    },
    {
        _WT("WPF分页条"), _WT("WpfPager"), _WT("分页条：自动/外部两种模式，0 基页码，可绑定数据集合"),
        12, s_pagerCmdIdx, LDT_WIN_UNIT, 1041,
        1, s_pageEvents,
        20, s_pagerProps,
        Interface_Pager,
        0, NULL,
    },
    {
        _WT("WPF数据集合"), _WT("WpfDataSet"), _WT("非可视数据集合：行/列、单元格、增删改、排序"),
        10, s_datasetCmdIdx, LDT_WIN_UNIT, 1042,
        0, NULL,
        10, s_datasetProps,
        Interface_DataSet,
        0, NULL,
    },
    {
        _WT("WPF状态栏"), _WT("WpfStatusBar"), _WT("左侧/右侧文本状态栏，支持点击"),
        5, s_statusCmdIdx, LDT_WIN_UNIT, 1043,
        1, s_panelEvents,
        34, s_statusProps,
        Interface_Status,
        0, NULL,
    },
    {
        _WT("WPF通知条"), _WT("WpfNotify"), _WT("信息/成功/警告/错误通知条，支持关闭和自动关闭"),
        6, s_notifyCmdIdx, LDT_WIN_UNIT, 1044,
        2, s_notifyEvents,
        38, s_notifyProps,
        Interface_Notify,
        0, NULL,
    },
    {
        _WT("WPF托盘图标"), _WT("WpfTray"), _WT("系统托盘图标：提示、右键菜单、单击/双击事件"),
        7, s_trayCmdIdx, LDT_WIN_UNIT, 1045,
        3, s_trayEvents,
        12, s_trayProps,
        Interface_Tray,
        0, NULL,
    },
    {
        _WT("WPF工具栏"), _WT("WpfToolbar"), _WT("工具栏：图标/文字按钮、分隔线、勾选/禁用"),
        3, s_toolbarCmdIdx, LDT_WIN_UNIT, 1046,
        1, s_toolbarEvents,
        37, s_toolbarProps,
        Interface_Toolbar,
        0, NULL,
    },
    {
        _WT("WPF形状"), _WT("WpfShape"), _WT("矩形/椭圆/线/路径，填充/线条/圆角"),
        5, s_shapeCmdIdx, LDT_WIN_UNIT, 1047,
        1, s_shapeEvents,
        22, s_shapeProps,
        Interface_Shape,
        0, NULL,
    },
    {
        _WT("WPF媒体播放器"), _WT("WpfMedia"), _WT("Alpha MOV/视频播放，时间轴/帧跳转、导出帧"),
        14, s_mediaCmdIdx, LDT_WIN_UNIT, 1048,
        4, s_mediaEvents,
        27, s_mediaProps,
        Interface_Media,
        0, NULL,
    },
    {
        _WT("WPF网页"), _WT("WpfWeb"), _WT("WebView2 浏览器：F12、抓包/过滤/改包/重定向"),
        19, s_webCmdIdx, LDT_WIN_UNIT, 1049,
        5, s_webEvents,
        23, s_webProps,
        Interface_Web,
        0, NULL,
    },
};

// ---------------------------------------------------------------------------
// 支持库信息

static INT WINAPI ELWP_Notify(INT nMsg, DWORD dwParam1, DWORD dwParam2);

static LIB_INFO s_libInfo =
{
    LIB_FORMAT_VER,
    _T("7E2F4C1A9B3D4A6E8C215D0F1B2A3C4D"),
    1, 0,
    ELWP_BUILD,
    3, 0, 3, 0,
    _T("易语言WPF组件库"),
    __GBK_LANG_VER,
    _WT("以 WPF 渲染的易语言窗口组件（窗口/菜单/容器/按钮 + 网格/堆叠/停靠/换行/画布）"),
    NULL,
    _WT("ELanguageWPF 项目组"),
    _WT(""),
    _WT(""),
    _WT(""),
    _WT(""),
    _WT(""),
    _WT("https://github.com/shiguregthb/ELanguageWPF"),
    _WT(""),
    sizeof(s_dataTypes) / sizeof(s_dataTypes[0]),
    s_dataTypes,
    4,
    _WT("Unicode\0UTF-8 / Unicode 文本模式\0" "对话框\0WPF 消息框 / 文件对话框\0" "数据与文本\0zlib 压缩/解压、正则替换\0" "网络\0WPF_网页访问\0\0"),
    sizeof(s_cmds) / sizeof(s_cmds[0]),
    s_cmds,
    s_cmdFuncs,
    NULL,
    NULL,
    ELWP_Notify,
    NULL,
    NULL,
    0,
    NULL,
    NULL,
};

extern "C" __declspec(dllexport) PLIB_INFO WINAPI GetNewInf()
{
    Trace("GetNewInf build=%d types=%d", ELWP_BUILD,
          (int)(sizeof(s_dataTypes) / sizeof(s_dataTypes[0])));
    return &s_libInfo;
}

static INT WINAPI ELWP_Notify(INT nMsg, DWORD dwParam1, DWORD dwParam2)
{
    (void)dwParam2;
    switch (nMsg)
    {
    case NL_SYS_NOTIFY_FUNCTION:
        g_notifySys = (PFN_NOTIFY_SYS)dwParam1;
        Trace("notify sys function set");
        return NR_OK;
    case NL_FREE_LIB_DATA:
        return NR_OK;
    case NL_GET_CMD_FUNC_NAMES:
        return (INT)s_cmdNames;
    case NL_GET_NOTIFY_LIB_FUNC_NAME:
        return (INT)"ELWP_Notify";
    case NL_GET_DEPENDENT_LIBS:
        return 0;
    case NL_UNLOAD_FROM_IDE:
        return NR_OK;
    }
    return NR_OK;
}
