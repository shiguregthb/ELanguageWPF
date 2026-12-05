// ELanguageWPF - 支持库信息表与命令实现
#include "fne.h"
#include <string.h>

// ---------------------------------------------------------------------------
// 命令实现

static LPTSTR CmdResultText(PMDATA_INF pRet, const char* text)
{
    size_t n = strlen(text) + 1;
    char* p = (char*)MAlloc(n);
    if (p)
        memcpy(p, text, n);
    pRet->m_pText = p;
    pRet->m_dtDataType = SDT_TEXT;
    return p;
}

extern "C" void __cdecl Cmd_GetHandle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    pRet->m_int = u ? (INT)(INT_PTR)u->hWnd : 0;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_GetTitle(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    CmdResultText(pRet, u ? u->prop.title : "");
}

extern "C" void __cdecl Cmd_GetText(PMDATA_INF pRet, INT nArgCount, PMDATA_INF pArgInf)
{
    (void)nArgCount;
    CUnit* u = UnitFromArg(pArgInf);
    CmdResultText(pRet, u ? u->prop.text : "");
}

// ---------------------------------------------------------------------------
// 属性表

#define FIXED_PROPS \
    { _WT("左边"),     _WT("left"),         NULL, UD_INT,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("顶边"),     _WT("top"),          NULL, UD_INT,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("宽度"),     _WT("width"),        NULL, UD_INT,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("高度"),     _WT("height"),       NULL, UD_INT,    _PROP_OS(OS_ALL), NULL }, \
    { _WT("标记"),     _WT("tag"),          NULL, UD_TEXT,   _PROP_OS(OS_ALL), NULL }, \
    { _WT("可视"),     _WT("visible"),      NULL, UD_BOOL,   _PROP_OS(OS_ALL), NULL }, \
    { _WT("禁止"),     _WT("disable"),      NULL, UD_BOOL,   _PROP_OS(OS_ALL), NULL }, \
    { _WT("鼠标指针"), _WT("MousePointer"), NULL, UD_CURSOR, _PROP_OS(OS_ALL), NULL }

static UNIT_PROPERTY s_winProps[] =
{
    FIXED_PROPS,
    { _WT("标题"),   _WT("title"),      _WT("窗口标题栏文字"), UD_TEXT,  _PROP_OS(OS_ALL), NULL },
    { _WT("背景色"), _WT("backColor"),  NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("前景色"), _WT("foreColor"),  NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("圆角"),   _WT("radius"),     _WT("像素"),           UD_INT,   _PROP_OS(OS_ALL), NULL },
    { _WT("无边框"), _WT("borderless"), _WT("隐藏标题栏"),     UD_BOOL,  _PROP_OS(OS_ALL), NULL },
    { _WT("边框色"), _WT("borderColor"),NULL,                  UD_COLOR, _PROP_OS(OS_ALL), NULL },
};

static UNIT_PROPERTY s_panelProps[] =
{
    FIXED_PROPS,
    { _WT("背景色"), _WT("backColor"),   NULL,        UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("边框色"), _WT("borderColor"), NULL,        UD_COLOR, _PROP_OS(OS_ALL), NULL },
    { _WT("圆角"),   _WT("radius"),      _WT("像素"), UD_INT,   _PROP_OS(OS_ALL), NULL },
    { _WT("内边距"), _WT("padding"),     _WT("像素"), UD_INT,   _PROP_OS(OS_ALL), NULL },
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
};

// ---------------------------------------------------------------------------
// 事件表

static EVENT_ARG_INFO2 s_sizeArgs[] =
{
    { _WT("宽度"), _WT("改变后的宽度"), 0, SDT_INT },
    { _WT("高度"), _WT("改变后的高度"), 0, SDT_INT },
};

static EVENT_INFO2 s_winEvents[] =
{
    { _WT("尺寸被改变"), _WT("组件尺寸发生变化后触发"), EV_IS_VER2, 2, s_sizeArgs, _SDT_NULL },
};

static EVENT_INFO2 s_panelEvents[] =
{
    { _WT("被单击"), _WT("在面板空白处单击时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
};

static EVENT_INFO2 s_buttonEvents[] =
{
    { _WT("被单击"), _WT("按钮被单击时触发"), EV_IS_VER2, 0, NULL, _SDT_NULL },
};

// ---------------------------------------------------------------------------
// 命令表

static CMD_INFO s_cmds[] =
{
    { _WT("取窗口句柄"), _WT("GetWindowHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取容器句柄"), _WT("GetPanelHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取按钮句柄"), _WT("GetButtonHandle"), _WT("返回组件窗口句柄"), -1, 0, SDT_INT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取标题"), _WT("GetTitle"),  _WT("返回窗口标题"),     -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
    { _WT("取文本"), _WT("GetText"),   _WT("返回按钮文本"),     -1, 0, SDT_TEXT, 0, LVL_SIMPLE, 0, 0, 0, NULL },
};

static PFN_EXECUTE_CMD s_cmdFuncs[] =
{
    Cmd_GetHandle,
    Cmd_GetHandle,
    Cmd_GetHandle,
    Cmd_GetTitle,
    Cmd_GetText,
};

static const char* const s_cmdNames[] =
{
    "Cmd_GetHandle",
    "Cmd_GetHandle",
    "Cmd_GetHandle",
    "Cmd_GetTitle",
    "Cmd_GetText",
    NULL,
};

static INT s_winCmdIdx[]   = { 0, 3 };
static INT s_panelCmdIdx[] = { 1 };
static INT s_buttonCmdIdx[] = { 2, 4 };

// ---------------------------------------------------------------------------
// 数据类型

static LIB_DATA_TYPE_INFO s_dataTypes[] =
{
    {
        _WT("WPF窗口"), _WT("WpfWindow"), _WT("WPF 窗体外观容器"), 
        2, s_winCmdIdx, LDT_WIN_UNIT, 1001,
        1, s_winEvents,
        14, s_winProps,
        Interface_Window,
        0, NULL,
    },
    {
        _WT("WPF容器"), _WT("WpfPanel"), _WT("WPF 圆角面板容器"),
        1, s_panelCmdIdx, LDT_WIN_UNIT, 1002,
        1, s_panelEvents,
        12, s_panelProps,
        Interface_Panel,
        0, NULL,
    },
    {
        _WT("WPF按钮"), _WT("WpfButton"), _WT("WPF 按钮"),
        2, s_buttonCmdIdx, LDT_WIN_UNIT, 1003,
        1, s_buttonEvents,
        14, s_buttonProps,
        Interface_Button,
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
    13,
    3, 0, 3, 0,
    _T("易语言WPF组件库"),
    1,
    _WT("以 WPF 渲染的易语言窗口组件（M0：窗口/容器/按钮）"),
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
    0,
    _WT("\0"),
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
    Trace("GetNewInf build=%d types=%d", s_libInfo.m_nBuildNumber, s_libInfo.m_nDataTypeCount);
    return &s_libInfo;
}

static INT WINAPI ELWP_Notify(INT nMsg, DWORD dwParam1, DWORD dwParam2)
{
    (void)dwParam2;
    Trace("notify %d", nMsg);
    switch (nMsg)
    {
    case NL_SYS_NOTIFY_FUNCTION:
        g_notifySys = (PFN_NOTIFY_SYS)dwParam1;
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

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_hInst = hInst;
        DisableThreadLibraryCalls(hInst);
    }
    return TRUE;
}
