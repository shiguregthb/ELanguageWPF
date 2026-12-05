// ELanguageWPF - 原生支持库公共定义
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <oleauto.h>

#ifndef _T
#define _T(x) x
#endif

#include "lib2.h"

#define ELWP_MAGIC   0x50574C45u   // 'ELWP'
#define ELWP_VERSION 1

enum ELWP_KIND
{
    K_WINDOW = 0,
    K_PANEL  = 1,
    K_BUTTON = 2
};

// 跨层属性号（与托管侧一致）
enum ELWP_PROP
{
    P_TITLE      = 1,
    P_BG         = 2,
    P_FG         = 3,
    P_RADIUS     = 4,
    P_TEXT       = 5,
    P_ENABLED    = 6,
    P_BORDERLESS = 7,
    P_BORDER     = 8,
    P_PADDING    = 9,
    P_FONTSIZE   = 10
};

enum ELWP_EVENT
{
    E_SIZE  = 0,
    E_CLICK = 0
};

// 组件属性数据块：由本库自行序列化，随窗体保存/还原
#pragma pack(push, 1)
struct UnitBlob
{
    DWORD    magic;
    INT      version;
    INT      kind;
    COLORREF bg;
    COLORREF fg;
    COLORREF border;
    INT      radius;
    INT      enabled;
    INT      borderless;
    INT      padding;
    INT      fontSize;
    char     tag[64];
    char     title[128];
    char     text[256];
};
#pragma pack(pop)

struct CUnit
{
    HWND      hWnd;
    INT       kind;
    BOOL      design;
    DWORD     formId;
    DWORD     unitId;
    UnitBlob  prop;
    HUNIT     eUnit;      // 易系统 CWnd*（NAS_CREATE_CWND_OBJECT_FROM_HWND），即返回给 IDE 的 HUNIT
    COLORREF  parentBg;   // 父窗口底色，用于绘制圆角/运行时填角
    BOOL      bgSampled;  // 是否已经采样过父窗口底色
    BOOL      suppressShow; // 创建时隐藏占位窗口，避免把透明覆盖层一起隐藏
    INT       bridge;     // 托管侧返回的句柄，0 表示未创建
};

extern HINSTANCE       g_hInst;
extern PFN_NOTIFY_SYS  g_notifySys;

INT   WINAPI NotifySys(INT nMsg, DWORD dwParam1 = 0, DWORD dwParam2 = 0);
void* MAlloc(size_t n);
void  MFree(void* p);
void  CopyText(char* dst, size_t cap, const char* src);
void  Trace(const char* fmt, ...);
void  ApplyWindowRegion(HWND h, int w, int hgt, int radius);
void  BridgeSetParentBg(CUnit* u, COLORREF color);
void  BridgeSyncGeometry(CUnit* u);

CUnit* UnitFromArg(PMDATA_INF pArgInf);
void   FireEvent(CUnit* u, INT eventIndex, INT argCount, const INT* args);

// 组件注册表（供托管回调跨线程查找）
void   RegisterUnit(CUnit* u);
void   UnregisterUnit(CUnit* u);
CUnit* FindUnitByBridge(INT bridgeHandle);
HWND   FindHwndByBridge(INT bridgeHandle);

// 托管桥
BOOL BridgeInit();
INT  BridgeCreate(CUnit* u);
void BridgeSet(CUnit* u, INT propId, INT intValue, const char* gbkText);
void BridgeResize(CUnit* u);
void BridgeDestroy(CUnit* u);

// 三个组件类型的接口入口（libinfo.cpp 使用）
PFN_INTERFACE WINAPI Interface_Window(INT no);
PFN_INTERFACE WINAPI Interface_Panel(INT no);
PFN_INTERFACE WINAPI Interface_Button(INT no);
