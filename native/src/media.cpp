// ELanguageWPF - E01 WPF媒体播放器命令
//
// 解码/渲染在托管 Core.dll（FFmpeg CLI + WPF WriteableBitmap）；
// 这里只负责参数、缓存与桥接。
#include "elwp.h"

static CUnit* MediaUnit(PMDATA_INF a)
{
    if (a == NULL)
        return NULL;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    return (u != NULL && u->kind == K_MEDIA) ? u : NULL;
}

static const char* MediaArg(INT n, PMDATA_INF a, INT i)
{
    return (n > i && a != NULL && a[i].m_pText) ? a[i].m_pText : "";
}

extern "C" void __cdecl Cmd_MediaHandle(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = MediaUnit(a);
    pRet->m_int = u ? (INT)(INT_PTR)u->hwnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_MediaOpen(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = MediaUnit(a);
    if (u == NULL) return;
    CopyApiText(u->prop.mediaFile, sizeof(u->prop.mediaFile), MediaArg(n, a, 1));
    if (u->bridgeId) BridgeSet(u, 900, 0, u->prop.mediaFile);
    InvalidateRect(u->hwnd, NULL, TRUE);
}

extern "C" void __cdecl Cmd_MediaPlay(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = MediaUnit(a);
    if (u != NULL && u->bridgeId) BridgeSet(u, 901, 0, "");
}

extern "C" void __cdecl Cmd_MediaPause(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = MediaUnit(a);
    if (u != NULL && u->bridgeId) BridgeSet(u, 902, 0, "");
}

extern "C" void __cdecl Cmd_MediaStop(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet; (void)n;
    CUnit* u = MediaUnit(a);
    if (u != NULL && u->bridgeId) BridgeSet(u, 903, 0, "");
}

extern "C" void __cdecl Cmd_MediaSeekTime(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = MediaUnit(a);
    if (u == NULL || n < 2) return;
    u->prop.mediaTime = a[1].m_int > 0 ? a[1].m_int : 0;
    if (u->bridgeId) BridgeSet(u, 904, u->prop.mediaTime, "");
}

extern "C" void __cdecl Cmd_MediaSeekFrame(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = MediaUnit(a);
    if (u == NULL || n < 2) return;
    u->prop.mediaFrame = a[1].m_int > 0 ? a[1].m_int : 0;
    if (u->bridgeId) BridgeSet(u, 905, u->prop.mediaFrame, "");
}

extern "C" void __cdecl Cmd_MediaTime(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = MediaUnit(a);
    pRet->m_int = u ? u->prop.mediaTime : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_MediaFrame(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = MediaUnit(a);
    pRet->m_int = u ? u->prop.mediaFrame : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_MediaDuration(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = MediaUnit(a);
    pRet->m_int = u ? u->prop.mediaDuration : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_MediaFrames(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n;
    CUnit* u = MediaUnit(a);
    pRet->m_int = u ? u->prop.mediaFrames : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_MediaExportCurrent(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = MediaUnit(a);
    if (u == NULL || !u->bridgeId) return;
    BridgeSet(u, 906, u->prop.mediaTime, MediaArg(n, a, 1));
}

extern "C" void __cdecl Cmd_MediaExportFrame(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = MediaUnit(a);
    if (u == NULL || !u->bridgeId) return;
    BridgeSet(u, 907, (n > 2) ? a[2].m_int : 0, MediaArg(n, a, 1));
}

extern "C" void __cdecl Cmd_MediaSetVolume(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)pRet;
    CUnit* u = MediaUnit(a);
    if (u == NULL || n < 2) return;
    u->prop.mediaVolume = a[1].m_int < 0 ? 0 : (a[1].m_int > 100 ? 100 : a[1].m_int);
    if (u->bridgeId) BridgeSet(u, 908, u->prop.mediaVolume, "");
}
