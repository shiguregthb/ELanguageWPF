using System;
using System.Runtime.InteropServices;
using System.Text;

namespace ELanguageWPF
{
    internal static class NativeMethods
    {
        [DllImport("kernel32.dll", SetLastError = true)]
        public static extern IntPtr GlobalFree(IntPtr hMem);

        [DllImport("user32.dll")]
        public static extern IntPtr GetAncestor(IntPtr hwnd, uint flags);

        [DllImport("user32.dll")]
        public static extern uint GetDpiForWindow(IntPtr hwnd);

        [DllImport("user32.dll")]
        public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr ctx);

        [DllImport("user32.dll")]
        public static extern bool SetParent(IntPtr child, IntPtr parent);

        [DllImport("user32.dll")]
        public static extern IntPtr GetParent(IntPtr hwnd);

        [DllImport("user32.dll")]
        public static extern bool IsWindow(IntPtr hwnd);

        [DllImport("user32.dll")]
        public static extern bool ShowWindow(IntPtr hwnd, int cmd);

        [DllImport("user32.dll")]
        public static extern int SetWindowRgn(IntPtr hwnd, IntPtr region, bool redraw);

        [DllImport("dwmapi.dll")]
        public static extern int DwmSetWindowAttribute(IntPtr hwnd, int attr, ref int value, int size);

        [DllImport("user32.dll")]
        public static extern bool GetClientRect(IntPtr hwnd, out RECT rect);

        [DllImport("user32.dll")]
        public static extern bool ClientToScreen(IntPtr hwnd, ref POINT pt);

        [DllImport("dwmapi.dll")]
        public static extern int DwmEnableBlurBehindWindow(IntPtr hwnd, ref DWM_BLURBEHIND blur);

        [DllImport("dwmapi.dll")]
        public static extern int DwmExtendFrameIntoClientArea(IntPtr hwnd, ref MARGINS margins);

        [DllImport("gdi32.dll")]
        public static extern IntPtr CreateRoundRectRgn(int left, int top, int right, int bottom,
            int width, int height);

        [DllImport("gdi32.dll")]
        public static extern bool DeleteObject(IntPtr obj);

        [StructLayout(LayoutKind.Sequential)]
        public struct MARGINS
        {
            public int cxLeftWidth;
            public int cxRightWidth;
            public int cyTopHeight;
            public int cyBottomHeight;
        }

        [DllImport("user32.dll")]
        public static extern int SetWindowCompositionAttribute(IntPtr hwnd,
            ref WINDOWCOMPOSITIONATTRIBDATA data);

        [DllImport("user32.dll")]
        public static extern bool SetWindowDisplayAffinity(IntPtr hwnd, uint affinity);

        [StructLayout(LayoutKind.Sequential)]
        public struct DWM_BLURBEHIND
        {
            public uint dwFlags;
            public bool fEnable;
            public IntPtr hRgnBlur;
            public bool fTransitionOnMaximized;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct AccentPolicy
        {
            public int AccentState;
            public int AccentFlags;
            public int GradientColor;
            public int AnimationId;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct WINDOWCOMPOSITIONATTRIBDATA
        {
            public int Attrib;
            public IntPtr pvData;
            public int cbData;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct POINT
        {
            public int X;
            public int Y;
        }

        [DllImport("user32.dll")]
        public static extern IntPtr SendMessage(IntPtr hwnd, int msg, IntPtr w, IntPtr l);

        [DllImport("user32.dll")]
        public static extern bool SetWindowPos(IntPtr hwnd, IntPtr after, int x, int y, int cx, int cy, uint flags);

        [DllImport("user32.dll")]
        public static extern bool GetWindowRect(IntPtr hwnd, out RECT rect);

        [DllImport("user32.dll")]
        public static extern bool PrintWindow(IntPtr hwnd, IntPtr hdc, uint flags);

        [DllImport("user32.dll")]
        public static extern IntPtr GetDC(IntPtr hwnd);

        [DllImport("user32.dll")]
        public static extern int ReleaseDC(IntPtr hwnd, IntPtr dc);

        [DllImport("user32.dll")]
        public static extern bool GetCursorPos(out POINT pt);

        [DllImport("user32.dll")]
        public static extern int GetSystemMetrics(int index);

        [DllImport("gdi32.dll")]
        public static extern IntPtr CreateCompatibleDC(IntPtr dc);

        [DllImport("gdi32.dll")]
        public static extern IntPtr CreateCompatibleBitmap(IntPtr dc, int w, int h);

        [DllImport("gdi32.dll")]
        public static extern IntPtr SelectObject(IntPtr dc, IntPtr obj);

        [DllImport("gdi32.dll")]
        public static extern bool BitBlt(IntPtr dst, int x, int y, int w, int h,
            IntPtr src, int sx, int sy, uint rop);

        [DllImport("gdi32.dll")]
        public static extern int GetDIBits(IntPtr dc, IntPtr bmp, uint start, uint lines,
            byte[] bits, ref BITMAPINFO bmi, uint usage);

        [DllImport("gdi32.dll")]
        public static extern bool DeleteDC(IntPtr dc);

        public const int SM_XVIRTUALSCREEN = 76;
        public const int SM_YVIRTUALSCREEN = 77;
        public const int SM_CXVIRTUALSCREEN = 78;
        public const int SM_CYVIRTUALSCREEN = 79;
        public const uint SRCCOPY = 0x00CC0020;

        [StructLayout(LayoutKind.Sequential)]
        public struct BITMAPINFOHEADER
        {
            public uint biSize;
            public int biWidth;
            public int biHeight;
            public ushort biPlanes;
            public ushort biBitCount;
            public uint biCompression;
            public uint biSizeImage;
            public int biXPelsPerMeter;
            public int biYPelsPerMeter;
            public uint biClrUsed;
            public uint biClrImportant;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct BITMAPINFO
        {
            public BITMAPINFOHEADER bmiHeader;
            public uint bmiColors;
        }

        public const uint GA_ROOT = 2;
        public const int WM_CLOSE = 0x0010;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct RECT
    {
        public int Left;
        public int Top;
        public int Right;
        public int Bottom;
    }

    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    internal struct UnitBlob
    {
        public uint Magic;
        public int Version;
        public int Kind;
        public uint Bg;
        public uint Fg;
        public uint Border;
        public int Radius;
        public int Enabled;
        public int Borderless;
        public int Padding;
        public int FontSize;

        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 64)]
        public byte[] Tag;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 128)]
        public byte[] Title;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 256)]
        public byte[] Text;

        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] MenuItems;

        public int Effect;
        public uint EffectColor;
        public int EffectAlpha;
        public int EffectBlur;
        public int EffectDepth;
        public int EffectDir;
        public int EffectOpacity;
        public int Animate;
        public int HideHost;

        public int MenuFontSize;
        public uint MenuBg;
        public uint MenuFg;
        public int MenuRadius;

        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] ImageFile;
        public int ImageMode;
        public int Movable;
        public int BtnMin;
        public int BtnMax;
        public int BtnClose;
        public int DpiScale;

        public int MenuOrient;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] MenuImage;
        public int MenuImageMode;
        public int MenuOpacity;
        public int MenuBlur;

        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 64)]
        public byte[] FontName;
        public int FontBold;
        public int FontItalic;
        public int FontUnderline;
        public int TextAlign;
        public int TextValign;

        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 128)]
        public byte[] GridCols;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 128)]
        public byte[] GridRows;
        public int GridGapX;
        public int GridGapY;
        public int StackOrient;
        public int StackSpacing;
        public int StackStretch;
        public int WrapOrient;
        public int WrapGapX;
        public int WrapGapY;
        public int DockEdge;
        public int GridRow;
        public int GridCol;
        public int GridRowSpan;
        public int GridColSpan;
        public int TabIndex;
        public int Expanded;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 256)]
        public byte[] TabItems;
        public int PageIndex;
        public int TabHeaderPos;
        public int TabTextVert;
        public int TabHideHeader;
        public uint TabHeaderBg;
        public uint TabHeaderSel;
        public uint TabHeaderFg;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] TabImageFile;
        public uint TabPageBg;
        public int TabDefaultColors;
        public int TabHeaderW;
        public int TabHeaderH;
        public int TabHeaderNav;
        public int LabelTransparent;
        public int LabelBorderless;
        public int LabelBorderWidth;
        public int LabelFrost;
        public int LabelFrostBlur;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 128)]
        public byte[] EditHint;
        public int EditMultiline;
        public int EditReadOnly;
        public int EditMaxLength;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] PasswordChar;
        public int CheckedState;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] RadioGroup;
        public uint CheckedBg;
        public uint CheckedFg;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] ComboItems;
        public int SelectedIndex;
        public int ComboEditable;
        public double NumberValue;
        public double NumberMin;
        public double NumberMax;
        public double NumberStep;
        public int NumberDecimals;
        public double SliderMin;
        public double SliderMax;
        public double SliderValue;
        public double SliderStep;
        public int SliderOrient;
        public int SliderShowValue;
        public double ProgressMin;
        public double ProgressMax;
        public double ProgressValue;
        public int ProgressOrient;
        public int ProgressShowText;
        public int ProgressIndeterminate;
        public int ProgressSystemStyle;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] ProgressBgImage;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] ProgressFillImage;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] ProgressThumbImage;
        public int ProgressImageMode;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 520)]
        public byte[] ImageSource;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 64)]
        public byte[] ImageAnim;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 520)]
        public byte[] LinkUrl;
        public uint LinkVisited;
        public uint LinkHover;
        public int TipAutoHide;
        public int TipVisible;
        public int SepOrient;
        public int SepThickness;
        public uint SepColor;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] DateText;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 64)]
        public byte[] DateFormat;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] DateMin;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] DateMax;
        public int DateShowWeek;
        public int DateEditable;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] CalDate;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] CalMin;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] CalMax;
        public int CalShowWeek;
        public int CalShowToday;
        public int CalMode;
        public uint ColorValue;
        public int ColorAlpha;
        public int ColorShowAlpha;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] ColorPresets;
        public int ColorPanelMode;

        // v31：窗口实体区域（内容区不参与磨砂，只处理边框/标题栏）
        public int SolidRegion;

        // v32：实体区域圆角（-1 = 跟随窗口圆角）
        public int SolidRadius;

        // v34：标题栏图标
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] IconFile;

        // v35：等待动画
        public int SpinStyle;
        public int SpinWidth;
        public int SpinRadius;
        public int SpinSpeed;
        public int SpinAuto;
        public int SpinPlaying;

        // v36：列表框
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 4096)]
        public byte[] ListItems;
        public int ListSelected;
        public int ListMulti;
        public int ListScroll;

        // v37：列表视图
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 1024)]
        public byte[] ViewColumns;
        public int ViewMode;
        public uint TableAltBg;
        public int TableEditable;
        public int TableRowNo;
        public int PagerMode;
        public int PagerPage;
        public int PagerSize;
        public int PagerTotal;
        public int PagerPages;

        // v41：数据绑定（C07）
        public uint BindFormId;
        public uint BindUnitId;
        public int BindAutoColumns;
        public int BindAutoRefresh;
        public uint BindPagerFormId;
        public uint BindPagerUnitId;

        // v42：右键菜单（D03，复用 WPF菜单）
        public int MenuMode;
        public uint CtxTargetFormId;
        public uint CtxTargetUnitId;

        // v43：状态栏（D05）
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 256)]
        public byte[] StatusRight;

        // v44：通知条（D10）
        public int NotifyType;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] NotifyIcon;
        public int NotifyClosable;
        public int NotifyAutoClose;

        // v45：托盘图标（D09）
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] TrayIcon;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 128)]
        public byte[] TrayTip;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] TrayMenu;
        public int TrayVisible;

        // v46：工具栏（D04）
        public int ToolIconSize;
        public int ToolShowText;
        public int ToolOrient;
        public int ToolSpacing;

        // v47：形状（E02）
        public int ShapeType;
        public uint ShapeFill;
        public uint ShapeStroke;
        public int ShapeStrokeWidth;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] ShapePath;
        public int ShapeOpacity;
        public int ShapeLineDir;

        // v48：媒体播放器（E01）
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 520)]
        public byte[] MediaFile;
        public int MediaAutoplay;
        public int MediaLoop;
        public int MediaMute;
        public int MediaVolume;
        public int MediaControls;
        public int MediaFrameMode;
        public int MediaStretch;
        public int MediaTime;
        public int MediaFrame;
        public int MediaDuration;
        public int MediaFrames;
        public int MediaTransparent;

        // v49：网页浏览（E04）
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 2048)]
        public byte[] WebUrl;
        public int WebDevTools;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 520)]
        public byte[] WebUserData;
        public int WebCapture;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 1024)]
        public byte[] WebFilter;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 2048)]
        public byte[] WebRedirect;
        public int WebIntercept;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 4096)]
        public byte[] WebInject;

        // v50：窗口透明开关
        public int WinTransparent;

        // v51：网页显示区圆角
        public int WebRadius;

        // v52：绘图板（E03）
        public int DrawPen;
        public int DrawWidth;
        public int DrawMode;
        public int DrawReadonly;

        // v53：图表（E05）
        public int ChartType;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 4096)]
        public byte[] ChartData;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 256)]
        public byte[] ChartTitle;
        public int ChartLegend;
        public int ChartValues;
        public int ChartGrid;
        public int ChartColor1;
        public int ChartColor2;
        public int ChartColor3;

        // v54：动画控制器（E06）
        public int AnimTarget;
        public int AnimProp;
        public double AnimFrom;
        public double AnimTo;
        public int AnimDuration;
        public int AnimDelay;
        public int AnimEasing;
        public int AnimLoop;
        public int AnimAutoReverse;
        public int AnimAutoStart;

        // v55：变换控制器（E07）
        public int TransTarget;
        public double TransRotate;
        public double TransScaleX;
        public double TransScaleY;
        public double TransTranslateX;
        public double TransTranslateY;
        public double TransSkewX;
        public double TransSkewY;
        public double TransOriginX;
        public double TransOriginY;
        public int TransAutoApply;

        // v56：Flash 浏览器（独立组件）
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 1024)]
        public byte[] FlashUrl;
        public int FlashEngine;
        public int FlashAutoplay;
        public int FlashLoop;
        public int FlashScale;
        public int FlashControls;
        public int FlashMute;
        public int FlashFullscreen;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 260)]
        public byte[] FlashRuffleDir;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] FlashVars;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 2048)]
        public byte[] FlashRedirect;
        public int FlashMenu;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 1024)]
        public byte[] FlashMovieData;
        public int FlashScriptAccess;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] FlashSwRemote;
        public int FlashEmbedMovie;
        public int FlashDeviceFont;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] FlashBase;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 32)]
        public byte[] FlashSAlign;
        public int FlashWMode;
        public int FlashAlignMode;
        public int FlashQuality;
        public int FlashCurrentFrame;
        public int FlashPlaying;
        public int FlashTabOrder;
        public int FlashBgColor;
        public int SolidTopLine;
        public int PacketEnabled;
        public int PacketPort;
        public int ProxyEnabled;
        public int ProxyListen;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 256)]
        public byte[] ProxyHost;
        public int ProxyTargetPort;
        public int WebWsCapture;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 2048)]
        public byte[] WebWsRules;
    }

    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    internal struct BridgeCommand
    {
        public uint Size;
        public uint Type;
        public int BridgeId;
        public int OwnerBridge;
        public int Kind;
        public IntPtr Hwnd;
        public RECT Rect;
        public UnitBlob Prop;
        public int PropId;
        public int IntValue;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 4096)]
        public byte[] Text;
        public int Utf8Mode;
        public double DoubleValue;
    }

    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    internal struct DialogRequest
    {
        public uint Size;
        public int Type;
        public int Buttons;
        public int Result;

        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 256)]
        public byte[] Title;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 4096)]
        public byte[] Text;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
        public byte[] Filter;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 520)]
        public byte[] Initial;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 520)]
        public byte[] ResultText;
        public int Timeout;
    }

    internal static class Const
    {
        public const int WM_APP = 0x8000;
        public const int MsgCommand = WM_APP + 100;
        public const int MsgGetRtf = WM_APP + 101;
        public const int MsgDialog = WM_APP + 102;
        public const int MsgWork = WM_APP + 103;

        public const int BC_CREATE = 1;
        public const int BC_SET = 2;
        public const int BC_GEOM = 3;
        public const int BC_VIS = 4;
        public const int BC_DESTROY = 5;
        public const int BC_ATTACH = 6;
        public const int BC_ACTIVATE = 7;

        public const int EV_CLICK = 0;
        public const int EV_MENU = 1;
        public const int EV_READY = 3;
        public const int EV_FAILED = 4;
        public const int EV_CLOSE = 5;
        public const int EV_TEXT = 6;
        public const int EV_ENTER = 7;
        public const int EV_CHECK = 8;
        public const int EV_SELCHANGE = 9;
        public const int EV_NUMBER = 10;
        public const int EV_LOAD = 11;
        public const int EV_MEDIA_POS = 12;
        public const int EV_MEDIA_OPEN = 13;
        public const int EV_MEDIA_END = 14;
        public const int EV_MEDIA_ERR = 15;
        public const int EV_WEB_NAV = 16;
        public const int EV_WEB_REQ = 17;
        public const int EV_WEB_RESP = 18;
        public const int EV_WEB_CONSOLE = 19;
        public const int EV_WEB_ERROR = 20;
        public const int EV_WEB_WS_SEND = 26;
        public const int EV_WEB_WS_RECV = 27;
        public const int EV_DRAW_CHANGED = 21;
        public const int EV_CHART_CLICK = 22;
        public const int EV_ANIM_DONE = 23;
        public const int EV_FLASH_LOAD = 24;
        public const int EV_FLASH_ERROR = 25;

        public const int K_WINDOW = 0;
        public const int K_PANEL = 1;
        public const int K_BUTTON = 2;
        public const int K_MENU = 3;
        public const int K_GRID = 4;
        public const int K_STACK = 5;
        public const int K_DOCK = 6;
        public const int K_WRAP = 7;
        public const int K_CANVAS = 8;
        public const int K_BORDER = 9;
        public const int K_SCROLL = 10;
        public const int K_GROUP = 11;
        public const int K_TABS = 12;
        public const int K_EXPAND = 13;
        public const int K_SPLIT = 14;
        public const int K_POPUP = 15;
        public const int K_LABEL = 16;
        public const int K_EDIT = 17;
        public const int K_PASSWORD = 18;
        public const int K_RICHTEXT = 19;
        public const int K_CHECK = 20;
        public const int K_RADIO = 21;
        public const int K_TOGGLE = 22;
        public const int K_COMBO = 23;
        public const int K_NUMBER = 24;
        public const int K_SLIDER = 25;
        public const int K_PROGRESS = 26;
        public const int K_IMAGE = 27;
        public const int K_LINK = 28;
        public const int K_TIP = 29;
        public const int K_SEPARATOR = 30;
        public const int K_DATE = 31;
        public const int K_CALENDAR = 32;
        public const int K_COLORPICKER = 33;
        public const int K_LOADING = 34;
        public const int K_LISTBOX = 35;
        public const int K_LISTVIEW = 36;
        public const int K_TABLE = 37;
        public const int K_TREE = 38;
        public const int K_DATATOOL = 39;
        public const int K_PAGER = 40;
        public const int K_STATUS = 42;
        public const int K_NOTIFY = 43;
        public const int K_TRAY = 44;
        public const int K_TOOLBAR = 45;
        public const int K_SHAPE = 46;
        public const int K_MEDIA = 47;
        public const int K_WEB = 48;
        public const int K_DRAW = 49;
        public const int K_CHART = 50;
        public const int K_ANIM = 51;
        public const int K_TRANS = 52;
        public const int K_FLASH = 53;
        public const int K_FLASH_PLAYER = 54;

        public const int P_TITLE = 1;
        public const int P_BG = 2;
        public const int P_FG = 3;
        public const int P_RADIUS = 4;
        public const int P_TEXT = 5;
        public const int P_ENABLED = 6;
        public const int P_BORDERLESS = 7;
        public const int P_BORDER = 8;
        public const int P_PADDING = 9;
        public const int P_FONTSIZE = 10;
        public const int P_HIDE_HOST = 11;
        public const int P_EFFECT = 12;
        public const int P_EFFECT_COLOR = 13;
        public const int P_EFFECT_BLUR = 14;
        public const int P_EFFECT_DEPTH = 15;
        public const int P_EFFECT_DIR = 16;
        public const int P_EFFECT_OPACITY = 17;
        public const int P_ANIMATE = 18;
        public const int P_MENU_ITEMS = 19;
        public const int P_MENU_FONT = 20;
        public const int P_MENU_BG = 21;
        public const int P_MENU_FG = 22;
        public const int P_MENU_RADIUS = 23;
        public const int P_IMAGE = 24;
        public const int P_IMAGE_MODE = 25;
        public const int P_MOVABLE = 26;
        public const int P_BTN_MIN = 27;
        public const int P_BTN_MAX = 28;
        public const int P_BTN_CLOSE = 29;
        public const int P_DPI_SCALE = 30;
        public const int P_MENU_ORIENT = 31;
        public const int P_MENU_IMAGE = 32;
        public const int P_MENU_IMAGE_MODE = 33;
        public const int P_MENU_OPACITY = 34;
        public const int P_MENU_BLUR = 35;
        public const int P_MENU_IN_TITLE = 36;
        public const int P_FROST_SCOPE = 37;   // 已废弃（build 162 合并到 P_SOLID_REGION，保留仅作说明）
        public const int P_MENU_ALIGN = 38;
        public const int P_FONT_NAME = 39;
        public const int P_FONT_BOLD = 40;
        public const int P_FONT_ITALIC = 41;
        public const int P_FONT_UNDERLINE = 42;
        public const int P_TEXT_ALIGN = 43;
        public const int P_TEXT_VALIGN = 44;

        public const int P_GRID_COLS = 45;
        public const int P_GRID_ROWS = 46;
        public const int P_GRID_GAP_X = 47;
        public const int P_GRID_GAP_Y = 48;
        public const int P_STACK_ORIENT = 49;
        public const int P_STACK_SPACING = 50;
        public const int P_STACK_STRETCH = 51;
        public const int P_WRAP_ORIENT = 52;
        public const int P_WRAP_GAP_X = 53;
        public const int P_WRAP_GAP_Y = 54;
        public const int P_DOCK_EDGE = 55;
        public const int P_GRID_ROW = 56;
        public const int P_GRID_COL = 57;
        public const int P_GRID_ROWSPAN = 58;
        public const int P_GRID_COLSPAN = 59;
        public const int P_TAB_INDEX = 60;
        public const int P_EXPANDED = 61;
        public const int P_TAB_ITEMS = 62;
        public const int P_PAGE = 63;
        public const int P_TAB_HEADER_POS = 64;
        public const int P_TAB_TEXT_VERT = 65;
        public const int P_TAB_HIDE_HEAD = 66;
        public const int P_TAB_HEADER_BG = 67;
        public const int P_TAB_HEADER_SEL = 68;
        public const int P_TAB_HEADER_FG = 69;
        public const int P_TAB_HEADER_IMG = 70;
        public const int P_TAB_PAGE_BG = 71;
        public const int P_TAB_DEF_COLORS = 72;
        public const int P_TAB_HEADER_W = 73;
        public const int P_TAB_HEADER_H = 74;
        public const int P_TAB_NAV = 76;
        public const int P_TRANSPARENT_BG = 81;
        public const int P_LABEL_BORDERLESS = 82;
        public const int P_BORDER_WIDTH = 83;
        public const int P_LABEL_FROST = 84;
        public const int P_FROST_BLUR = 85;
        public const int P_EDIT_HINT = 86;
        public const int P_EDIT_MULTILINE = 87;
        public const int P_EDIT_READONLY = 88;
        public const int P_EDIT_MAXLEN = 89;
        public const int P_PWD_CHAR = 90;
        public const int P_CHECKED = 91;
        public const int P_RADIO_GROUP = 92;
        public const int P_APPEND_TEXT = 93;
        public const int P_APPEND_RTF = 94;
        public const int P_SET_RTF = 95;
        public const int P_APPEND_IMAGE = 96;
        public const int P_CLEAR = 97;
        public const int P_CHECKED_BG = 98;
        public const int P_CHECKED_FG = 99;
        public const int P_EXPORT_TEXT = 100;
        public const int P_IMPORT_TEXT = 101;
        public const int P_EXPORT_RTF = 102;
        public const int P_IMPORT_RTF = 103;
        public const int P_SEL_INDEX = 104;
        public const int P_COMBO_ITEMS = 105;
        public const int P_EDITABLE = 106;
        public const int P_COMBO_ADD = 107;
        public const int P_COMBO_CLEAR = 108;
        public const int P_COMBO_SET = 109;
        public const int P_COMBO_INSERT = 110;
        public const int P_COMBO_REMOVE = 111;
        public const int P_NUMBER_VALUE = 112;
        public const int P_NUMBER_MIN = 113;
        public const int P_NUMBER_MAX = 114;
        public const int P_NUMBER_STEP = 115;
        public const int P_NUMBER_DECIMALS = 116;
        public const int P_SLIDER_MIN = 117;
        public const int P_SLIDER_MAX = 118;
        public const int P_SLIDER_VALUE = 119;
        public const int P_SLIDER_STEP = 120;
        public const int P_SLIDER_ORIENT = 121;
        public const int P_SLIDER_SHOWVALUE = 122;
        public const int P_PROGRESS_MIN = 123;
        public const int P_PROGRESS_MAX = 124;
        public const int P_PROGRESS_VALUE = 125;
        public const int P_PROGRESS_ORIENT = 126;
        public const int P_PROGRESS_SHOWTEXT = 127;
        public const int P_PROGRESS_INDETERMINATE = 128;
        public const int P_PROGRESS_SYSTEMSTYLE = 129;
        public const int P_PROGRESS_BGIMAGE = 130;
        public const int P_PROGRESS_FILLIMAGE = 131;
        public const int P_PROGRESS_THUMBIMAGE = 132;
        public const int P_PROGRESS_IMAGEMODE = 133;
        public const int P_IMAGE_SOURCE = 134;
        public const int P_IMAGE_ANIM = 136;
        public const int P_LINK_TEXT = 137;
        public const int P_LINK_URL = 138;
        public const int P_LINK_VISITED = 139;
        public const int P_LINK_HOVER = 140;
        public const int P_TIP_TEXT = 141;
        public const int P_TIP_AUTOHIDE = 142;
        public const int P_TIP_VISIBLE = 143;
        public const int P_SEP_ORIENT = 144;
        public const int P_SEP_THICKNESS = 145;
        public const int P_SEP_COLOR = 146;
        public const int P_DATE_TEXT = 147;
        public const int P_DATE_FORMAT = 148;
        public const int P_DATE_MIN = 149;
        public const int P_DATE_MAX = 150;
        public const int P_DATE_SHOWWEEK = 151;
        public const int P_DATE_EDITABLE = 152;
        public const int P_DATE_OPEN = 153;
        public const int P_CAL_DATE = 154;
        public const int P_CAL_MIN = 155;
        public const int P_CAL_MAX = 156;
        public const int P_CAL_SHOWWEEK = 157;
        public const int P_CAL_SHOWTODAY = 158;
        public const int P_CAL_MODE = 159;
        public const int P_COLOR_VALUE = 160;
        public const int P_COLOR_ALPHA = 161;
        public const int P_COLOR_SHOWALPHA = 162;
        public const int P_COLOR_PRESETS = 163;
        public const int P_COLOR_OPEN = 164;
        public const int P_COLOR_PANEL = 165;
        public const int P_SOLID_REGION = 166;
        public const int P_SOLID_RADIUS = 167;
        public const int P_ICON = 168;
        public const int P_SPIN_STYLE = 169;
        public const int P_SPIN_WIDTH = 170;
        public const int P_SPIN_RADIUS = 171;
        public const int P_SPIN_SPEED = 172;
        public const int P_SPIN_AUTO = 173;
        public const int P_SPIN_PLAYING = 174;
        public const int P_LIST_ITEMS = 175;
        public const int P_LIST_SELECTED = 176;
        public const int P_LIST_MULTI = 177;
        public const int P_LIST_SCROLL = 178;
        public const int P_VIEW_COLUMNS = 179;
        public const int P_VIEW_MODE = 180;
        public const int P_VIEW_IMPORT = 181;
        public const int P_TABLE_ALT_BG = 182;
        public const int P_TABLE_FILTER = 183;
        public const int P_TABLE_EDITABLE = 184;
        public const int P_TABLE_ROWNO = 185;
        public const int P_PAGER_MODE = 186;
        public const int P_PAGER_PAGE = 187;
        public const int P_PAGER_SIZE = 188;
        public const int P_PAGER_TOTAL = 189;
        public const int P_PAGER_PAGES = 190;
        public const int P_BIND_SOURCE = 191;
        public const int P_BIND_SOURCE_ID = 192;
        public const int P_BIND_AUTO_COLUMNS = 193;
        public const int P_BIND_AUTO_REFRESH = 194;
        public const int P_BIND_PAGER = 195;
        public const int P_BIND_PAGER_ID = 196;
        public const int P_MENU_MODE = 197;
        public const int P_CONTEXT_TARGET = 198;
        public const int P_CONTEXT_TARGET_ID = 199;
        public const int P_CONTEXT_OPEN = 200;
        public const int P_STATUS_RIGHT = 201;
        public const int P_NOTIFY_TYPE = 202;
        public const int P_NOTIFY_ICON = 203;
        public const int P_NOTIFY_CLOSABLE = 204;
        public const int P_NOTIFY_AUTOCLOSE = 205;
        public const int P_TRAY_ICON = 206;
        public const int P_TRAY_TIP = 207;
        public const int P_TRAY_MENU = 208;
        public const int P_TRAY_VISIBLE = 209;
        public const int P_TOOL_ICON_SIZE = 210;
        public const int P_TOOL_SHOWTEXT = 211;
        public const int P_TOOL_ORIENT = 212;
        public const int P_TOOL_SPACING = 213;
        public const int P_SHAPE_TYPE = 214;
        public const int P_SHAPE_FILL = 215;
        public const int P_SHAPE_STROKE = 216;
        public const int P_SHAPE_STROKE_W = 217;
        public const int P_SHAPE_PATH = 218;
        public const int P_SHAPE_LINE_DIR = 219;
        public const int P_SHAPE_OPACITY = 220;
        public const int P_MEDIA_FILE = 221;
        public const int P_MEDIA_AUTOPLAY = 222;
        public const int P_MEDIA_LOOP = 223;
        public const int P_MEDIA_MUTE = 224;
        public const int P_MEDIA_VOLUME = 225;
        public const int P_MEDIA_CONTROLS = 226;
        public const int P_MEDIA_FRAMEMODE = 227;
        public const int P_MEDIA_STRETCH = 228;
        public const int P_MEDIA_TIME = 229;
        public const int P_MEDIA_FRAME = 230;
        public const int P_MEDIA_DURATION = 231;
        public const int P_MEDIA_FRAMES = 232;
        public const int P_MEDIA_TRANSPARENT = 233;
        public const int P_WEB_URL = 234;
        public const int P_WEB_DEVTOOLS = 235;
        public const int P_WEB_USERDATA = 236;
        public const int P_WEB_CAPTURE = 237;
        public const int P_WEB_FILTER = 238;
        public const int P_WEB_REDIRECT = 239;
        public const int P_DRAW_PEN = 244;
        public const int P_DRAW_WIDTH = 245;
        public const int P_DRAW_MODE = 246;
        public const int P_DRAW_READONLY = 247;
        public const int P_CHART_TYPE = 248;
        public const int P_CHART_DATA = 249;
        public const int P_CHART_TITLE = 250;
        public const int P_CHART_LEGEND = 251;
        public const int P_CHART_VALUES = 252;
        public const int P_CHART_GRID = 253;
        public const int P_CHART_COLOR1 = 254;
        public const int P_CHART_COLOR2 = 255;
        public const int P_CHART_COLOR3 = 256;
        public const int P_ANIM_TARGET = 257;
        public const int P_ANIM_PROP = 258;
        public const int P_ANIM_FROM = 259;
        public const int P_ANIM_TO = 260;
        public const int P_ANIM_DURATION = 261;
        public const int P_ANIM_DELAY = 262;
        public const int P_ANIM_EASING = 263;
        public const int P_ANIM_LOOP = 264;
        public const int P_ANIM_AUTOREVERSE = 265;
        public const int P_ANIM_AUTOSTART = 266;
        public const int P_TRANS_TARGET = 267;
        public const int P_TRANS_ROTATE = 268;
        public const int P_TRANS_SCALEX = 269;
        public const int P_TRANS_SCALEY = 270;
        public const int P_TRANS_TRANSLATEX = 271;
        public const int P_TRANS_TRANSLATEY = 272;
        public const int P_TRANS_SKEWX = 273;
        public const int P_TRANS_SKEWY = 274;
        public const int P_TRANS_ORIGINX = 275;
        public const int P_TRANS_ORIGINY = 276;
        public const int P_TRANS_AUTOAPPLY = 277;
        public const int P_FLASH_URL = 278;
        public const int P_FLASH_ENGINE = 279;
        public const int P_FLASH_AUTOPLAY = 280;
        public const int P_FLASH_LOOP = 281;
        public const int P_FLASH_SCALE = 282;
        public const int P_FLASH_CONTROLS = 283;
        public const int P_FLASH_MUTE = 284;
        public const int P_FLASH_FULLSCREEN = 285;
        public const int P_FLASH_RUFFLE_DIR = 286;
        public const int P_FLASH_VARS = 287;
        public const int P_FLASH_REDIRECT = 288;
        public const int P_FLASH_MENU = 289;
        public const int P_FLASH_MOVIE_DATA = 290;
        public const int P_FLASH_SCRIPT_ACCESS = 291;
        public const int P_FLASH_SW_REMOTE = 292;
        public const int P_FLASH_EMBED_MOVIE = 293;
        public const int P_FLASH_DEVICE_FONT = 294;
        public const int P_FLASH_BASE = 295;
        public const int P_FLASH_SALIGN = 296;
        public const int P_FLASH_WMODE = 297;
        public const int P_FLASH_ALIGN_MODE = 298;
        public const int P_FLASH_QUALITY = 299;
        public const int P_FLASH_CURRENT_FRAME = 300;
        public const int P_FLASH_PLAYING = 301;
        public const int P_FLASH_TAB_ORDER = 302;
        public const int P_FLASH_BGCOLOR = 303;
        public const int P_SOLID_TOPLINE = 304;
        public const int P_WEB_INTERCEPT = 240;
        public const int P_WEB_INJECT = 241;
        public const int P_WIN_TRANSPARENT = 242;
        public const int P_WEB_RADIUS = 243;
        public const int P_WEB_WS_CAPTURE = 311;
        public const int P_WEB_WS_RULES = 312;

        public const int EF_NONE = 0;
        public const int EF_SHADOW = 1;
        public const int EF_GLOW = 2;
        public const int EF_BLUR = 3;
    }

    internal static class Text
    {
        private static readonly Encoding Gbk = Encoding.GetEncoding(936);
        private static readonly Encoding Utf8 = new UTF8Encoding(false);
        internal static bool Utf8Mode;

        public static string FromBytes(byte[] bytes)
        {
            if (bytes == null || bytes.Length == 0)
                return string.Empty;
            int n = Array.IndexOf(bytes, (byte)0);
            if (n < 0)
                n = bytes.Length;
            if (n == 0)
                return string.Empty;
            return (Utf8Mode ? Utf8 : Gbk).GetString(bytes, 0, n);
        }

        public static string FromUtf8(IntPtr p)
        {
            if (p == IntPtr.Zero)
                return string.Empty;
            int n = 0;
            while (Marshal.ReadByte(p, n) != 0)
                n++;
            if (n == 0)
                return string.Empty;
            byte[] b = new byte[n];
            Marshal.Copy(p, b, 0, n);
            return Encoding.UTF8.GetString(b);
        }
    }
}
