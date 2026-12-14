using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Ink;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Media.Animation;
using System.Windows.Media.Effects;
using System.Windows.Media.Imaging;
using System.Windows.Shell;
using System.Windows.Threading;

namespace ELanguageWPF
{
    internal static class Ui
    {
        private sealed class MenuEntry
        {
            public string Text;
            public int Indent;
            public bool Checked;
            public bool Enabled = true;
            public bool IsSeparator;
            public string IconPath;
            public readonly List<MenuEntry> Children = new List<MenuEntry>();
        }

        internal sealed class Comp
        {
            public int Id;
            public int OwnerId;
            public int Kind;
            public IntPtr Hwnd;
            public UnitBlob Prop;
            public RECT Rect;
            public bool Visible = true;
            public double Scale = 1.0;
            public double Margin;
            public double OriginX;
            public double OriginY;
            public bool HasHostClient;
            public int Seq;

            // 布局排版结果（原生像素 / 屏幕坐标）
            public int LayoutParent;
            public int ScrollParent;
            public int ExpandParent;
            public int PopupParent;
            public int TabParent;
            public int ParentId;
            public double ScrollOffset;
            public double ScrollMax;
            public double ScrollViewX, ScrollViewY, ScrollViewW, ScrollViewH;
            public Border ScrollTrack;
            public Border ScrollThumb;
            public bool ScrollDragging;
            public double ScrollDragStartY;
            public double ScrollDragStartOffset;
            public bool HasArranged;
            public double AX, AY, AW, AH;
            public readonly List<Border> CaptionBorders = new List<Border>();
            public readonly List<TextBlock> CaptionGlyphs = new List<TextBlock>();
            public TextBlock MaxGlyph;
            public RadioButton RadioControl;
            public RichTextBox RichBox;
            public Border RichFrame;
            public TextBlock RichHint;
            public TextBox EditBox;
            public PasswordBox PwdBox;
            public DatePicker DateBox;
            public Calendar CalendarBox;
            public Action OpenPalette;
            public FrameworkElement PalettePanel;
            public Border PaletteBackdrop;
            public Border CompactFill;
            public TextBlock CompactHex;
            public string RichRtf;
            public bool SuppressRichChanged;
            public RotateTransform SpinRotate;
            public ScaleTransform SpinPulse;
            public ListBox ListBox;
            public ListView ViewList;
            public ContextMenu ContextMenu;
            public Comp ContextTarget;
            public int ContextTargetHandle;
            public bool SuppressListEvent;
            public string[] VirtualRows;
            public int VirtualStructure;
            public int TableFilterCol = -1;
            public int TableFilterMode;
            public string TableFilterKey = "";

            public Window Win;
            public Border Skin;
            public Border Backdrop;
            public Border Tint;
            public System.Windows.Shapes.Path FrostRing;
            public System.Windows.Shapes.Path FrostTint;
            public Grid FrostFrame;
            public Border[] FrostEdges;
            public Grid FrostTintFrame;
            public Border[] FrostTintEdges;
            // 磨砂快照：整窗模式是整块客户区；实体区域/仅边框模式是拼好的四条边+圆角小块。
            public BlurPatch BlurSnapshot;
            public DispatcherTimer BlendTimer;
            public DispatcherTimer BackdropTimer;
            public int LastFadeTick;
            public Border Glow;
            // 窗口投影/外发光：CPU 生成的“外部阴影图”缓存
            public Brush EffectBrush;
            public string EffectKey;
            public DispatcherTimer EffectTimer;
            // 取色面板的“后台截图”缓存：面板打开前预抓，点击时不再现场截图
            public BitmapSource PaletteSnapshot;
            public DispatcherTimer PaletteSnapshotTimer;
            public Grid Root;
            public Canvas Canvas;
            public Grid TitleBar;
            public Border TitleBarBg;
            public Border SolidTopLine;
            public Grid TitleMenuHost;
            public bool InTitle;
            public TextBlock TitleText;
            public StackPanel CaptionPanel;
            public FrameworkElement Element;
            public bool CloseRequested;

            // E01 媒体播放器
            public Image MediaImage;
            public Slider MediaSlider;
            public TextBlock MediaTimeText;
            public TextBlock MediaFrameText;
            public Button MediaPlayButton;
            public TextBlock MediaPlayGlyph;
            public System.Diagnostics.Process MediaProcess;
            public System.Threading.Thread MediaThread;
            public System.Windows.Media.MediaPlayer MediaAudio;
            public WriteableBitmap MediaBitmap;
            public string MediaFile;
            public double MediaFps;
            public int MediaDurationMs;
            public int MediaTotalFrames;
            public int MediaFrameIndex;
            public int MediaWidth;
            public int MediaHeight;
            public int MediaGeneration;
            public bool MediaPlaying;
            public bool MediaPaused;
            public bool MediaSuppressSlider;

            // E04 网页浏览
            public Microsoft.Web.WebView2.Wpf.WebView2CompositionControl WebView;
            public System.Collections.Generic.List<string> WebLog;
            public bool WebReady;
            public bool WebIntercept;
            public string WebFilter;
            public string WebRedirect;
            public string WebWsRules;
            public bool WebWsInstalled;
            public System.Collections.Generic.List<object> WebReceivers;
            public bool WebInitStarted;     // 已经触发初始化（Source 或 Ensure）
            public bool WebInitSeen;        // 初始化回调已到达（成功或失败）
            public string WebUrlPending;    // 初始化期间记下的目标地址
            public System.Threading.Tasks.Task WebFetchTask; // Fetch.enable/disable 进行中的任务
            public int WebRgnW;             // 已应用的裁剪区域尺寸（物理像素），用于去抖
            public int WebRgnH;
            public int WebRgnR;

            // E03 绘图板
            public InkCanvas DrawInk;
            public Border DrawRoot;
            public Canvas DrawOverlay;
            public List<List<Stroke>> DrawUndoStack;
            public ChartView ChartView;
            public Border ChartRoot;

            // E06 动画
            public System.Windows.Media.Animation.Storyboard AnimStoryboard;
            public DependencyObject AnimTargetObj;
            public bool AnimPlaying;

            // E08 Flash 浏览器（独立于 WPF网页）
            public Microsoft.Web.WebView2.Wpf.WebView2 FlashWeb;
            public System.Windows.Controls.WebBrowser FlashIe;
            public System.Windows.Forms.Integration.WindowsFormsHost FlashAxHost;
            public FlashAx FlashAx;
            public Border FlashRoot;
            public bool FlashIsIe;
            public bool FlashInitStarted;
            public bool FlashInitSeen;
            public bool FlashLoadRaised;
            public string FlashPendingUrl;
            public string FlashRuffleDirResolved;
            public string FlashIeHtmlPath;
            public Dictionary<string, byte[]> FlashReplace;
            public Dictionary<string, byte[]> FlashReadCache;
            public List<KeyValuePair<string, string>> FlashRedirectRules;
            public List<List<Stroke>> DrawRedoStack;
            public List<Stroke> DrawLastSnapshot;
            public bool DrawRestoring;
        }

        // 磨砂快照的一小块（物理像素）。仅边框/实体区域模式只需要模糊四条边，
        // 不再对整窗抓屏，CPU/内存开销随磨砂面积而不是窗口面积增长。
        internal sealed class BlurPatch
        {
            public int W;
            public int H;
            public int Stride;
            public byte[] Pixels;

            public bool SameLayout(BlurPatch other)
            {
                return other != null && W == other.W && H == other.H &&
                       Stride == other.Stride && Pixels != null &&
                       Pixels.Length == other.Pixels.Length;
            }
        }

        private static readonly Dictionary<int, Comp> s_comps = new Dictionary<int, Comp>();

        internal static Comp FindById(int id)
        {
            Comp c;
            return s_comps.TryGetValue(id, out c) ? c : null;
        }

        internal static Comp FindByHwnd(IntPtr hwnd)
        {
            if (hwnd == IntPtr.Zero) return null;
            foreach (Comp c in s_comps.Values)
            {
                if (c.Hwnd == hwnd) return c;
            }
            return null;
        }
        private static readonly List<Comp> s_orphans = new List<Comp>();
        private static Action<int, int, int, string> s_raise;
        private static int s_lastBackdropTick;
        private static int s_seq;

        private static readonly FontFamily UiFont = new FontFamily("Microsoft YaHei");

        public static void Initialize(Action<int, int, int, string> raise)
        {
            s_raise = raise;
        }

        public static void Handle(BridgeCommand cmd)
        {
            try
            {
                switch (cmd.Type)
                {
                    case Const.BC_CREATE:  Create(cmd); break;
                    case Const.BC_SET:     Set(cmd); break;
                    case Const.BC_GEOM:    Geom(cmd); break;
                    case Const.BC_VIS:     Vis(cmd); break;
                    case Const.BC_DESTROY: Destroy(cmd.BridgeId); break;
                    case Const.BC_ATTACH:  Attach(cmd.BridgeId, cmd.OwnerBridge); break;
                    case Const.BC_ACTIVATE: Activate(cmd.BridgeId); break;
                }
            }
            catch (Exception ex)
            {
                Bridge.Log("Handle type=" + cmd.Type + " id=" + cmd.BridgeId + ": " + ex);
            }
        }

        // ------------------------------------------------------------------
        // 创建

        private static void Create(BridgeCommand cmd)
        {
            Comp c = new Comp();
            c.Id = cmd.BridgeId;
            c.Seq = ++s_seq;
            c.OwnerId = cmd.OwnerBridge;
            c.Kind = cmd.Kind;
            c.Hwnd = cmd.Hwnd;
            c.Prop = cmd.Prop;
            c.Rect = cmd.Rect;
            c.Visible = cmd.IntValue != 0;
            c.Scale = c.Prop.DpiScale != 0 ? GetScale(c.Hwnd) : 1.0;
            c.OriginX = c.Rect.Left;
            c.OriginY = c.Rect.Top;
            Bridge.Log("dpi id=" + c.Id + " host=" + Bridge.HostAwareness +
                       " window=" + NativeMethods.GetDpiForWindow(c.Hwnd) + " scale=" + c.Scale);

            s_comps[c.Id] = c;
            Bridge.Log("create id=" + c.Id + " kind=" + c.Kind + " owner=" + c.OwnerId);

            if (c.Kind == Const.K_WINDOW)
                CreateWindow(c);
            else
                CreateChild(c);

            if (c.OwnerId != 0 && c.Kind != Const.K_WINDOW)
                Attach(c.Id, c.OwnerId);
            else if (c.Kind != Const.K_WINDOW)
                s_orphans.Add(c);

            if (c.Kind == Const.K_WINDOW)
                RelayoutWindow(c.Id);
            else
                RelayoutOwner(c);

            if (c.Kind == Const.K_MENU)
                ApplyContextMenu(c);

            Raise(c.Id, Const.EV_READY, 0, null);
        }

        private static void CreateWindow(Comp c)
        {
            Window w = new Window();
            w.WindowStyle = WindowStyle.None;
            w.AllowsTransparency = c.Prop.WinTransparent != 0;
            w.Background = c.Prop.WinTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(ColorOf(c.Prop.Bg));
            w.ShowInTaskbar = c.Prop.HideHost != 0;
            w.ResizeMode = c.Prop.BtnMax != 0 ? ResizeMode.CanResize : ResizeMode.NoResize;
            if (!w.AllowsTransparency)
            {
                // 不透明窗口 + WindowStyle=None 时，Windows 仍会加一圈非客户区边框，
                // 高 DPI 下表现为窗口顶部/四周露出原生白边或宿主窗口。
                // WindowChrome 把非客户区收进客户区，彻底去掉这圈穿帮。
                WindowChrome chrome = new WindowChrome();
                chrome.CaptionHeight = 0;
                // 无特效时不保留 WindowChrome 的 6px 透明/白色调整边框，
                // 否则四角会在圆角区域里露出一圈白角。
                chrome.ResizeBorderThickness = new Thickness(c.Prop.Effect == 0 ? 0 : 6);
                chrome.GlassFrameThickness = new Thickness(0);
                chrome.CornerRadius = new CornerRadius(0);
                chrome.UseAeroCaptionButtons = false;
                WindowChrome.SetWindowChrome(w, chrome);
            }
            w.WindowStartupLocation = WindowStartupLocation.Manual;
            w.UseLayoutRounding = true;
            w.SnapsToDevicePixels = true;
            // 不能从 0 做透明度动画：WPF 会把窗口变成 layered，
            // WebView2 的 CoreWebView2Controller 会报“无效的窗口句柄”。
            w.Opacity = 1;
            if (Environment.GetEnvironmentVariable("ELWP_TOPMOST") == "1")
                w.Topmost = true;
            c.Win = w;

            Grid root = new Grid();
            w.Content = root;
            c.Root = root;

            Border glow = new Border();
            glow.Visibility = Visibility.Collapsed;
            glow.IsHitTestVisible = false;
            c.Glow = glow;
            root.Children.Add(glow);

            Border backdrop = new Border();
            backdrop.IsHitTestVisible = false;
            c.Backdrop = backdrop;
            root.Children.Add(backdrop);

            Border tint = new Border();
            tint.IsHitTestVisible = false;
            tint.Visibility = Visibility.Collapsed;
            c.Tint = tint;
            root.Children.Add(tint);

            System.Windows.Shapes.Path frostRing = new System.Windows.Shapes.Path();
            frostRing.IsHitTestVisible = false;
            frostRing.Visibility = Visibility.Collapsed;
            c.FrostRing = frostRing;
            root.Children.Add(frostRing);

            System.Windows.Shapes.Path frostTint = new System.Windows.Shapes.Path();
            frostTint.IsHitTestVisible = false;
            frostTint.Visibility = Visibility.Collapsed;
            c.FrostTint = frostTint;
            root.Children.Add(frostTint);

            Grid frostFrame = new Grid();
            frostFrame.IsHitTestVisible = false;
            frostFrame.Visibility = Visibility.Collapsed;
            c.FrostFrame = frostFrame;
            c.FrostEdges = new Border[4];
            for (int i = 0; i < 3; i++)
            {
                frostFrame.ColumnDefinitions.Add(new ColumnDefinition());
                frostFrame.RowDefinitions.Add(new RowDefinition());
            }
            for (int i = 0; i < 4; i++)
            {
                Border edge = new Border();
                edge.Background = Brushes.Transparent;
                c.FrostEdges[i] = edge;
                frostFrame.Children.Add(edge);
            }
            Grid.SetRow(c.FrostEdges[0], 0); Grid.SetColumnSpan(c.FrostEdges[0], 3); // top
            Grid.SetRow(c.FrostEdges[1], 1); Grid.SetColumn(c.FrostEdges[1], 0);     // left
            Grid.SetRow(c.FrostEdges[2], 1); Grid.SetColumn(c.FrostEdges[2], 2);     // right
            Grid.SetRow(c.FrostEdges[3], 2); Grid.SetColumnSpan(c.FrostEdges[3], 3); // bottom
            root.Children.Add(frostFrame);

            Grid frostTintFrame = new Grid();
            frostTintFrame.IsHitTestVisible = false;
            frostTintFrame.Visibility = Visibility.Collapsed;
            c.FrostTintFrame = frostTintFrame;
            c.FrostTintEdges = new Border[4];
            for (int i = 0; i < 3; i++)
            {
                frostTintFrame.ColumnDefinitions.Add(new ColumnDefinition());
                frostTintFrame.RowDefinitions.Add(new RowDefinition());
            }
            for (int i = 0; i < 4; i++)
            {
                Border edge = new Border();
                edge.Background = Brushes.Transparent;
                c.FrostTintEdges[i] = edge;
                frostTintFrame.Children.Add(edge);
            }
            Grid.SetRow(c.FrostTintEdges[0], 0); Grid.SetColumnSpan(c.FrostTintEdges[0], 3);
            Grid.SetRow(c.FrostTintEdges[1], 1); Grid.SetColumn(c.FrostTintEdges[1], 0);
            Grid.SetRow(c.FrostTintEdges[2], 1); Grid.SetColumn(c.FrostTintEdges[2], 2);
            Grid.SetRow(c.FrostTintEdges[3], 2); Grid.SetColumnSpan(c.FrostTintEdges[3], 3);
            root.Children.Add(frostTintFrame);

            Border skin = new Border();
            skin.Background = Brushes.Transparent;
            skin.BorderThickness = new Thickness(0);
            c.Skin = skin;
            root.Children.Add(skin);

            Grid content = new Grid();
            skin.Child = content;

            Canvas canvas = new Canvas();
            canvas.ClipToBounds = true;
            c.Canvas = canvas;
            content.Children.Add(canvas);

            // 实体区域模式下，标题栏底部的分隔线改由这条「实体区域顶线」承担：
            // 它画在内容区最上方，不跨标题栏；普通模式仍用标题栏自带的分隔线。
            Border solidLine = new Border();
            solidLine.Height = U(c, 1);
            solidLine.VerticalAlignment = VerticalAlignment.Top;
            solidLine.HorizontalAlignment = HorizontalAlignment.Stretch;
            solidLine.IsHitTestVisible = false;
            solidLine.Background = new SolidColorBrush(Color.FromRgb(232, 232, 232));
            solidLine.Visibility = Visibility.Collapsed;
            c.SolidTopLine = solidLine;
            content.Children.Add(solidLine);

            BuildTitleBar(c);
            content.Children.Add(c.TitleBar);

            w.PreviewMouseWheel += delegate(object s, MouseWheelEventArgs e) { HandleWindowWheel(c, e); };
            w.Activated += delegate { ApplyChromeState(c); };
            w.Deactivated += delegate { ApplyChromeState(c); };
            w.StateChanged += delegate { ApplyChromeState(c); };

            w.Closing += delegate(object s, System.ComponentModel.CancelEventArgs e)
            {
                Bridge.Log("closing id=" + c.Id + " requested=" + c.CloseRequested);
                if (c.CloseRequested)
                    return;
                e.Cancel = true;
                Raise(c.Id, Const.EV_CLOSE, 0, null);
            };

            ApplyWindowStyle(c);
            ApplyEffect(c);
            ApplyWindowGeometry(c);

            // 隐藏宿主时不要设置 Owner：否则宿主一隐藏，owned WPF 窗口也会被系统隐藏。
            if (c.Prop.HideHost == 0)
            {
                try
                {
                    IntPtr hostRoot = NativeMethods.GetAncestor(c.Hwnd, NativeMethods.GA_ROOT);
                    if (hostRoot != IntPtr.Zero)
                        new WindowInteropHelper(w).Owner = hostRoot;
                }
                catch (Exception ex)
                {
                    Bridge.Log("set owner: " + ex.Message);
                }
            }

            w.SourceInitialized += delegate { ApplyOpaqueWindowRegion(c); };
            w.SizeChanged += delegate { ApplyOpaqueWindowRegion(c); };
            w.ContentRendered += delegate
            {
                ApplyOpaqueWindowRegion(c);
                w.Dispatcher.BeginInvoke(new Action(delegate { ApplyOpaqueWindowRegion(c); }),
                                         DispatcherPriority.Loaded);
            };
            w.Show();
            if (c.Prop.HideHost != 0)
            {
                try
                {
                    IntPtr hostRoot = NativeMethods.GetAncestor(c.Hwnd, 2 /* GA_ROOT */);
                    if (hostRoot != IntPtr.Zero)
                        NativeMethods.ShowWindow(hostRoot, 0 /* SW_HIDE */);
                }
                catch { }
            }
            ScheduleWindowEffect(c);
            SchedulePaletteSnapshot(c);
            try { w.Activate(); }
            catch { }
            ApplyAero(c);
            w.Dispatcher.BeginInvoke(new Action(delegate { RefreshBackdrop(c); }),
                                     DispatcherPriority.Loaded);
            w.LocationChanged += delegate
            {
                // 拖动期间不抓屏，等停下后再刷新一次磨砂背景。
                RestartBackdropTimer(c);
            };
            w.SizeChanged += delegate
            {
                ApplyFrostGeometry(c);
                ApplyTitleClip(c);
                ScheduleWindowEffect(c);
                SchedulePaletteSnapshot(c);
                RestartBackdropTimer(c);
            };
            w.DpiChanged += delegate
            {
                RecomputeScale(c);
                ApplyWindowGeometry(c);
                ApplyFrostGeometry(c);
            };

            c.BackdropTimer = new DispatcherTimer();
            c.BackdropTimer.Interval = TimeSpan.FromMilliseconds(240);
            c.BackdropTimer.Tick += delegate
            {
                c.BackdropTimer.Stop();
                RefreshBackdrop(c);
            };
            Bridge.Log("shown id=" + c.Id + " rect=" + c.Rect.Left + "," + c.Rect.Top + "," +
                       (c.Rect.Right - c.Rect.Left) + "x" + (c.Rect.Bottom - c.Rect.Top));

            w.Opacity = 1;

            // 后创建的窗口收编之前创建、中心点落在窗口内的子组件
            AdoptOrphans(c);
        }

        private static void BuildTitleBar(Comp c)
        {
            Grid bar = new Grid();
            bar.Height = U(c, 36);
            bar.Margin = new Thickness(U(c, 1), U(c, 1), U(c, 1), 0);
            bar.VerticalAlignment = VerticalAlignment.Top;
            bar.Background = Brushes.Transparent;
            bar.Visibility = c.Prop.Borderless != 0 ? Visibility.Collapsed : Visibility.Visible;
            c.TitleBar = bar;
            c.CaptionBorders.Clear();
            c.CaptionGlyphs.Clear();
            c.MaxGlyph = null;

            Border chrome = new Border();
            chrome.IsHitTestVisible = false;
            chrome.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)),
                                                   U(c, Math.Max(0, c.Prop.Radius)), 0, 0);
            chrome.Background = new SolidColorBrush(Color.FromArgb(72, 255, 255, 255));
            c.TitleBarBg = chrome;
            Grid.SetColumnSpan(chrome, 3);
            bar.Children.Add(chrome);

            ColumnDefinition col0 = new ColumnDefinition();
            ColumnDefinition col1 = new ColumnDefinition();
            ColumnDefinition col2 = new ColumnDefinition();
            col0.Width = GridLength.Auto;
            col1.Width = new GridLength(1, GridUnitType.Star);
            col2.Width = GridLength.Auto;
            bar.ColumnDefinitions.Add(col0);
            bar.ColumnDefinitions.Add(col1);
            bar.ColumnDefinitions.Add(col2);

            StackPanel titleGroup = new StackPanel();
            titleGroup.Orientation = Orientation.Horizontal;
            titleGroup.VerticalAlignment = VerticalAlignment.Center;
            titleGroup.Margin = new Thickness(U(c, Math.Max(14, c.Prop.Radius)), 0, U(c, 8), 0);

            ImageSource iconSource = LoadWindowIcon(c);
            if (iconSource != null)
            {
                Image icon = new Image();
                icon.Source = iconSource;
                icon.Width = U(c, 16);
                icon.Height = U(c, 16);
                icon.Stretch = Stretch.Uniform;
                icon.VerticalAlignment = VerticalAlignment.Center;
                icon.Margin = new Thickness(0, 0, U(c, 8), 0);
                icon.IsHitTestVisible = false;
                titleGroup.Children.Add(icon);
            }

            TextBlock title = new TextBlock();
            title.FontFamily = UiFont;
            title.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            ApplyTextFont(c, title, U(c, Math.Max(6, c.Prop.FontSize)));
            title.FontWeight = FontWeights.SemiBold;
            title.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            title.VerticalAlignment = VerticalAlignment.Center;
            title.TextTrimming = TextTrimming.CharacterEllipsis;
            title.Text = Text.FromBytes(c.Prop.Title);
            titleGroup.Children.Add(title);
            Grid.SetColumn(titleGroup, 0);
            bar.Children.Add(titleGroup);
            c.TitleText = title;

            Grid menuHost = new Grid();
            menuHost.VerticalAlignment = VerticalAlignment.Center;
            menuHost.HorizontalAlignment = HorizontalAlignment.Stretch;
            Grid.SetColumn(menuHost, 1);
            bar.Children.Add(menuHost);
            c.TitleMenuHost = menuHost;

            StackPanel caption = new StackPanel();
            caption.Orientation = Orientation.Horizontal;
            caption.VerticalAlignment = VerticalAlignment.Stretch;
            caption.HorizontalAlignment = HorizontalAlignment.Right;
            // 控制按钮保持贴右，不再把整组按钮往里挪；
            // 大圆角时由标题栏 Clip 裁掉按钮最右侧约 1/3 的宽度。
            caption.Margin = new Thickness(0);
            Grid.SetColumn(caption, 2);
            bar.Children.Add(caption);
            c.CaptionPanel = caption;

            if (c.Prop.BtnMin != 0)
            {
                caption.Children.Add(CreateCaptionButton(c, "\uE921", false, delegate
                {
                    c.Win.WindowState = WindowState.Minimized;
                }));
            }
            if (c.Prop.BtnMax != 0)
            {
                Border b = CreateCaptionButton(c, "\uE922", false, delegate
                {
                    c.Win.WindowState = (c.Win.WindowState == WindowState.Maximized)
                        ? WindowState.Normal : WindowState.Maximized;
                });
                c.MaxGlyph = (TextBlock)b.Child;
                caption.Children.Add(b);
            }
            if (c.Prop.BtnClose != 0)
            {
                caption.Children.Add(CreateCaptionButton(c, "\uE8BB", true, delegate
                {
                    Raise(c.Id, Const.EV_CLOSE, 0, null);
                }));
            }

            bar.MouseLeftButtonDown += delegate(object s, MouseButtonEventArgs e)
            {
                if (e.ChangedButton != MouseButton.Left)
                    return;
                if (e.ClickCount == 2 && c.Prop.BtnMax != 0)
                {
                    c.Win.WindowState = (c.Win.WindowState == WindowState.Maximized)
                        ? WindowState.Normal : WindowState.Maximized;
                    return;
                }
                if (c.Prop.Movable != 0)
                {
                    try { c.Win.DragMove(); }
                    catch { }
                }
            };

            ApplyChromeState(c);
            ApplyTitleClip(c);
        }

        private static void ApplyTitleClip(Comp c)
        {
            if (c == null || c.TitleBar == null)
                return;
            double w = c.TitleBar.ActualWidth;
            double h = c.TitleBar.ActualHeight;
            if (w <= 1 || h <= 1)
                return;

            double r = Math.Min(U(c, Math.Max(0, c.Prop.Radius)), Math.Min(w, h) / 2);
            if (r <= 0)
            {
                c.TitleBar.Clip = null;
                return;
            }

            StreamGeometry g = new StreamGeometry();
            using (StreamGeometryContext ctx = g.Open())
            {
                ctx.BeginFigure(new Point(0, r), true, true);
                ctx.ArcTo(new Point(r, 0), new Size(r, r), 0, false,
                          SweepDirection.Clockwise, false, false);
                ctx.LineTo(new Point(w - r, 0), true, false);
                ctx.ArcTo(new Point(w, r), new Size(r, r), 0, false,
                          SweepDirection.Clockwise, false, false);
                ctx.LineTo(new Point(w, h), true, false);
                ctx.LineTo(new Point(0, h), true, false);
            }
            g.Freeze();
            c.TitleBar.Clip = g;
        }

        private static Border CreateCaptionButton(Comp c, string glyph, bool close, Action click)
        {
            Border b = new Border();
            b.Width = U(c, 46);
            b.Height = U(c, 32);
            b.Background = Brushes.Transparent;
            b.Cursor = Cursors.Hand;
            b.VerticalAlignment = VerticalAlignment.Top;

            TextBlock t = new TextBlock();
            t.Text = glyph;
            t.FontFamily = new FontFamily("Segoe MDL2 Assets");
            t.FontSize = U(c, 10);
            t.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            t.HorizontalAlignment = HorizontalAlignment.Center;
            t.VerticalAlignment = VerticalAlignment.Center;
            t.IsHitTestVisible = false;
            b.Child = t;

            b.MouseLeftButtonDown += delegate(object s, MouseButtonEventArgs e) { e.Handled = true; };
            b.MouseEnter += delegate
            {
                b.Background = new SolidColorBrush(close
                    ? Color.FromRgb(232, 17, 35)
                    : Color.FromRgb(229, 229, 229));
                if (close)
                    t.Foreground = Brushes.White;
            };
            b.MouseLeave += delegate
            {
                b.Background = Brushes.Transparent;
                ApplyChromeState(c);
            };
            b.MouseLeftButtonUp += delegate { click(); };

            c.CaptionBorders.Add(b);
            c.CaptionGlyphs.Add(t);
            return b;
        }

        private static void ApplyChromeState(Comp c)
        {
            if (c == null || c.Win == null || c.TitleBar == null)
                return;

            bool active = c.Win.IsActive;
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = active ? ColorOf(c.Prop.Fg) : Color.FromRgb(128, 128, 128);
            if (c.TitleBarBg != null)
            {
                // 仅边框磨砂时标题栏必须透明，让下面的模糊背景/控制栏区域显示出来。
                c.TitleBarBg.Visibility = IsBorderFrost(c) ? Visibility.Collapsed : Visibility.Visible;
                c.TitleBarBg.Background = new SolidColorBrush(active
                    ? Color.FromArgb(72, 255, 255, 255)
                    : Color.FromArgb(36, 255, 255, 255));
            }
            if (c.TitleText != null)
                c.TitleText.Foreground = new SolidColorBrush(fg);
            foreach (TextBlock g in c.CaptionGlyphs)
                g.Foreground = new SolidColorBrush(fg);

            if (c.MaxGlyph != null)
                c.MaxGlyph.Text = (c.Win.WindowState == WindowState.Maximized) ? "\uE923" : "\uE922";
        }

        private static void CreateChild(Comp c)
        {
            c.Element = BuildChildElement(c);
            c.Element.Visibility = c.Visible ? Visibility.Visible : Visibility.Collapsed;
            ApplyChildGeometry(c);
        }

        private static FrameworkElement BuildChildElement(Comp c)
        {
            FrameworkElement el;
            switch (c.Kind)
            {
                case Const.K_PANEL:  el = WithEffect(BuildPanel(c), c); break;
                case Const.K_BUTTON: el = WithEffect(BuildButton(c), c); break;
                case Const.K_MENU:   el = WithEffect(BuildMenu(c), c); break;
                case Const.K_GRID:
                case Const.K_STACK:
                case Const.K_DOCK:
                case Const.K_WRAP:
                case Const.K_CANVAS: el = WithEffect(BuildLayout(c), c); break;
                case Const.K_BORDER: el = WithEffect(BuildLayout(c), c); break;
                case Const.K_SCROLL: el = WithEffect(BuildLayout(c), c); break;
                case Const.K_GROUP:  el = WithEffect(BuildGroup(c), c); break;
                case Const.K_TABS:   el = WithEffect(BuildTabs(c), c); break;
                case Const.K_EXPAND: el = WithEffect(BuildExpand(c), c); break;
                case Const.K_SPLIT:  el = WithEffect(BuildSplit(c), c); break;
                case Const.K_POPUP:  el = WithEffect(BuildPopup(c), c); break;
                case Const.K_LABEL:  el = WithEffect(BuildLabel(c), c); break;
                case Const.K_EDIT:   el = WithEffect(BuildEdit(c), c); break;
                case Const.K_PASSWORD: el = WithEffect(BuildPassword(c), c); break;
                case Const.K_RICHTEXT: el = WithEffect(BuildRichText(c), c); break;
                case Const.K_CHECK:  el = WithEffect(BuildCheck(c), c); break;
                case Const.K_RADIO:  el = WithEffect(BuildRadio(c), c); break;
                case Const.K_TOGGLE: el = WithEffect(BuildToggle(c), c); break;
                case Const.K_COMBO:  el = WithEffect(BuildCombo(c), c); break;
                case Const.K_NUMBER: el = WithEffect(BuildNumber(c), c); break;
                case Const.K_SLIDER: el = WithEffect(BuildSlider(c), c); break;
                case Const.K_PROGRESS: el = WithEffect(BuildProgress(c), c); break;
                case Const.K_IMAGE: el = WithEffect(BuildImage(c), c); break;
                case Const.K_LINK: el = WithEffect(BuildLink(c), c); break;
                case Const.K_TIP: el = WithEffect(BuildTip(c), c); break;
                case Const.K_SEPARATOR: el = WithEffect(BuildSeparator(c), c); break;
                case Const.K_DATE: el = WithEffect(BuildDate(c), c); break;
                case Const.K_CALENDAR: el = WithEffect(BuildCalendar(c), c); break;
                case Const.K_COLORPICKER: el = WithEffect(BuildColorPicker(c), c); break;
                case Const.K_LOADING: el = WithEffect(BuildLoading(c), c); break;
                case Const.K_LISTBOX: el = WithEffect(BuildListBox(c), c); break;
                case Const.K_LISTVIEW: el = WithEffect(BuildListView(c), c); break;
                case Const.K_TABLE: el = WithEffect(BuildDataGrid(c), c); break;
                case Const.K_TREE: el = WithEffect(BuildTreeView(c), c); break;
                case Const.K_PAGER: el = WithEffect(BuildPager(c), c); break;
                case Const.K_STATUS: el = WithEffect(BuildStatusBar(c), c); break;
                case Const.K_NOTIFY: el = WithEffect(BuildNotify(c), c); break;
                case Const.K_TOOLBAR: el = WithEffect(BuildToolbar(c), c); break;
                case Const.K_SHAPE: el = WithEffect(BuildShape(c), c); break;
                case Const.K_MEDIA: el = Media.Build(c); break;
                case Const.K_WEB: el = Web.Build(c); break;
                case Const.K_DRAW: el = WithEffect(Draw.Build(c), c); break;
                case Const.K_CHART: el = WithEffect(Chart.Build(c), c); break;
                case Const.K_ANIM: el = Animation.Build(c); break;
                case Const.K_TRANS: el = Trans.Build(c); break;
                case Const.K_FLASH:
                case Const.K_FLASH_PLAYER: el = Flash.Build(c); break;
                default:             el = new Border(); break;
            }
            return WithFrost(el, c);
        }

        // 组件磨砂：把组件背后的窗口内容截取、模糊后垫在下面，组件背景改为半透明。
        // 标签有自己的一套（底图/无底图）实现，窗口用 DWM/Aero，不在这里重复处理。
        private static bool FrostOn(Comp c)
        {
            if (c.Kind == Const.K_WINDOW || c.Kind == Const.K_LABEL)
                return false;
            if (c.Kind == Const.K_PANEL || c.Kind == Const.K_BUTTON || c.Kind == Const.K_MENU)
                return c.Prop.MenuBlur != 0;
            return c.Prop.LabelFrost != 0;
        }

        private static FrameworkElement WithFrost(FrameworkElement el, Comp c)
        {
            if (el == null || !FrostOn(c))
                return el;

            Image snap = new Image();
            snap.Stretch = Stretch.Fill;
            snap.IsHitTestVisible = false;
            BlurEffect blur = new BlurEffect();
            blur.Radius = U(c, Math.Max(1, c.Prop.LabelFrostBlur));
            snap.Effect = blur;

            Grid host = new Grid();
            host.Children.Add(snap);
            host.Children.Add(el);

            MakeFrostGlass(el);
            bool pending = false;
            double lastX = double.NaN, lastY = double.NaN;
            Action capture = delegate
            {
                pending = false;
                CaptureFrost(host, snap);
            };
            host.Loaded += delegate { host.Dispatcher.BeginInvoke(capture, DispatcherPriority.Loaded); };
            host.SizeChanged += delegate { host.Dispatcher.BeginInvoke(capture, DispatcherPriority.Background); };
            // 布局容器重排只改 Canvas.Left/Top，不会触发 SizeChanged；这里检测位置变化后补一次截取。
            host.LayoutUpdated += delegate
            {
                try
                {
                    if (pending)
                        return;
                    Window w = Window.GetWindow(host);
                    if (w == null || w.Content == null)
                        return;
                    FrameworkElement content = w.Content as FrameworkElement;
                    if (content == null)
                        return;
                    Point p = host.TransformToAncestor(content).Transform(new Point(0, 0));
                    if (double.IsNaN(lastX) || Math.Abs(p.X - lastX) > 0.5 || Math.Abs(p.Y - lastY) > 0.5)
                    {
                        lastX = p.X;
                        lastY = p.Y;
                        pending = true;
                        host.Dispatcher.BeginInvoke(capture, DispatcherPriority.Background);
                    }
                }
                catch { }
            };
            return host;
        }

        private static Border FindBackdrop(DependencyObject root)
        {
            Border b = root as Border;
            if (b != null && b.Background != null)
                return b;
            int n = VisualTreeHelper.GetChildrenCount(root);
            for (int i = 0; i < n; i++)
            {
                Border found = FindBackdrop(VisualTreeHelper.GetChild(root, i));
                if (found != null)
                    return found;
            }
            return null;
        }

        private static void MakeFrostGlass(FrameworkElement el)
        {
            Border back = FindBackdrop(el);
            if (back == null)
                return;
            back.Effect = null;   // 菜单旧的整块 BlurEffect 会让边缘发虚，改用快照磨砂
            SolidColorBrush solid = back.Background as SolidColorBrush;
            if (solid != null)
            {
                Color col = solid.Color;
                byte alpha = col.A == 0 ? (byte)150 : (byte)Math.Min(210, Math.Max(120, (int)col.A));
                back.Background = new SolidColorBrush(Color.FromArgb(alpha, col.R, col.G, col.B));
            }
            else if (back.Background is ImageBrush)
            {
                // 有底图时整体淡化，让下面的模糊快照透出来
                back.Opacity = Math.Min(back.Opacity, 0.55);
            }
        }

        private static void CaptureFrost(FrameworkElement host, Image snap)
        {
            try
            {
                Window w = Window.GetWindow(host);
                if (w == null || w.Content == null)
                    return;
                FrameworkElement content = w.Content as FrameworkElement;
                if (content == null || content.ActualWidth < 1 || content.ActualHeight < 1)
                    return;
                if (host.ActualWidth < 1 || host.ActualHeight < 1)
                    return;

                Visibility old = host.Visibility;
                int pw = 0, ph = 0;
                RenderTargetBitmap rtb = null;
                try
                {
                    host.Visibility = Visibility.Hidden;
                    content.UpdateLayout();
                    pw = Math.Max(1, (int)Math.Ceiling(content.ActualWidth));
                    ph = Math.Max(1, (int)Math.Ceiling(content.ActualHeight));
                    rtb = new RenderTargetBitmap(pw, ph, 96, 96, PixelFormats.Pbgra32);
                    rtb.Render(content);
                }
                finally
                {
                    host.Visibility = old;
                }
                if (rtb == null)
                    return;

                GeneralTransform tr = host.TransformToAncestor(content);
                Point p = tr.Transform(new Point(0, 0));
                int x = Math.Max(0, (int)Math.Round(p.X));
                int y = Math.Max(0, (int)Math.Round(p.Y));
                int cw = Math.Min((int)Math.Round(host.ActualWidth), pw - x);
                int ch = Math.Min((int)Math.Round(host.ActualHeight), ph - y);
                if (cw > 0 && ch > 0)
                    snap.Source = new CroppedBitmap(rtb, new Int32Rect(x, y, cw, ch));
            }
            catch (Exception ex)
            {
                Bridge.Log("frost: " + ex.Message);
            }
        }

        private static FrameworkElement WithEffect(FrameworkElement el, Comp c)
        {
            if (el == null || c.Prop.Effect == 0)
                return el;
            int blur = Math.Max(0, c.Prop.EffectBlur);
            int depth = Math.Max(0, c.Prop.EffectDepth);
            double op = Math.Max(0, Math.Min(100, c.Prop.EffectOpacity)) / 100.0;
            if (c.Prop.Effect == Const.EF_BLUR)
            {
                BlurEffect be = new BlurEffect();
                be.Radius = U(c, Math.Max(1, blur));
                el.Effect = be;
            }
            else
            {
                DropShadowEffect se = new DropShadowEffect();
                se.Color = ColorOf(c.Prop.EffectColor);
                se.BlurRadius = U(c, Math.Max(1, blur));
                se.ShadowDepth = U(c, c.Prop.Effect == Const.EF_GLOW ? 0 : depth);
                se.Direction = c.Prop.EffectDir;
                se.Opacity = op;
                el.Effect = se;
            }
            return el;
        }

        private static FrameworkElement BuildPanel(Comp c)
        {
            Border b = new Border();
            ImageBrush image = LoadImageBrush(c);
            ApplyBackground(b, c,
                            image != null ? (Brush)image : new SolidColorBrush(ColorOf(c.Prop.Bg)),
                            ColorOf(c.Prop.Border), true,
                            U(c, Math.Max(0, c.Prop.Radius)));
            b.MouseLeftButtonUp += delegate { Raise(c.Id, Const.EV_CLICK, 0, null); };
            return b;
        }

        private static Border BuildLayout(Comp c)
        {
            Border b = new Border();
            ApplyBackground(b, c,
                            new SolidColorBrush(ColorOf(c.Prop.Bg)),
                            ColorOf(c.Prop.Border), true,
                            U(c, Math.Max(0, c.Prop.Radius)));
            // 布局容器只是背景层，子组件仍然挂在窗口 Canvas 上，由排版引擎定位。
            Panel.SetZIndex(b, -1);
            b.MouseLeftButtonUp += delegate { Raise(c.Id, Const.EV_CLICK, 0, null); };
            return b;
        }

        // A12 分组框：背景 + 左上角标题
        private static FrameworkElement BuildGroup(Comp c)
        {
            Grid root = new Grid();
            Panel.SetZIndex(root, 0);
            Border back = BuildLayout(c);
            root.Children.Add(back);

            TextBlock t = new TextBlock();
            t.Text = Text.FromBytes(c.Prop.Title);
            t.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            ApplyTextFont(c, t, U(c, Math.Max(6, c.Prop.FontSize)));
            t.FontWeight = FontWeights.SemiBold;
            t.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            t.HorizontalAlignment = HorizontalAlignment.Left;
            t.VerticalAlignment = VerticalAlignment.Top;
            t.Margin = new Thickness(U(c, Math.Max(0, c.Prop.Padding) + 4),
                                     U(c, Math.Max(0, c.Prop.Padding)), 0, 0);
            t.IsHitTestVisible = false;
            root.Children.Add(t);
            return root;
        }

        // A13 标签页：背景 + 顶部标签栏（点击切换并触发「页改变」）
        private static FrameworkElement BuildTabs(Comp c)
        {
            bool useDefault = c.Prop.TabDefaultColors != 0;
            Color pageBg = useDefault ? Colors.White : ColorOf(c.Prop.TabPageBg);
            Color hdrBg = useDefault ? Color.FromRgb(240, 240, 240) : ColorOf(c.Prop.TabHeaderBg);
            Color selBg = useDefault ? Colors.White : ColorOf(c.Prop.TabHeaderSel);
            Color fg = useDefault ? Color.FromRgb(64, 64, 64) : ColorOf(c.Prop.TabHeaderFg);

            Grid root = new Grid();
            Panel.SetZIndex(root, 0);

            Border back = new Border();
            ImageBrush pageImage = null;
            back.Background = pageImage != null ? (Brush)pageImage : new SolidColorBrush(pageBg);
            back.BorderBrush = new SolidColorBrush(ColorOf(c.Prop.Border));
            back.BorderThickness = new Thickness(U(c, 1));
            back.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
            Panel.SetZIndex(back, -1);
            back.MouseLeftButtonUp += delegate { Raise(c.Id, Const.EV_CLICK, 0, null); };
            root.Children.Add(back);

            if (c.Prop.TabHideHeader != 0)
                return root;

            List<string> items = ParseTabItems(c);
            int selected = Math.Max(0, Math.Min(items.Count - 1, c.Prop.TabIndex));

            Border header = new Border();
            ImageBrush hdrImage = string.IsNullOrEmpty(Text.FromBytes(c.Prop.TabImageFile))
                ? null : LoadImageBrush(Text.FromBytes(c.Prop.TabImageFile), 0);
            header.Background = hdrImage != null ? (Brush)hdrImage : new SolidColorBrush(hdrBg);
            header.Padding = new Thickness(U(c, 4), U(c, 3), U(c, 4), U(c, 3));

            StackPanel bar = new StackPanel();
            bool verticalHeader = c.Prop.TabHeaderPos == 2 || c.Prop.TabHeaderPos == 3;
            bar.Orientation = verticalHeader ? Orientation.Vertical : Orientation.Horizontal;

            switch (c.Prop.TabHeaderPos)
            {
                case 1: // 下
                    header.VerticalAlignment = VerticalAlignment.Bottom;
                    header.HorizontalAlignment = HorizontalAlignment.Stretch;
                    break;
                case 2: // 左
                    header.HorizontalAlignment = HorizontalAlignment.Left;
                    header.VerticalAlignment = VerticalAlignment.Stretch;
                    header.Width = U(c, 34);
                    break;
                case 3: // 右
                    header.HorizontalAlignment = HorizontalAlignment.Right;
                    header.VerticalAlignment = VerticalAlignment.Stretch;
                    header.Width = U(c, 34);
                    break;
                default: // 上
                    header.VerticalAlignment = VerticalAlignment.Top;
                    header.HorizontalAlignment = HorizontalAlignment.Stretch;
                    break;
            }
            header.Margin = new Thickness(U(c, Math.Max(0, c.Prop.Padding)),
                                          U(c, Math.Max(0, c.Prop.Padding)),
                                          U(c, Math.Max(0, c.Prop.Padding)),
                                          U(c, Math.Max(0, c.Prop.Padding)));
            if (verticalHeader && c.Prop.TabHeaderW > 0)
                header.Width = U(c, c.Prop.TabHeaderW);
            if (!verticalHeader && c.Prop.TabHeaderH > 0)
                header.Height = U(c, c.Prop.TabHeaderH);
            ScrollViewer sv = new ScrollViewer();
            sv.HorizontalScrollBarVisibility = verticalHeader ? ScrollBarVisibility.Disabled : ScrollBarVisibility.Hidden;
            sv.VerticalScrollBarVisibility = verticalHeader ? ScrollBarVisibility.Hidden : ScrollBarVisibility.Disabled;
            bool showNav = c.Prop.TabHeaderNav != 0;
            sv.Content = bar;
            sv.Margin = !showNav ? new Thickness(0)
                       : verticalHeader ? new Thickness(0, U(c, 18), 0, U(c, 18))
                                        : new Thickness(U(c, 18), 0, U(c, 18), 0);
            sv.PreviewMouseWheel += delegate(object sender, MouseWheelEventArgs e)
            {
                if (verticalHeader)
                    sv.ScrollToVerticalOffset(sv.VerticalOffset - e.Delta);
                else
                    sv.ScrollToHorizontalOffset(sv.HorizontalOffset - e.Delta);
                e.Handled = true;
            };
            Grid headerHost = new Grid();
            headerHost.Children.Add(sv);
            Button prev = new Button();
            prev.Content = verticalHeader ? "▲" : "◀";
            prev.Width = U(c, 18);
            prev.Padding = new Thickness(0);
            prev.BorderThickness = new Thickness(0);
            prev.Background = new SolidColorBrush(hdrBg);
            prev.Foreground = new SolidColorBrush(fg);
            prev.HorizontalAlignment = verticalHeader ? HorizontalAlignment.Stretch : HorizontalAlignment.Left;
            prev.VerticalAlignment = verticalHeader ? VerticalAlignment.Top : VerticalAlignment.Stretch;
            prev.Click += delegate
            {
                if (verticalHeader) sv.ScrollToVerticalOffset(sv.VerticalOffset - 80);
                else sv.ScrollToHorizontalOffset(sv.HorizontalOffset - 80);
            };
            Button next = new Button();
            next.Content = verticalHeader ? "▼" : "▶";
            next.Width = U(c, 18);
            next.Padding = new Thickness(0);
            next.BorderThickness = new Thickness(0);
            next.Background = new SolidColorBrush(hdrBg);
            next.Foreground = new SolidColorBrush(fg);
            next.HorizontalAlignment = verticalHeader ? HorizontalAlignment.Stretch : HorizontalAlignment.Right;
            next.VerticalAlignment = verticalHeader ? VerticalAlignment.Bottom : VerticalAlignment.Stretch;
            next.Click += delegate
            {
                if (verticalHeader) sv.ScrollToVerticalOffset(sv.VerticalOffset + 80);
                else sv.ScrollToHorizontalOffset(sv.HorizontalOffset + 80);
            };
            prev.Visibility = showNav ? Visibility.Visible : Visibility.Collapsed;
            next.Visibility = showNav ? Visibility.Visible : Visibility.Collapsed;
            headerHost.Children.Add(prev);
            headerHost.Children.Add(next);
            header.Child = headerHost;

            List<Border> tabBorders = new List<Border>();
            for (int i = 0; i < items.Count; i++)
            {
                int index = i;
                Border tab = new Border();
                tab.Padding = new Thickness(U(c, 12), U(c, 5), U(c, 12), U(c, 5));
                tab.Margin = verticalHeader
                    ? new Thickness(0, 0, 0, U(c, 3))
                    : new Thickness(0, 0, U(c, 3), 0);
                tab.CornerRadius = new CornerRadius(U(c, 5));
                tab.Background = new SolidColorBrush(index == selected
                    ? selBg
                    : Mix(hdrBg, Colors.Black, 0.05));
                tab.Cursor = Cursors.Hand;

                TextBlock t = new TextBlock();
                bool vtext = c.Prop.TabTextVert != 0;
                if (vtext)
                {
                    StringBuilder sb = new StringBuilder();
                    foreach (char ch in items[i])
                    {
                        sb.Append(ch);
                        sb.Append((char)10);
                    }
                    t.Text = sb.ToString().TrimEnd((char)10);
                }
                else
                {
                    t.Text = items[i];
                }
                t.TextAlignment = TextAlignment.Center;
                t.TextWrapping = TextWrapping.NoWrap;
                t.TextTrimming = TextTrimming.CharacterEllipsis;
                t.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                ApplyTextFont(c, t, U(c, Math.Max(6, c.Prop.FontSize)));
                t.FontWeight = index == selected ? FontWeights.SemiBold : FontWeights.Normal;
                t.Foreground = new SolidColorBrush(fg);
                if (!verticalHeader)
                {
                    if (c.Prop.TabHeaderW > 0)
                        tab.MinWidth = U(c, c.Prop.TabHeaderW);
                    if (vtext && c.Prop.TabHeaderH > 0)
                        tab.MinHeight = U(c, c.Prop.TabHeaderH);
                }
                else
                {
                    if (c.Prop.TabHeaderH > 0)
                        tab.MinHeight = U(c, c.Prop.TabHeaderH);
                }
                tab.Child = t;
                tabBorders.Add(tab);

                tab.MouseLeftButtonUp += delegate
                {
                    c.Prop.TabIndex = index;
                    for (int j = 0; j < tabBorders.Count; j++)
                    {
                        tabBorders[j].Background = new SolidColorBrush(j == index ? selBg : Mix(hdrBg, Colors.Black, 0.05));
                        TextBlock tt = tabBorders[j].Child as TextBlock;
                        if (tt != null)
                            tt.FontWeight = j == index ? FontWeights.SemiBold : FontWeights.Normal;
                    }
                    RelayoutOwner(c);   // 只重新过滤页内组件，不重建标签页
                    Raise(c.Id, 0, index, null);
                };
                bar.Children.Add(tab);
            }
            root.Children.Add(header);
            return root;
        }

        private static List<string> ParseTabItems(Comp c)
        {
            List<string> list = new List<string>();
            string text = Text.FromBytes(c.Prop.TabItems);
            string[] lines = (text ?? string.Empty).Split(new string[] { "\r\n", "\n", "\\n" },
                                                          StringSplitOptions.None);
            foreach (string line in lines)
            {
                string s = line.Trim();
                if (s.Length > 0)
                    list.Add(s);
            }
            if (list.Count == 0)
            {
                list.Add("标签1");
                list.Add("标签2");
                list.Add("标签3");
            }
            return list;
        }

        // A14 展开面板：背景 + 顶部标题栏（点击展开/收起，收起时隐藏内部组件）
        private static FrameworkElement BuildExpand(Comp c)
        {
            Grid root = new Grid();
            Panel.SetZIndex(root, 0);
            Border back = BuildLayout(c);
            root.Children.Add(back);

            Border header = new Border();
            header.Background = new SolidColorBrush(Mix(ColorOf(c.Prop.Bg), Colors.White, 0.4));
            header.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
            header.Height = U(c, 30);
            header.VerticalAlignment = VerticalAlignment.Top;
            header.Margin = new Thickness(U(c, 1), U(c, 1), U(c, 1), 0);
            header.Cursor = Cursors.Hand;

            Grid line = new Grid();
            line.ColumnDefinitions.Add(new ColumnDefinition());
            line.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            TextBlock t = new TextBlock();
            t.Text = Text.FromBytes(c.Prop.Title);
            t.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            ApplyTextFont(c, t, U(c, Math.Max(6, c.Prop.FontSize)));
            t.FontWeight = FontWeights.SemiBold;
            t.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            t.VerticalAlignment = VerticalAlignment.Center;
            t.Margin = new Thickness(U(c, 10), 0, 0, 0);
            line.Children.Add(t);

            TextBlock arrow = new TextBlock();
            arrow.Text = c.Prop.Expanded != 0 ? "\u02C5" : "\u02C4";
            arrow.FontFamily = UiFont;
            arrow.FontSize = U(c, 12);
            arrow.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            arrow.VerticalAlignment = VerticalAlignment.Center;
            arrow.Margin = new Thickness(U(c, 6), 0, U(c, 10), 0);
            Grid.SetColumn(arrow, 1);
            line.Children.Add(arrow);
            header.Child = line;

            header.MouseLeftButtonUp += delegate(object s, System.Windows.Input.MouseButtonEventArgs e)
            {
                c.Prop.Expanded = c.Prop.Expanded != 0 ? 0 : 1;
                RebuildChild(c);
                RelayoutOwner(c);
                Raise(c.Id, 0, c.Prop.Expanded, null);
                e.Handled = true;
            };
            root.Children.Add(header);
            return root;
        }

        // A15 分割条：可拖动的竖向分隔条，拖动结束触发「位置改变」
        private static FrameworkElement BuildSplit(Comp c)
        {
            Border bar = new Border();
            ApplyBackground(bar, c,
                            new SolidColorBrush(ColorOf(c.Prop.Bg)),
                            ColorOf(c.Prop.Border), true,
                            U(c, Math.Max(0, c.Prop.Radius)));
            bar.Cursor = Cursors.SizeWE;

            bool dragging = false;
            double startX = 0;
            double startAX = 0;

            bar.MouseLeftButtonDown += delegate(object s, System.Windows.Input.MouseButtonEventArgs e)
            {
                dragging = true;
                startX = e.GetPosition(null).X;
                startAX = c.AX;
                bar.CaptureMouse();
                e.Handled = true;
            };
            bar.MouseMove += delegate(object s, System.Windows.Input.MouseEventArgs e)
            {
                if (!dragging)
                    return;
                Comp owner;
                if (!s_comps.TryGetValue(c.OwnerId, out owner) || owner.Canvas == null)
                    return;
                double scale = c.Scale <= 0 ? 1.0 : c.Scale;
                double dx = (e.GetPosition(null).X - startX) * scale;
                c.AX = startAX + dx;
                Canvas.SetLeft(bar, (c.AX - owner.OriginX) / scale);
                e.Handled = true;
            };
            bar.MouseLeftButtonUp += delegate(object s, System.Windows.Input.MouseButtonEventArgs e)
            {
                if (!dragging)
                    return;
                dragging = false;
                bar.ReleaseMouseCapture();
                Raise(c.Id, 0, (int)c.AX, null);
                e.Handled = true;
            };
            return bar;
        }

        // A16 弹出层：高层级浮层，隐藏时同步隐藏内部组件
        private static FrameworkElement BuildPopup(Comp c)
        {
            Border back = BuildLayout(c);
            Panel.SetZIndex(back, 400);
            return back;
        }

        private static FrameworkElement BuildLabel(Comp c)
        {
            Grid root = new Grid();
            Image snap = null;
            string path = Text.FromBytes(c.Prop.ImageFile);
            if (!string.IsNullOrEmpty(path) && File.Exists(path))
            {
                try
                {
                    BitmapImage bmp = new BitmapImage();
                    bmp.BeginInit();
                    bmp.UriSource = new Uri(path, UriKind.Absolute);
                    bmp.CacheOption = BitmapCacheOption.OnLoad;
                    bmp.EndInit();
                    Image img = new Image();
                    img.Source = bmp;
                    img.Stretch = c.Prop.ImageMode == 1 ? Stretch.Uniform
                                : c.Prop.ImageMode == 2 ? Stretch.UniformToFill
                                : Stretch.Fill;
                    if (c.Prop.LabelFrost != 0)
                    {
                        BlurEffect blur = new BlurEffect();
                        blur.Radius = U(c, Math.Max(1, c.Prop.LabelFrostBlur));
                        img.Effect = blur;
                    }
                    root.Children.Add(img);
                }
                catch { }
            }

            if (c.Prop.LabelFrost != 0 && root.Children.Count == 0)
            {
                // 无底图：截取标签背后的窗口内容作为磨砂底
                snap = new Image();
                snap.Stretch = Stretch.Fill;
                BlurEffect sb = new BlurEffect();
                sb.Radius = U(c, Math.Max(1, c.Prop.LabelFrostBlur));
                snap.Effect = sb;
                root.Children.Add(snap);
            }

            Border b = new Border();
            Color bg = ColorOf(c.Prop.Bg);
            bool frost = c.Prop.LabelFrost != 0 && root.Children.Count > 0;
            if (frost)
                b.Background = new SolidColorBrush(Color.FromArgb(140, bg.R, bg.G, bg.B));
            else if (c.Prop.LabelTransparent != 0 || bg.A == 0)
                b.Background = Brushes.Transparent;
            else
                b.Background = new SolidColorBrush(bg);
            b.BorderBrush = new SolidColorBrush(ColorOf(c.Prop.Border));
            b.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(0, c.Prop.LabelBorderWidth)));
            b.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
            b.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));

            TextBlock t = new TextBlock();
            t.Text = Text.FromBytes(c.Prop.Text);
            t.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            ApplyTextFont(c, t, U(c, Math.Max(6, c.Prop.FontSize)));
            t.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            switch (c.Prop.TextAlign)
            {
                case 0: t.TextAlignment = TextAlignment.Left; break;
                case 2: t.TextAlignment = TextAlignment.Right; break;
                default: t.TextAlignment = TextAlignment.Center; break;
            }
            switch (c.Prop.TextValign)
            {
                case 0: t.VerticalAlignment = VerticalAlignment.Top; break;
                case 2: t.VerticalAlignment = VerticalAlignment.Bottom; break;
                default: t.VerticalAlignment = VerticalAlignment.Center; break;
            }
            t.TextWrapping = TextWrapping.Wrap;
            t.TextTrimming = TextTrimming.CharacterEllipsis;
            b.Child = t;
            root.Children.Add(b);

            if (snap != null)
            {
                FrameworkElement host = root;
                Action capture = delegate
                {
                    try
                    {
                        Window w = Window.GetWindow(host);
                        if (w == null || w.Content == null)
                            return;
                        FrameworkElement content = w.Content as FrameworkElement;
                        if (content == null || content.ActualWidth < 1 || content.ActualHeight < 1)
                            return;
                        Visibility old = host.Visibility;
                        host.Visibility = Visibility.Hidden;
                        content.UpdateLayout();
                        RenderTargetBitmap rtb = new RenderTargetBitmap(
                            (int)content.ActualWidth, (int)content.ActualHeight, 96, 96, PixelFormats.Pbgra32);
                        rtb.Render(content);
                        host.Visibility = old;
                        GeneralTransform tr = host.TransformToAncestor(content);
                        Point p = tr.Transform(new Point(0, 0));
                        int x = Math.Max(0, (int)p.X), y = Math.Max(0, (int)p.Y);
                        int cw = Math.Min((int)host.ActualWidth, (int)content.ActualWidth - x);
                        int ch = Math.Min((int)host.ActualHeight, (int)content.ActualHeight - y);
                        if (cw > 0 && ch > 0)
                            snap.Source = new CroppedBitmap(rtb, new Int32Rect(x, y, cw, ch));
                    }
                    catch { }
                };
                host.Loaded += delegate { host.Dispatcher.BeginInvoke(capture, DispatcherPriority.Loaded); };
                host.SizeChanged += delegate { host.Dispatcher.BeginInvoke(capture, DispatcherPriority.Background); };
            }
            return root;
        }

        // B02 编辑框：WPF 下用 TextBox，外层 Border 负责背景/边框/圆角；
        // 原生回退时由 native 侧的标准 EDIT 子窗口接管输入。
        private static FrameworkElement BuildEdit(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            bool multiline = c.Prop.EditMultiline != 0;

            Grid root = new Grid();

            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            bool transparentBg = c.Prop.LabelTransparent != 0;
            bool frost = c.Prop.LabelFrost != 0;
            if (frost)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (transparentBg)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            Grid content = new Grid();
            frame.Child = content;

            TextBox tb = new TextBox();
            tb.Text = Text.FromBytes(c.Prop.Text);
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                tb.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { tb.FontFamily = UiFont; }
            double size = U(c, Math.Max(6, c.Prop.FontSize));
            tb.FontSize = size;
            tb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            tb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            tb.TextDecorations = c.Prop.FontUnderline != 0 ? TextDecorations.Underline : null;
            tb.Foreground = new SolidColorBrush(fg);
            tb.Background = Brushes.Transparent;
            tb.BorderThickness = new Thickness(0);
            tb.Padding = new Thickness(0);
            tb.Margin = new Thickness(0);
            tb.AcceptsReturn = multiline;
            tb.TextWrapping = multiline ? TextWrapping.Wrap : TextWrapping.NoWrap;
            tb.HorizontalScrollBarVisibility = multiline
                ? ScrollBarVisibility.Disabled : ScrollBarVisibility.Hidden;
            tb.VerticalScrollBarVisibility = multiline
                ? ScrollBarVisibility.Auto : ScrollBarVisibility.Hidden;
            tb.MaxLength = Math.Max(0, c.Prop.EditMaxLength);
            tb.IsReadOnly = c.Prop.EditReadOnly != 0;
            switch (c.Prop.TextAlign)
            {
                case 0: tb.TextAlignment = TextAlignment.Left; break;
                case 2: tb.TextAlignment = TextAlignment.Right; break;
                default: tb.TextAlignment = TextAlignment.Center; break;
            }
            switch (c.Prop.TextValign)
            {
                case 0: tb.VerticalContentAlignment = VerticalAlignment.Top; break;
                case 2: tb.VerticalContentAlignment = VerticalAlignment.Bottom; break;
                default: tb.VerticalContentAlignment = VerticalAlignment.Center; break;
            }
            content.Children.Add(tb);
            c.EditBox = tb;

            TextBlock hint = null;
            string hintText = Text.FromBytes(c.Prop.EditHint);
            if (!string.IsNullOrEmpty(hintText))
            {
                hint = new TextBlock();
                hint.Text = hintText;
                hint.FontFamily = tb.FontFamily;
                hint.FontSize = size;
                hint.FontStyle = tb.FontStyle;
                hint.TextAlignment = tb.TextAlignment;
                hint.Foreground = new SolidColorBrush(Color.FromRgb(150, 150, 150));
                hint.TextTrimming = TextTrimming.CharacterEllipsis;
                hint.VerticalAlignment = multiline ? VerticalAlignment.Top : VerticalAlignment.Center;
                hint.IsHitTestVisible = false;
                hint.Visibility = tb.Text.Length == 0 ? Visibility.Visible : Visibility.Collapsed;
                content.Children.Add(hint);
            }

            tb.TextChanged += delegate
            {
                CopyString(ref c.Prop.Text, tb.Text);
                if (hint != null)
                    hint.Visibility = tb.Text.Length == 0 ? Visibility.Visible : Visibility.Collapsed;
                Raise(c.Id, Const.EV_TEXT, 0, tb.Text);
            };
            tb.KeyDown += delegate(object s, KeyEventArgs e)
            {
                bool ctrl = (Keyboard.Modifiers & ModifierKeys.Control) != 0;
                if (e.Key == Key.Enter && (!multiline || ctrl))
                {
                    Raise(c.Id, Const.EV_ENTER, 0, null);
                    if (!multiline)
                        e.Handled = true;
                }
            };

            return root;
        }

        // B03 密码框：PasswordBox + 外层 Border；掩码字符可改，取文本返回真实密码。
        private static FrameworkElement BuildPassword(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();

            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            bool transparentBg = c.Prop.LabelTransparent != 0;
            bool frost = c.Prop.LabelFrost != 0;
            if (frost)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (transparentBg)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            Grid content = new Grid();
            frame.Child = content;

            PasswordBox pb = new PasswordBox();
            pb.Password = Text.FromBytes(c.Prop.Text);
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                pb.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { pb.FontFamily = UiFont; }
            double size = U(c, Math.Max(6, c.Prop.FontSize));
            pb.FontSize = size;
            pb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            pb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            pb.Foreground = new SolidColorBrush(fg);
            pb.Background = Brushes.Transparent;
            pb.BorderThickness = new Thickness(0);
            pb.Padding = new Thickness(0);
            pb.Margin = new Thickness(0);
            pb.MaxLength = Math.Max(0, c.Prop.EditMaxLength);
            // WPF PasswordBox 没有 IsReadOnly：只读时取消焦点/命中测试，保留显示。
            bool readOnly = c.Prop.EditReadOnly != 0;
            pb.Focusable = !readOnly;
            pb.IsHitTestVisible = !readOnly;
            pb.VerticalContentAlignment = VerticalAlignment.Center;
            string pwdChar = Text.FromBytes(c.Prop.PasswordChar);
            pb.PasswordChar = string.IsNullOrEmpty(pwdChar) ? '●' : pwdChar[0];
            content.Children.Add(pb);
            c.PwdBox = pb;

            TextBlock hint = null;
            string hintText = Text.FromBytes(c.Prop.EditHint);
            if (!string.IsNullOrEmpty(hintText))
            {
                hint = new TextBlock();
                hint.Text = hintText;
                hint.FontFamily = pb.FontFamily;
                hint.FontSize = size;
                hint.FontStyle = pb.FontStyle;
                hint.Foreground = new SolidColorBrush(Color.FromRgb(150, 150, 150));
                hint.TextTrimming = TextTrimming.CharacterEllipsis;
                hint.VerticalAlignment = VerticalAlignment.Center;
                hint.IsHitTestVisible = false;
                hint.Visibility = pb.Password.Length == 0 ? Visibility.Visible : Visibility.Collapsed;
                content.Children.Add(hint);
            }

            pb.PasswordChanged += delegate
            {
                CopyString(ref c.Prop.Text, pb.Password);
                if (hint != null)
                    hint.Visibility = pb.Password.Length == 0 ? Visibility.Visible : Visibility.Collapsed;
                Raise(c.Id, Const.EV_TEXT, 0, pb.Password);
            };
            pb.KeyDown += delegate(object s, KeyEventArgs e)
            {
                if (e.Key == Key.Enter)
                {
                    Raise(c.Id, Const.EV_ENTER, 0, null);
                    e.Handled = true;
                }
            };

            return root;
        }

        // B04 富文本框：RichTextBox + FlowDocument；文本属性同步纯文本。
        private static FrameworkElement BuildRichText(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double size = U(c, Math.Max(6, c.Prop.FontSize));

            Grid root = new Grid();

            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            bool transparentBg = c.Prop.LabelTransparent != 0;
            bool frost = c.Prop.LabelFrost != 0;
            if (frost)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (transparentBg)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            Grid content = new Grid();
            frame.Child = content;

            RichTextBox rtb = new RichTextBox();
            rtb.Document = new FlowDocument { PagePadding = new Thickness(0) };
            if (!string.IsNullOrEmpty(c.RichRtf) && LoadRichRtf(rtb, c.RichRtf))
            {
                // 保留上一次的富文本内容（含格式与图片）
            }
            else
            {
                rtb.Document = CreateRichDocument(c, size);
            }
            rtb.IsReadOnly = c.Prop.EditReadOnly != 0;
            rtb.Background = Brushes.Transparent;
            rtb.BorderThickness = new Thickness(0);
            rtb.Padding = new Thickness(0);
            rtb.Margin = new Thickness(0);
            rtb.VerticalScrollBarVisibility = ScrollBarVisibility.Auto;
            rtb.HorizontalScrollBarVisibility = ScrollBarVisibility.Disabled;
            rtb.Foreground = new SolidColorBrush(fg);
            switch (c.Prop.TextValign)
            {
                case 0: rtb.VerticalContentAlignment = VerticalAlignment.Top; break;
                case 2: rtb.VerticalContentAlignment = VerticalAlignment.Bottom; break;
                default: rtb.VerticalContentAlignment = VerticalAlignment.Center; break;
            }
            rtb.SpellCheck.IsEnabled = false;
            rtb.AllowDrop = true;
            rtb.PreviewDrop += delegate(object s, DragEventArgs e)
            {
                e.Handled = true;
                TextPointer pos = rtb.GetPositionFromPoint(e.GetPosition(rtb), true);
                if (pos != null)
                {
                    rtb.CaretPosition = pos;
                    rtb.Selection.Select(pos, pos);
                }
                PasteRichData(rtb, e.Data);
            };
            content.Children.Add(rtb);
            c.RichBox = rtb;
            c.RichFrame = frame;

            TextBlock hint = null;
            string hintText = Text.FromBytes(c.Prop.EditHint);
            if (!string.IsNullOrEmpty(hintText))
            {
                hint = new TextBlock();
                hint.Text = hintText;
                hint.FontFamily = rtb.FontFamily;
                hint.FontSize = size;
                hint.Foreground = new SolidColorBrush(Color.FromRgb(150, 150, 150));
                hint.TextTrimming = TextTrimming.CharacterEllipsis;
                hint.VerticalAlignment = VerticalAlignment.Top;
                hint.IsHitTestVisible = false;
                hint.Visibility = RichTextOf(rtb).Length == 0 ? Visibility.Visible : Visibility.Collapsed;
                content.Children.Add(hint);
                c.RichHint = hint;
            }

            rtb.TextChanged += delegate
            {
                if (c.SuppressRichChanged)
                    return;
                string text = RichTextOf(rtb);
                CopyString(ref c.Prop.Text, text);
                if (hint != null)
                    hint.Visibility = text.Length == 0 ? Visibility.Visible : Visibility.Collapsed;
                Raise(c.Id, Const.EV_TEXT, 0, text);
            };

            // 不用 WPF 默认的 Paste：图片会走 WpfPayload/IsolatedStorage，部分环境直接卡死。
            // 这里自己实现：位图/图片文件 -> InlineUIContainer，RTF -> TextRange.Load，纯文本 -> Selection.Text。
            rtb.Loaded += delegate
            {
                for (int i = rtb.CommandBindings.Count - 1; i >= 0; i--)
                {
                    if (rtb.CommandBindings[i].Command == ApplicationCommands.Paste)
                        rtb.CommandBindings.RemoveAt(i);
                }
                rtb.CommandBindings.Add(new CommandBinding(ApplicationCommands.Paste,
                                                           RichTextPasteExecuted,
                                                           RichTextPasteCanExecute));

                Window win = Window.GetWindow(rtb);
                if (win != null)
                {
                    KeyEventHandler keyHandler = delegate(object s, KeyEventArgs e)
                    {
                        if (!rtb.IsKeyboardFocusWithin)
                            return;
                        bool ctrl = (Keyboard.Modifiers & ModifierKeys.Control) != 0;
                        bool shift = (Keyboard.Modifiers & ModifierKeys.Shift) != 0;
                        if ((ctrl && e.Key == Key.V) || (shift && e.Key == Key.Insert))
                        {
                            e.Handled = true;
                            PasteRich(rtb);
                        }
                    };
                    win.PreviewKeyDown += keyHandler;
                    rtb.Unloaded += delegate { win.PreviewKeyDown -= keyHandler; };
                }
            };
            rtb.PreviewKeyDown += delegate(object s, KeyEventArgs e)
            {
                bool ctrl = (Keyboard.Modifiers & ModifierKeys.Control) != 0;
                bool shift = (Keyboard.Modifiers & ModifierKeys.Shift) != 0;
                if ((ctrl && e.Key == Key.V) || (shift && e.Key == Key.Insert))
                {
                    e.Handled = true;
                    PasteRich(rtb);
                }
            };
            // 自定义右键菜单，保留剪切/复制/粘贴（粘贴走我们的富文本实现）。
            ContextMenu menu = new ContextMenu();
            menu.Items.Add(new MenuItem { Header = "剪切", Command = ApplicationCommands.Cut, CommandTarget = rtb });
            menu.Items.Add(new MenuItem { Header = "复制", Command = ApplicationCommands.Copy, CommandTarget = rtb });
            menu.Items.Add(new MenuItem { Header = "粘贴", Command = ApplicationCommands.Paste, CommandTarget = rtb });
            rtb.ContextMenu = menu;

            return root;
        }
        private static void RichTextPasteCanExecute(object sender, CanExecuteRoutedEventArgs e)
        {
            e.CanExecute = true;
            e.Handled = true;
        }

        private static void RichTextPasteExecuted(object sender, ExecutedRoutedEventArgs e)
        {
            e.Handled = true;
            PasteRich(sender as RichTextBox);
        }

        private static void PasteRich(RichTextBox rtb)
        {
            if (rtb == null || rtb.IsReadOnly)
                return;
            IDataObject data = null;
            try { data = Clipboard.GetDataObject(); }
            catch (Exception ex) { Bridge.Log("rich paste clipboard: " + ex.Message); }
            PasteRichData(rtb, data);
        }

        private static void PasteRichData(RichTextBox rtb, IDataObject data)
        {
            if (rtb == null || rtb.IsReadOnly || data == null)
                return;

            if (data.GetDataPresent(DataFormats.Rtf))
            {
                string rtf = data.GetData(DataFormats.Rtf) as string;
                if (!string.IsNullOrEmpty(rtf) && LoadRtfIntoSelection(rtb, rtf))
                    return;
            }

            if (TryPasteRichImage(rtb, data))
                return;

            if (data.GetDataPresent(DataFormats.UnicodeText))
            {
                string text = data.GetData(DataFormats.UnicodeText) as string;
                if (!string.IsNullOrEmpty(text))
                    rtb.Selection.Text = text;
            }
        }

        private static bool TryPasteRichImage(RichTextBox rtb, IDataObject data)
        {
            try
            {
                BitmapSource src = null;
                if (data.GetDataPresent(DataFormats.Bitmap))
                    src = data.GetData(DataFormats.Bitmap) as BitmapSource;
                if (src == null && data.GetDataPresent(DataFormats.Bitmap))
                    src = Clipboard.GetImage();

                if (src == null && data.GetDataPresent(DataFormats.FileDrop))
                {
                    string[] files = data.GetData(DataFormats.FileDrop) as string[];
                    if (files != null)
                    {
                        foreach (string file in files)
                        {
                            string ext = Path.GetExtension(file).ToLowerInvariant();
                            if (ext != ".png" && ext != ".jpg" && ext != ".jpeg" &&
                                ext != ".bmp" && ext != ".gif" && ext != ".tif" && ext != ".tiff")
                                continue;
                            BitmapImage bi = new BitmapImage();
                            bi.BeginInit();
                            bi.UriSource = new Uri(file, UriKind.Absolute);
                            bi.CacheOption = BitmapCacheOption.OnLoad;
                            bi.EndInit();
                            src = bi;
                            break;
                        }
                    }
                }

                if (src == null)
                    return false;
                InsertRichImage(rtb, src);
                return true;
            }
            catch (Exception ex)
            {
                Bridge.Log("rich paste image: " + ex.Message);
                return false;
            }
        }

        // CF_BITMAP/截图经 WPF 转换后可能整张 alpha=0（看起来全透明）；这种图强制不透明。
        private static BitmapSource EnsureOpaqueClipboardImage(BitmapSource src)
        {
            if (src == null)
                return null;
            if (src.Format != PixelFormats.Bgra32 && src.Format != PixelFormats.Pbgra32)
                return src;
            try
            {
                BitmapSource bgra = src.Format == PixelFormats.Bgra32
                    ? src
                    : new FormatConvertedBitmap(src, PixelFormats.Bgra32, null, 0);
                int w = bgra.PixelWidth;
                int h = bgra.PixelHeight;
                int stride = w * 4;
                byte[] pixels = new byte[stride * h];
                bgra.CopyPixels(pixels, stride, 0);
                bool anyAlpha = false;
                for (int i = 3; i < pixels.Length; i += 4)
                {
                    if (pixels[i] != 0) { anyAlpha = true; break; }
                }
                if (anyAlpha)
                    return src;
                for (int i = 3; i < pixels.Length; i += 4)
                    pixels[i] = 255;
                BitmapSource opaque = BitmapSource.Create(w, h, 96, 96,
                                                          PixelFormats.Bgra32, null, pixels, stride);
                if (opaque.CanFreeze)
                    opaque.Freeze();
                return opaque;
            }
            catch { return src; }
        }

        private static void InsertRichImage(RichTextBox rtb, BitmapSource src)
        {
            src = EnsureOpaqueClipboardImage(src);
            if (src == null)
                return;
            if (src.CanFreeze)
                src.Freeze();

            double maxW = rtb.ActualWidth > 80 ? rtb.ActualWidth - 24 : 420;
            double maxH = 520;
            double scale = Math.Min(1.0, Math.Min(maxW / Math.Max(1, src.PixelWidth),
                                                 maxH / Math.Max(1, src.PixelHeight)));
            Image img = new Image();
            img.Source = src;
            img.Width = Math.Max(16, src.PixelWidth * scale);
            img.Height = Math.Max(16, src.PixelHeight * scale);
            img.Stretch = Stretch.Uniform;

            Paragraph p = rtb.CaretPosition.Paragraph;
            if (p == null)
            {
                p = new Paragraph();
                rtb.Document.Blocks.Add(p);
                rtb.CaretPosition = p.ContentStart;
            }
            rtb.Selection.Text = string.Empty;
            InlineUIContainer container = new InlineUIContainer(img);
            container.BaselineAlignment = BaselineAlignment.Center;
            p.Inlines.Add(container);
            TextPointer after = container.ElementEnd.GetInsertionPosition(LogicalDirection.Forward);
            if (after != null)
                rtb.CaretPosition = after;
            rtb.Dispatcher.BeginInvoke(new Action(delegate { rtb.ScrollToHome(); }),
                                       DispatcherPriority.Background);
        }

        private static bool LoadRtfIntoSelection(RichTextBox rtb, string rtf)
        {
            try
            {
                using (MemoryStream ms = new MemoryStream(Encoding.UTF8.GetBytes(rtf)))
                {
                    TextRange range = new TextRange(rtb.Selection.Start, rtb.Selection.End);
                    range.Load(ms, DataFormats.Rtf);
                }
                return true;
            }
            catch (Exception ex)
            {
                Bridge.Log("rich paste rtf: " + ex.Message);
                return false;
            }
        }

        private static bool LoadRichRtf(RichTextBox rtb, string rtf)
        {
            try
            {
                using (MemoryStream ms = new MemoryStream(Encoding.UTF8.GetBytes(rtf)))
                {
                    TextRange range = new TextRange(rtb.Document.ContentStart, rtb.Document.ContentEnd);
                    range.Load(ms, DataFormats.Rtf);
                }
                if (rtb.Document.Blocks.Count == 0)
                    rtb.Document.Blocks.Add(new Paragraph());
                return true;
            }
            catch (Exception ex)
            {
                Bridge.Log("rich load rtf: " + ex.Message);
                return false;
            }
        }

        private static string CaptureRichRtf(RichTextBox rtb)
        {
            if (rtb == null)
                return null;
            try
            {
                using (MemoryStream ms = new MemoryStream())
                {
                    TextRange range = new TextRange(rtb.Document.ContentStart, rtb.Document.ContentEnd);
                    range.Save(ms, DataFormats.Rtf);
                    return Encoding.UTF8.GetString(ms.ToArray());
                }
            }
            catch (Exception ex)
            {
                Bridge.Log("rich save rtf: " + ex.Message);
                return null;
            }
        }

        private static bool IsRichInPlaceProp(int propId)
        {
            switch (propId)
            {
                case Const.P_BG:
                case Const.P_FG:
                case Const.P_BORDER:
                case Const.P_RADIUS:
                case Const.P_PADDING:
                case Const.P_MENU_OPACITY:
                case Const.P_LABEL_BORDERLESS:
                case Const.P_BORDER_WIDTH:
                case Const.P_FONT_NAME:
                case Const.P_FONTSIZE:
                case Const.P_FONT_BOLD:
                case Const.P_FONT_ITALIC:
                case Const.P_FONT_UNDERLINE:
                case Const.P_TEXT_ALIGN:
                case Const.P_TEXT_VALIGN:
                case Const.P_EDIT_READONLY:
                case Const.P_ENABLED:
                case Const.P_TRANSPARENT_BG:
                    return true;
                default:
                    return false;
            }
        }

        private static void ApplyRichStyle(Comp c, int propId)
        {
            if (c.RichFrame != null)
            {
                Color bg = ColorOf(c.Prop.Bg);
                Color bd = ColorOf(c.Prop.Border);
                double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
                bool transparentBg = c.Prop.LabelTransparent != 0;
                if (c.Prop.LabelFrost != 0)
                    c.RichFrame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
                else if (transparentBg)
                    c.RichFrame.Background = Brushes.Transparent;
                else
                    c.RichFrame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
                c.RichFrame.BorderBrush = new SolidColorBrush(bd);
                c.RichFrame.BorderThickness = c.Prop.LabelBorderless != 0
                    ? new Thickness(0)
                    : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
                c.RichFrame.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
                c.RichFrame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            }

            RichTextBox rtb = c.RichBox;
            if (rtb == null)
                return;
            rtb.IsReadOnly = c.Prop.EditReadOnly != 0;
            rtb.IsEnabled = c.Prop.Enabled != 0;
            switch (c.Prop.TextValign)
            {
                case 0: rtb.VerticalContentAlignment = VerticalAlignment.Top; break;
                case 2: rtb.VerticalContentAlignment = VerticalAlignment.Bottom; break;
                default: rtb.VerticalContentAlignment = VerticalAlignment.Center; break;
            }

            if (propId == Const.P_FONT_NAME || propId == Const.P_FONTSIZE ||
                propId == Const.P_FONT_BOLD || propId == Const.P_FONT_ITALIC ||
                propId == Const.P_FONT_UNDERLINE || propId == Const.P_TEXT_ALIGN ||
                propId == Const.P_FG)
            {
                ApplyRichDocumentFormatting(rtb.Document, c);
            }
            if (c.RichHint != null)
            {
                c.RichHint.FontFamily = rtb.FontFamily;
                c.RichHint.FontSize = c.Prop.FontSize;
                c.RichHint.Visibility = RichTextOf(rtb).Length == 0 ? Visibility.Visible : Visibility.Collapsed;
            }
        }

        private static void ApplyRichDocumentFormatting(FlowDocument doc, Comp c)
        {
            FontFamily family = UiFont;
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                if (!string.IsNullOrEmpty(name))
                    family = new FontFamily(name);
            }
            catch { }
            double size = U(c, Math.Max(6, c.Prop.FontSize));
            FontWeight weight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            FontStyle style = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            TextDecorationCollection deco = c.Prop.FontUnderline != 0 ? TextDecorations.Underline : null;
            TextAlignment align = c.Prop.TextAlign == 0 ? TextAlignment.Left :
                                  (c.Prop.TextAlign == 2 ? TextAlignment.Right : TextAlignment.Center);

            doc.FontFamily = family;
            doc.FontSize = size;
            doc.FontWeight = weight;
            doc.FontStyle = style;
            doc.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            foreach (Block block in doc.Blocks)
                ApplyRichBlockFormatting(block, family, size, weight, style, deco, align);
        }

        private static void ApplyRichBlockFormatting(Block block, FontFamily family, double size,
                                                     FontWeight weight, FontStyle style,
                                                     TextDecorationCollection deco, TextAlignment align)
        {
            Paragraph p = block as Paragraph;
            if (p != null)
            {
                p.FontFamily = family;
                p.FontSize = size;
                p.FontWeight = weight;
                p.FontStyle = style;
                p.TextDecorations = deco;
                p.TextAlignment = align;
                foreach (Inline inline in p.Inlines)
                    ApplyRichInlineFormatting(inline, family, size, weight, style, deco);
            }
            List list = block as List;
            if (list != null)
            {
                foreach (ListItem item in list.ListItems)
                    foreach (Block b in item.Blocks)
                        ApplyRichBlockFormatting(b, family, size, weight, style, deco, align);
            }
        }

        private static void ApplyRichInlineFormatting(Inline inline, FontFamily family, double size,
                                                      FontWeight weight, FontStyle style,
                                                      TextDecorationCollection deco)
        {
            inline.FontFamily = family;
            inline.FontSize = size;
            inline.FontWeight = weight;
            inline.FontStyle = style;
            inline.TextDecorations = deco;
            Span span = inline as Span;
            if (span != null)
                foreach (Inline child in span.Inlines)
                    ApplyRichInlineFormatting(child, family, size, weight, style, deco);
        }

        private static FlowDocument CreateRichDocument(Comp c, double size)
        {
            FlowDocument doc = new FlowDocument();
            doc.PagePadding = new Thickness(0);
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                doc.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { doc.FontFamily = UiFont; }
            doc.FontSize = size;
            doc.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            doc.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;

            Paragraph p = new Paragraph();
            p.Margin = new Thickness(0);
            p.FontSize = size;
            p.FontWeight = doc.FontWeight;
            p.FontStyle = doc.FontStyle;
            p.FontFamily = doc.FontFamily;
            p.TextDecorations = c.Prop.FontUnderline != 0 ? TextDecorations.Underline : null;
            switch (c.Prop.TextAlign)
            {
                case 0: p.TextAlignment = TextAlignment.Left; break;
                case 2: p.TextAlignment = TextAlignment.Right; break;
                default: p.TextAlignment = TextAlignment.Center; break;
            }
            p.Inlines.Add(new Run(Text.FromBytes(c.Prop.Text)));
            doc.Blocks.Add(p);
            return doc;
        }

        private static string RichTextOf(RichTextBox rtb)
        {
            try
            {
                TextRange range = new TextRange(rtb.Document.ContentStart, rtb.Document.ContentEnd);
                return range.Text.TrimEnd('\r', '\n');
            }
            catch { return string.Empty; }
        }

        private static FrameworkElement BuildCheck(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();

            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            bool transparentBg = c.Prop.LabelTransparent != 0;
            bool frost = c.Prop.LabelFrost != 0;
            if (frost)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (transparentBg)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            CheckBox cb = new CheckBox();
            cb.Content = Text.FromBytes(c.Prop.Text);
            cb.IsChecked = c.Prop.CheckedState != 0;
            cb.IsEnabled = c.Prop.Enabled != 0;
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                cb.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { cb.FontFamily = UiFont; }
            double size = U(c, Math.Max(6, c.Prop.FontSize));
            cb.FontSize = size;
            cb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            cb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            cb.Foreground = new SolidColorBrush(fg);
            cb.Padding = new Thickness(0);
            cb.Margin = new Thickness(0);
            cb.VerticalContentAlignment = VerticalAlignment.Center;
            switch (c.Prop.TextAlign)
            {
                case 0: cb.HorizontalContentAlignment = HorizontalAlignment.Left; break;
                case 2: cb.HorizontalContentAlignment = HorizontalAlignment.Right; break;
                default: cb.HorizontalContentAlignment = HorizontalAlignment.Center; break;
            }
            frame.Child = cb;

            cb.Checked += delegate { c.Prop.CheckedState = 1; Raise(c.Id, Const.EV_CHECK, 1, null); };
            cb.Unchecked += delegate { c.Prop.CheckedState = 0; Raise(c.Id, Const.EV_CHECK, 0, null); };
            return root;
        }

        private static FrameworkElement BuildToggle(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color checkedBg = ColorOf(c.Prop.CheckedBg);
            Color checkedFg = ColorOf(c.Prop.CheckedFg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();
            Border frame = new Border();
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            ToggleButton tb = new ToggleButton();
            tb.Content = Text.FromBytes(c.Prop.Text);
            tb.IsChecked = c.Prop.CheckedState != 0;
            tb.IsEnabled = c.Prop.Enabled != 0;
            tb.Opacity = c.Prop.Enabled != 0 ? 1.0 : 0.55;
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                tb.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { tb.FontFamily = UiFont; }
            double size = U(c, Math.Max(6, c.Prop.FontSize));
            tb.FontSize = size;
            tb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            tb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            tb.Background = Brushes.Transparent;
            tb.BorderThickness = new Thickness(0);
            tb.Padding = new Thickness(0);
            tb.Margin = new Thickness(0);
            // 去掉系统按钮模板：否则选中背景色会被 Aero 主题覆盖。
            // 模板里必须铺一层铺满的 Border，否则只有文字区域可点击。
            FrameworkElementFactory hitArea = new FrameworkElementFactory(typeof(Border));
            hitArea.SetValue(Border.BackgroundProperty,
                             new TemplateBindingExtension(Control.BackgroundProperty));
            hitArea.SetValue(Border.BorderThicknessProperty, new Thickness(0));
            FrameworkElementFactory cp = new FrameworkElementFactory(typeof(ContentPresenter));
            cp.SetValue(ContentPresenter.HorizontalAlignmentProperty,
                        new TemplateBindingExtension(ToggleButton.HorizontalContentAlignmentProperty));
            cp.SetValue(ContentPresenter.VerticalAlignmentProperty,
                        new TemplateBindingExtension(ToggleButton.VerticalContentAlignmentProperty));
            hitArea.AppendChild(cp);
            tb.Template = new ControlTemplate(typeof(ToggleButton)) { VisualTree = hitArea };
            tb.VerticalContentAlignment = VerticalAlignment.Center;
            switch (c.Prop.TextAlign)
            {
                case 0: tb.HorizontalContentAlignment = HorizontalAlignment.Left; break;
                case 2: tb.HorizontalContentAlignment = HorizontalAlignment.Right; break;
                default: tb.HorizontalContentAlignment = HorizontalAlignment.Center; break;
            }
            frame.Child = tb;

            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            Action refresh = delegate
            {
                bool on = c.Prop.CheckedState != 0;
                Color fill = on ? checkedBg : bg;
                if (c.Prop.LabelFrost != 0)
                    frame.Background = new SolidColorBrush(Color.FromArgb(150, fill.R, fill.G, fill.B));
                else if (c.Prop.LabelTransparent != 0)
                    frame.Background = Brushes.Transparent;
                else
                    frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), fill.R, fill.G, fill.B));
                tb.Foreground = new SolidColorBrush(on ? checkedFg : fg);
            };
            refresh();

            tb.Checked += delegate
            {
                c.Prop.CheckedState = 1;
                refresh();
                Raise(c.Id, Const.EV_CHECK, 1, null);
            };
            tb.Unchecked += delegate
            {
                c.Prop.CheckedState = 0;
                refresh();
                Raise(c.Id, Const.EV_CHECK, 0, null);
            };
            return root;
        }

        private static FrameworkElement BuildSlider(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();
            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            if (c.Prop.LabelFrost != 0)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (c.Prop.LabelTransparent != 0)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            Grid content = new Grid();
            content.ColumnDefinitions.Add(new ColumnDefinition());
            if (c.Prop.SliderShowValue != 0)
                content.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            frame.Child = content;

            Slider sl = new Slider();
            sl.Minimum = c.Prop.SliderMin;
            sl.Maximum = c.Prop.SliderMax;
            sl.Value = Math.Max(sl.Minimum, Math.Min(sl.Maximum, c.Prop.SliderValue));
            sl.SmallChange = Math.Max(0.000001, c.Prop.SliderStep);
            sl.LargeChange = Math.Max(0.000001, c.Prop.SliderStep * 5);
            sl.TickFrequency = Math.Max(0.000001, c.Prop.SliderStep);
            sl.IsSnapToTickEnabled = true;
            sl.Orientation = c.Prop.SliderOrient != 0 ? Orientation.Vertical : Orientation.Horizontal;
            sl.IsEnabled = c.Prop.Enabled != 0;
            sl.Background = Brushes.Transparent;
            sl.Foreground = new SolidColorBrush(fg);
            sl.Margin = new Thickness(0);
            content.Children.Add(sl);

            TextBlock value = null;
            if (c.Prop.SliderShowValue != 0)
            {
                value = new TextBlock();
                value.Text = c.Prop.SliderValue.ToString("0.###",
                                                         System.Globalization.CultureInfo.InvariantCulture);
                value.Margin = new Thickness(U(c, 6), 0, 0, 0);
                value.VerticalAlignment = VerticalAlignment.Center;
                value.Foreground = new SolidColorBrush(fg);
                value.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                Grid.SetColumn(value, 1);
                content.Children.Add(value);
            }

            sl.ValueChanged += delegate
            {
                double v = sl.Value;
                c.Prop.SliderValue = v;
                if (value != null)
                    value.Text = v.ToString("0.###", System.Globalization.CultureInfo.InvariantCulture);
                Raise(c.Id, Const.EV_NUMBER, 0,
                      v.ToString("R", System.Globalization.CultureInfo.InvariantCulture));
            };
            return root;
        }

        private static ImageSource LoadImageSource(string path)
        {
            try
            {
                AnimatedImage anim = AnimatedImage.Load(path);
                return anim.Frames.Count > 0 ? anim.Frames[0] : null;
            }
            catch { return null; }
        }

        // GIF/APNG/GAF 统一走 AnimatedImage；静态图只取第一帧。
        private static ImageBrush MakeImageBrush(Comp c, string path, FrameworkElement owner, Stretch stretch)
        {
            try
            {
                AnimatedImage anim = AnimatedImage.Load(path);
                if (anim.Frames.Count == 0)
                    return null;
                ImageBrush brush = new ImageBrush(anim.Frames[0]);
                brush.Stretch = stretch;
                if (anim.Frames.Count == 1)
                    brush.Freeze();
                if (anim.Frames.Count > 1)
                {
                    int index = 0;
                    DispatcherTimer timer = new DispatcherTimer();
                    timer.Interval = anim.FrameDelay > TimeSpan.Zero
                        ? anim.FrameDelay : TimeSpan.FromMilliseconds(100);
                    timer.Tick += delegate
                    {
                        index = (index + 1) % anim.Frames.Count;
                        brush.ImageSource = anim.Frames[index];
                    };
                    timer.Start();
                    if (owner != null)
                        owner.Tag = timer;
                }
                return brush;
            }
            catch { return null; }
        }

        private static FrameworkElement BuildProgress(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double min = Math.Min(c.Prop.ProgressMin, c.Prop.ProgressMax);
            double max = Math.Max(c.Prop.ProgressMin, c.Prop.ProgressMax);
            double val = Math.Max(min, Math.Min(max, c.Prop.ProgressValue));
            double ratio = max > min ? (val - min) / (max - min) : 0;

            Grid root = new Grid();
            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            if (c.Prop.LabelFrost != 0)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (c.Prop.LabelTransparent != 0)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.ClipToBounds = true;
            root.Children.Add(frame);

            if (c.Prop.ProgressSystemStyle != 0)
            {
                ProgressBar pb = new ProgressBar();
                pb.Minimum = min;
                pb.Maximum = max;
                pb.Value = val;
                pb.IsIndeterminate = c.Prop.ProgressIndeterminate != 0;
                pb.IsEnabled = c.Prop.Enabled != 0;
                pb.Foreground = new SolidColorBrush(fg);
                pb.Background = new SolidColorBrush(bg);
                pb.BorderThickness = new Thickness(0);
                pb.Padding = new Thickness(0);
                pb.Margin = new Thickness(0);
                frame.Child = pb;
                return root;
            }

            Grid content = new Grid();
            content.ClipToBounds = true;
            frame.Child = content;

            string bgPath = TrimPath(Text.FromBytes(c.Prop.ProgressBgImage));
            string fillPath = TrimPath(Text.FromBytes(c.Prop.ProgressFillImage));
            string thumbPath = TrimPath(Text.FromBytes(c.Prop.ProgressThumbImage));
            Stretch stretch = c.Prop.ProgressImageMode == 1 ? Stretch.UniformToFill : Stretch.Fill;

            Image bgImage = new Image();
            bgImage.Stretch = stretch;
            bgImage.HorizontalAlignment = HorizontalAlignment.Stretch;
            bgImage.VerticalAlignment = VerticalAlignment.Stretch;
            ImageBrush bgBrush = MakeImageBrush(c, bgPath, bgImage, stretch);
            if (bgBrush != null)
            {
                bgImage.Source = bgBrush.ImageSource;
                content.Children.Add(bgImage);
            }

            System.Windows.Shapes.Rectangle fill = new System.Windows.Shapes.Rectangle();
            fill.HorizontalAlignment = c.Prop.ProgressOrient != 0 ? HorizontalAlignment.Stretch : HorizontalAlignment.Left;
            fill.VerticalAlignment = c.Prop.ProgressOrient != 0 ? VerticalAlignment.Bottom : VerticalAlignment.Stretch;
            ImageBrush fillBrush = MakeImageBrush(c, fillPath, fill, stretch);
            if (fillBrush != null)
                fill.Fill = fillBrush;
            else
                fill.Fill = new SolidColorBrush(fg);
            content.Children.Add(fill);

            Image thumb = new Image();
            thumb.Stretch = Stretch.Uniform;
            thumb.HorizontalAlignment = HorizontalAlignment.Left;
            thumb.VerticalAlignment = VerticalAlignment.Center;
            ImageBrush thumbBrush = MakeImageBrush(c, thumbPath, thumb, Stretch.Uniform);
            if (thumbBrush != null)
                thumb.Source = thumbBrush.ImageSource;
            content.Children.Add(thumb);

            TextBlock label = new TextBlock();
            label.Text = c.Prop.ProgressIndeterminate != 0
                ? "..."
                : val.ToString("0.##", System.Globalization.CultureInfo.InvariantCulture);
            label.HorizontalAlignment = HorizontalAlignment.Center;
            label.VerticalAlignment = VerticalAlignment.Center;
            label.Foreground = new SolidColorBrush(fg);
            label.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            label.Visibility = c.Prop.ProgressShowText != 0 ? Visibility.Visible : Visibility.Collapsed;
            content.Children.Add(label);

            Action layout = delegate
            {
                double w = content.ActualWidth;
                double h = content.ActualHeight;
                if (w <= 0 || h <= 0)
                    return;
                if (c.Prop.ProgressIndeterminate != 0)
                {
                    double phase = (double)(DateTime.Now.Millisecond % 1000) / 1000.0;
                    if (c.Prop.ProgressOrient != 0)
                    {
                        fill.Width = w;
                        fill.Height = h * 0.3;
                        fill.Margin = new Thickness(0, (1 - phase) * h * 0.7, 0, 0);
                    }
                    else
                    {
                        fill.Width = w * 0.3;
                        fill.Height = h;
                        fill.Margin = new Thickness(phase * w * 0.7, 0, 0, 0);
                    }
                }
                else if (c.Prop.ProgressOrient != 0)
                {
                    fill.Width = w;
                    fill.Height = h * ratio;
                    fill.Margin = new Thickness(0, 0, 0, 0);
                }
                else
                {
                    fill.Width = w * ratio;
                    fill.Height = h;
                    fill.Margin = new Thickness(0, 0, 0, 0);
                }
                if (thumb.Source != null)
                {
                    double tw = Math.Max(8, U(c, 18));
                    double th = Math.Max(8, U(c, 18));
                    thumb.Width = tw;
                    thumb.Height = th;
                    thumb.Margin = c.Prop.ProgressOrient != 0
                        ? new Thickness(0, 0, 0, Math.Max(0, h * ratio - th / 2))
                        : new Thickness(Math.Max(0, w * ratio - tw / 2), 0, 0, 0);
                }
            };
            content.SizeChanged += delegate { layout(); };
            content.Dispatcher.BeginInvoke(new Action(layout), System.Windows.Threading.DispatcherPriority.Loaded);
            if (c.Prop.ProgressIndeterminate != 0)
            {
                DispatcherTimer marquee = new DispatcherTimer();
                marquee.Interval = TimeSpan.FromMilliseconds(30);
                marquee.Tick += delegate { layout(); };
                marquee.Start();
                content.Tag = marquee;
            }
            return root;
        }

        private static FrameworkElement BuildLoading(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            Grid root = new Grid();
            Border frame = new Border();
            if (c.Prop.LabelTransparent != 0)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.ClipToBounds = true;
            root.Children.Add(frame);

            Grid content = new Grid();
            frame.Child = content;

            double scale = c.Scale <= 0 ? 1.0 : c.Scale;
            double cw = Math.Max(1, (c.Rect.Right - c.Rect.Left) / scale);
            double ch = Math.Max(1, (c.Rect.Bottom - c.Rect.Top) / scale);
            double stroke = U(c, Math.Max(1, c.Prop.SpinWidth));
            double R = c.Prop.SpinRadius > 0 ? U(c, c.Prop.SpinRadius) : Math.Min(cw, ch) / 3.0;
            R = Math.Max(4, Math.Min(R, Math.Min(cw, ch) / 2.0 - stroke));
            double side = Math.Max(R * 2 + stroke * 2, Math.Min(cw, ch));
            double cx = side / 2;
            double cy = side / 2;

            Canvas spin = new Canvas();
            spin.Width = side;
            spin.Height = side;
            spin.HorizontalAlignment = HorizontalAlignment.Center;
            spin.VerticalAlignment = VerticalAlignment.Center;
            spin.RenderTransformOrigin = new Point(0, 0);
            RotateTransform rot = new RotateTransform(0, cx, cy);
            spin.RenderTransform = rot;
            c.SpinRotate = rot;

            int style = c.Prop.SpinStyle;
            if (style == 1)
            {
                for (int i = 0; i < 8; i++)
                {
                    double ang = i * Math.PI / 4.0;
                    double x = cx + Math.Cos(ang) * R;
                    double y = cy - Math.Sin(ang) * R;
                    double d = Math.Max(2, stroke * 2);
                    System.Windows.Shapes.Ellipse dot = new System.Windows.Shapes.Ellipse();
                    dot.Width = d;
                    dot.Height = d;
                    dot.Fill = new SolidColorBrush(fg);
                    dot.Opacity = 0.15 + 0.85 * (i / 7.0);
                    Canvas.SetLeft(dot, x - d / 2);
                    Canvas.SetTop(dot, y - d / 2);
                    spin.Children.Add(dot);
                }
            }
            else if (style == 2)
            {
                System.Windows.Shapes.Ellipse pulse = new System.Windows.Shapes.Ellipse();
                pulse.Width = R * 2;
                pulse.Height = R * 2;
                pulse.Stroke = new SolidColorBrush(fg);
                pulse.StrokeThickness = stroke;
                pulse.RenderTransformOrigin = new Point(0.5, 0.5);
                ScaleTransform st = new ScaleTransform(1, 1);
                pulse.RenderTransform = st;
                Canvas.SetLeft(pulse, cx - R);
                Canvas.SetTop(pulse, cy - R);
                spin.Children.Add(pulse);
                c.SpinPulse = st;

                System.Windows.Shapes.Ellipse core = new System.Windows.Shapes.Ellipse();
                core.Width = R * 2;
                core.Height = R * 2;
                core.Stroke = new SolidColorBrush(fg);
                core.StrokeThickness = stroke;
                core.Opacity = 0.35;
                Canvas.SetLeft(core, cx - R);
                Canvas.SetTop(core, cy - R);
                spin.Children.Add(core);
            }
            else
            {
                PathFigure fig = new PathFigure();
                fig.StartPoint = new Point(cx + R, cy);
                fig.Segments.Add(new ArcSegment(new Point(cx, cy - R),
                    new Size(R, R), 0, true, SweepDirection.Clockwise, true));
                PathGeometry geo = new PathGeometry();
                geo.Figures.Add(fig);
                System.Windows.Shapes.Path arc = new System.Windows.Shapes.Path();
                arc.Data = geo;
                arc.Stroke = new SolidColorBrush(fg);
                arc.StrokeThickness = stroke;
                arc.StrokeStartLineCap = PenLineCap.Round;
                arc.StrokeEndLineCap = PenLineCap.Round;
                arc.Fill = null;
                spin.Children.Add(arc);
            }

            content.Children.Add(spin);
            if (c.Prop.SpinAuto != 0 && c.Prop.SpinPlaying != 0)
                StartLoading(c);
            return root;
        }

        private static void StartLoading(Comp c)
        {
            if (c == null)
                return;
            double speed = Math.Max(30, Math.Min(3600, c.Prop.SpinSpeed));
            TimeSpan dur = TimeSpan.FromSeconds(Math.Max(0.15, 360.0 / speed));
            if (c.SpinRotate != null && c.Prop.SpinStyle != 2)
            {
                DoubleAnimation a = new DoubleAnimation(0, 360, dur);
                a.RepeatBehavior = RepeatBehavior.Forever;
                c.SpinRotate.BeginAnimation(RotateTransform.AngleProperty, a);
            }
            if (c.SpinPulse != null)
            {
                DoubleAnimation sx = new DoubleAnimation(0.55, 1.15, TimeSpan.FromMilliseconds(1100));
                sx.AutoReverse = true;
                sx.RepeatBehavior = RepeatBehavior.Forever;
                c.SpinPulse.BeginAnimation(ScaleTransform.ScaleXProperty, sx);
                DoubleAnimation sy = new DoubleAnimation(0.55, 1.15, TimeSpan.FromMilliseconds(1100));
                sy.AutoReverse = true;
                sy.RepeatBehavior = RepeatBehavior.Forever;
                c.SpinPulse.BeginAnimation(ScaleTransform.ScaleYProperty, sy);
            }
        }

        private static void StopLoading(Comp c)
        {
            if (c == null)
                return;
            if (c.SpinRotate != null)
                c.SpinRotate.BeginAnimation(RotateTransform.AngleProperty, null);
            if (c.SpinPulse != null)
            {
                c.SpinPulse.BeginAnimation(ScaleTransform.ScaleXProperty, null);
                c.SpinPulse.BeginAnimation(ScaleTransform.ScaleYProperty, null);
            }
        }

        private static FrameworkElement BuildListBox(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            Grid root = new Grid();
            Border frame = new Border();
            frame.Background = c.Prop.LabelTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            frame.ClipToBounds = true;
            root.Children.Add(frame);

            ListBox lb = new ListBox();
            lb.Background = Brushes.Transparent;
            lb.BorderThickness = new Thickness(0);
            lb.Padding = new Thickness(0);
            lb.Foreground = new SolidColorBrush(fg);
            lb.FontFamily = UiFont;
            lb.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            lb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            lb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            lb.IsEnabled = c.Prop.Enabled != 0;
            lb.IsSynchronizedWithCurrentItem = false;
            lb.SelectionMode = c.Prop.ListMulti != 0 ? SelectionMode.Extended : SelectionMode.Single;

            string items = Text.FromBytes(c.Prop.ListItems);
            string[] lines = items.Replace("\r", "").Split('\n');
            for (int i = 0; i < lines.Length; i++)
            {
                if (i == lines.Length - 1 && lines[i].Length == 0)
                    break;
                lb.Items.Add(lines[i]);
            }
            if (lb.Items.Count > 0)
            {
                int sel = Math.Max(-1, Math.Min(lb.Items.Count - 1, c.Prop.ListSelected));
                lb.SelectedIndex = sel;
            }

            lb.SelectionChanged += delegate
            {
                if (c.SuppressListEvent)
                    return;
                int idx = lb.SelectedIndex;
                string text = idx >= 0 && idx < lb.Items.Count ? (lb.Items[idx] as string) ?? "" : "";
                c.Prop.ListSelected = idx;
                Raise(c.Id, Const.EV_SELCHANGE, idx, text);
            };
            lb.Loaded += delegate
            {
                c.SuppressListEvent = true;
                if (lb.Items.Count > 0)
                    lb.SelectedIndex = Math.Max(-1, Math.Min(lb.Items.Count - 1, c.Prop.ListSelected));
                c.SuppressListEvent = false;
            };
            c.ListBox = lb;
            frame.Child = lb;
            return root;
        }

        internal sealed class ViewRow
        {
            public string[] Cells { get; set; }
            public string Text { get; set; }
        }

        private static FrameworkElement BuildListView(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            List<KeyValuePair<string, double>> cols = new List<KeyValuePair<string, double>>();
            string colText = Text.FromBytes(c.Prop.ViewColumns);
            foreach (string part in colText.Split(new char[] { ',', ';', '\n' }))
            {
                string s = part.Trim();
                if (s.Length == 0) continue;
                int colon = s.LastIndexOf(':');
                string name = colon > 0 ? s.Substring(0, colon).Trim() : s;
                double width = 120;
                if (colon > 0)
                    double.TryParse(s.Substring(colon + 1).Trim(), out width);
                if (width < 24) width = 24;
                cols.Add(new KeyValuePair<string, double>(name, width));
            }
            if (cols.Count == 0)
                cols.Add(new KeyValuePair<string, double>("项目", 240));

            // 列总宽超过组件宽度时按比例压缩，避免新增的列被裁到外面。
            double scale = c.Scale <= 0 ? 1.0 : c.Scale;
            double availW = Math.Max(40, (c.Rect.Right - c.Rect.Left) / scale -
                                          U(c, Math.Max(0, c.Prop.Padding)) * 2);
            double totalW = 0;
            for (int i = 0; i < cols.Count; i++) totalW += cols[i].Value;
            if (totalW > availW && totalW > 0)
            {
                double factor = availW / totalW;
                for (int i = 0; i < cols.Count; i++)
                    cols[i] = new KeyValuePair<string, double>(cols[i].Key,
                        Math.Max(24, cols[i].Value * factor));
            }

            bool details = c.Prop.ViewMode != 0;
            if (c.VirtualRows != null)
                return BuildVirtualListView(c, cols, details);
            Grid root = new Grid();
            Border frame = new Border();
            frame.Background = c.Prop.LabelTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            frame.ClipToBounds = true;
            root.Children.Add(frame);

            Grid content = new Grid();
            if (details)
            {
                content.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
                content.RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });
            }
            frame.Child = content;

            if (details)
            {
                Grid head = new Grid();
                head.Background = new SolidColorBrush(Color.FromArgb(24, fg.R, fg.G, fg.B));
                for (int i = 0; i < cols.Count; i++)
                {
                    head.ColumnDefinitions.Add(new ColumnDefinition
                    {
                        Width = new GridLength(U(c, cols[i].Value))
                    });
                    TextBlock h = new TextBlock();
                    h.Text = cols[i].Key;
                    h.FontFamily = UiFont;
                    h.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                    h.FontWeight = FontWeights.SemiBold;
                    h.Foreground = new SolidColorBrush(fg);
                    h.Padding = new Thickness(U(c, 4), U(c, 3), U(c, 4), U(c, 3));
                    Grid.SetColumn(h, i);
                    head.Children.Add(h);
                }
                Grid.SetRow(head, 0);
                content.Children.Add(head);
            }

            ListView lv = new ListView();
            Grid.SetRow(lv, details ? 1 : 0);
            lv.Background = Brushes.Transparent;
            lv.BorderThickness = new Thickness(0);
            lv.Padding = new Thickness(0);
            lv.Foreground = new SolidColorBrush(fg);
            lv.FontFamily = UiFont;
            lv.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            lv.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            lv.IsEnabled = c.Prop.Enabled != 0;
            lv.SelectionMode = c.Prop.ListMulti != 0 ? SelectionMode.Extended : SelectionMode.Single;
            lv.SetValue(ScrollViewer.HorizontalScrollBarVisibilityProperty, ScrollBarVisibility.Auto);
            lv.SetValue(ScrollViewer.VerticalScrollBarVisibilityProperty,
                c.Prop.ListScroll != 0 ? ScrollBarVisibility.Auto : ScrollBarVisibility.Disabled);

            string items = Text.FromBytes(c.Prop.ListItems);
            string[] lines = items.Replace("\r", "").Split('\n');
            for (int li = 0; li < lines.Length; li++)
            {
                if (li == lines.Length - 1 && lines[li].Length == 0) break;
                string[] cells = lines[li].Split('\t');
                FrameworkElement rowEl;
                if (details)
                {
                    Grid row = new Grid();
                    for (int i = 0; i < cols.Count; i++)
                    {
                        row.ColumnDefinitions.Add(new ColumnDefinition
                        {
                            Width = new GridLength(U(c, cols[i].Value))
                        });
                        TextBlock cell = new TextBlock();
                        cell.Text = i < cells.Length ? cells[i] : "";
                        cell.FontFamily = UiFont;
                        cell.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                        cell.Foreground = new SolidColorBrush(fg);
                        cell.Padding = new Thickness(U(c, 4), U(c, 2), U(c, 4), U(c, 2));
                        Grid.SetColumn(cell, i);
                        row.Children.Add(cell);
                    }
                    rowEl = row;
                }
                else
                {
                    TextBlock cell = new TextBlock();
                    cell.Text = lines[li].Replace("\t", "    ");
                    cell.FontFamily = UiFont;
                    cell.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                    cell.Foreground = new SolidColorBrush(fg);
                    cell.Padding = new Thickness(U(c, 4), U(c, 2), U(c, 4), U(c, 2));
                    rowEl = cell;
                }
                ListViewItem item = new ListViewItem();
                item.Content = rowEl;
                item.HorizontalContentAlignment = HorizontalAlignment.Stretch;
                item.Padding = new Thickness(0);
                lv.Items.Add(item);
            }

            if (lv.Items.Count > 0)
            {
                int sel = Math.Max(-1, Math.Min(lv.Items.Count - 1, c.Prop.ListSelected));
                lv.SelectedIndex = sel;
            }
            lv.SelectionChanged += delegate
            {
                if (c.SuppressListEvent)
                    return;
                int idx = lv.SelectedIndex;
                string text = idx >= 0 ? lines[idx].Replace("\t", " ") : "";
                c.Prop.ListSelected = idx;
                Raise(c.Id, Const.EV_SELCHANGE, idx, text);
            };
            lv.Loaded += delegate
            {
                c.SuppressListEvent = true;
                if (lv.Items.Count > 0)
                    lv.SelectedIndex = Math.Max(-1, Math.Min(lv.Items.Count - 1, c.Prop.ListSelected));
                c.SuppressListEvent = false;
            };
            c.ViewList = lv;
            content.Children.Add(lv);
            return root;
        }

        private static FrameworkElement BuildVirtualListView(Comp c,
            List<KeyValuePair<string, double>> cols, bool details)
        {
            string[] rows = c.VirtualRows;
            int header = (c.VirtualStructure == 1 && rows.Length > 0) ? 1 : 0;
            List<KeyValuePair<string, double>> specs =
                new List<KeyValuePair<string, double>>(cols);

            if (header != 0)
            {
                string[] heads = rows[0].Split('\t');
                for (int i = 0; i < heads.Length; i++)
                {
                    double w = i < cols.Count ? cols[i].Value : 120;
                    if (i < specs.Count)
                        specs[i] = new KeyValuePair<string, double>(heads[i], w);
                    else
                        specs.Add(new KeyValuePair<string, double>(heads[i], w));
                }
            }

            List<ViewRow> data = new List<ViewRow>(Math.Max(0, rows.Length - header));
            for (int i = header; i < rows.Length; i++)
            {
                if (rows[i].Length == 0 && i == rows.Length - 1) continue;
                string[] cells = c.VirtualStructure == 2
                    ? ParseCsvLine(rows[i])
                    : rows[i].Split('\t');
                ViewRow row = new ViewRow();
                row.Cells = cells;
                row.Text = string.Join("    ", cells);
                data.Add(row);            }

            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            Grid root = new Grid();
            Border frame = new Border();
            frame.Background = c.Prop.LabelTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            frame.ClipToBounds = true;
            root.Children.Add(frame);

            ListView lv = new ListView();
            lv.Background = Brushes.Transparent;
            lv.BorderThickness = new Thickness(0);
            lv.Padding = new Thickness(0);
            lv.Foreground = new SolidColorBrush(fg);
            lv.FontFamily = UiFont;
            lv.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            lv.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            lv.IsEnabled = c.Prop.Enabled != 0;
            lv.SelectionMode = c.Prop.ListMulti != 0 ? SelectionMode.Extended : SelectionMode.Single;
            VirtualizingStackPanel.SetIsVirtualizing(lv, true);
            VirtualizingStackPanel.SetVirtualizationMode(lv, VirtualizationMode.Recycling);
            ScrollViewer.SetCanContentScroll(lv, true);
            ScrollViewer.SetHorizontalScrollBarVisibility(lv, ScrollBarVisibility.Disabled);
            ScrollViewer.SetVerticalScrollBarVisibility(lv,
                c.Prop.ListScroll != 0 ? ScrollBarVisibility.Auto : ScrollBarVisibility.Disabled);

            if (details)
            {
                GridView gv = new GridView();
                for (int i = 0; i < specs.Count; i++)
                {
                    GridViewColumn col = new GridViewColumn();
                    col.Header = specs[i].Key;
                    col.Width = U(c, specs[i].Value);
                    col.DisplayMemberBinding = new Binding("Cells[" + i + "]");
                    gv.Columns.Add(col);
                }
                lv.View = gv;
            }
            else
            {
                lv.DisplayMemberPath = "Text";
            }
            lv.ItemsSource = data;

            if (lv.Items.Count > 0)
                lv.SelectedIndex = Math.Max(-1, Math.Min(lv.Items.Count - 1, c.Prop.ListSelected));
            lv.SelectionChanged += delegate
            {
                if (c.SuppressListEvent) return;
                int idx = lv.SelectedIndex;
                string text = idx >= 0 && idx < data.Count ? data[idx].Text : "";
                c.Prop.ListSelected = idx;
                Raise(c.Id, Const.EV_SELCHANGE, idx, text);
            };
            lv.Loaded += delegate
            {
                c.SuppressListEvent = true;
                if (lv.Items.Count > 0)
                    lv.SelectedIndex = Math.Max(-1, Math.Min(lv.Items.Count - 1, c.Prop.ListSelected));
                c.SuppressListEvent = false;
            };
            c.ViewList = lv;
            frame.Child = lv;
            return root;
        }

        private static string[] ParseCsvLine(string line)
        {
            List<string> cells = new List<string>();
            StringBuilder cur = new StringBuilder();
            bool quoted = false;
            for (int i = 0; i < line.Length; i++)
            {
                char ch = line[i];
                if (quoted)
                {
                    if (ch == '"')
                    {
                        if (i + 1 < line.Length && line[i + 1] == '"') { cur.Append('"'); i++; }
                        else quoted = false;
                    }
                    else cur.Append(ch);
                }
                else if (ch == '"') quoted = true;
                else if (ch == ',') { cells.Add(cur.ToString()); cur.Length = 0; }
                else cur.Append(ch);
            }
            cells.Add(cur.ToString());
            return cells.ToArray();
        }

        private static FrameworkElement BuildDataGrid(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            List<KeyValuePair<string, double>> cols = new List<KeyValuePair<string, double>>();
            string colText = Text.FromBytes(c.Prop.ViewColumns);
            foreach (string part in colText.Split(new char[] { ',', ';', '\n' }))
            {
                string s = part.Trim();
                if (s.Length == 0) continue;
                int colon = s.LastIndexOf(':');
                string name = colon > 0 ? s.Substring(0, colon).Trim() : s;
                double width = 120;
                if (colon > 0) double.TryParse(s.Substring(colon + 1).Trim(), out width);
                if (width < 24) width = 24;
                cols.Add(new KeyValuePair<string, double>(name, width));
            }
            if (cols.Count == 0)
                cols.Add(new KeyValuePair<string, double>("项目", 240));

            double scale = c.Scale <= 0 ? 1.0 : c.Scale;
            double availW = Math.Max(40, (c.Rect.Right - c.Rect.Left) / scale -
                                          U(c, Math.Max(0, c.Prop.Padding)) * 2);
            double totalW = 0;
            for (int i = 0; i < cols.Count; i++) totalW += cols[i].Value;
            if (totalW > availW && totalW > 0)
            {
                double factor = availW / totalW;
                for (int i = 0; i < cols.Count; i++)
                    cols[i] = new KeyValuePair<string, double>(cols[i].Key,
                        Math.Max(24, cols[i].Value * factor));
            }

            string[] rawRows;
            int header = 0;
            if (c.VirtualRows != null)
            {
                rawRows = c.VirtualRows;
                header = (c.VirtualStructure == 1 && rawRows.Length > 0) ? 1 : 0;
            }
            else
            {
                rawRows = Text.FromBytes(c.Prop.ListItems).Replace("\r", "").Split('\n');
            }

            List<ViewRow> data = new List<ViewRow>();
            for (int i = header; i < rawRows.Length; i++)
            {
                if (rawRows[i].Length == 0 && i == rawRows.Length - 1) continue;
                string[] cells = c.VirtualRows != null && c.VirtualStructure == 2
                    ? ParseCsvLine(rawRows[i])
                    : rawRows[i].Split('\t');
                ViewRow row = new ViewRow();
                row.Cells = cells;
                row.Text = string.Join("    ", cells);
                data.Add(row);
            }

            if (c.TableFilterCol >= 0 && !string.IsNullOrEmpty(c.TableFilterKey))
            {
                List<ViewRow> filtered = new List<ViewRow>();
                foreach (ViewRow row in data)
                {
                    string cell = c.TableFilterCol < row.Cells.Length ? row.Cells[c.TableFilterCol] : "";
                    bool hit;
                    if (c.TableFilterMode == 1) hit = cell == c.TableFilterKey;
                    else if (c.TableFilterMode == 2) hit = cell != c.TableFilterKey;
                    else if (c.TableFilterMode == 3) hit = cell.StartsWith(c.TableFilterKey);
                    else if (c.TableFilterMode == 4) hit = cell.EndsWith(c.TableFilterKey);
                    else hit = cell.IndexOf(c.TableFilterKey, StringComparison.OrdinalIgnoreCase) >= 0;
                    if (hit) filtered.Add(row);
                }
                data = filtered;
            }

            Grid root = new Grid();
            Border frame = new Border();
            frame.Background = c.Prop.LabelTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            frame.ClipToBounds = true;
            root.Children.Add(frame);

            DataGrid dg = new DataGrid();
            dg.AutoGenerateColumns = false;
            dg.IsReadOnly = c.Prop.TableEditable == 0;
            dg.CanUserAddRows = false;
            dg.CanUserDeleteRows = false;
            dg.CanUserResizeColumns = false;
            dg.HeadersVisibility = c.Prop.TableRowNo != 0
                ? DataGridHeadersVisibility.All
                : DataGridHeadersVisibility.Column;
            dg.GridLinesVisibility = DataGridGridLinesVisibility.Horizontal;
            dg.HorizontalGridLinesBrush = new SolidColorBrush(Color.FromArgb(36, fg.R, fg.G, fg.B));
            dg.VerticalGridLinesBrush = Brushes.Transparent;
            dg.Background = Brushes.Transparent;
            dg.BorderThickness = new Thickness(0);
            dg.RowBackground = Brushes.Transparent;
            dg.AlternationCount = 2;
            dg.AlternatingRowBackground = new SolidColorBrush(ColorOf(c.Prop.TableAltBg));
            dg.Foreground = new SolidColorBrush(fg);
            dg.FontFamily = UiFont;
            dg.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            dg.IsEnabled = c.Prop.Enabled != 0;
            VirtualizingStackPanel.SetIsVirtualizing(dg, true);
            VirtualizingStackPanel.SetVirtualizationMode(dg, VirtualizationMode.Recycling);

            int maxCells = cols.Count;
            for (int i = 0; i < data.Count; i++)
                if (data[i].Cells.Length > maxCells) maxCells = data[i].Cells.Length;
            for (int i = 0; i < maxCells; i++)
            {
                DataGridTextColumn col = new DataGridTextColumn();
                col.Header = i < cols.Count ? cols[i].Key : ("列" + (i + 1));
                col.Width = new DataGridLength(U(c, i < cols.Count ? cols[i].Value : 120));
                col.Binding = new Binding("Cells[" + i + "]");
                dg.Columns.Add(col);
            }
            dg.ItemsSource = data;
            dg.LoadingRow += delegate(object sender, DataGridRowEventArgs e)
            {
                if (c.Prop.TableRowNo != 0)
                    e.Row.Header = (e.Row.GetIndex() + 1).ToString();
            };
            dg.CellEditEnding += delegate(object sender, DataGridCellEditEndingEventArgs e)
            {
                if (e.Row.Item is ViewRow)
                {
                    ViewRow row = (ViewRow)e.Row.Item;
                    int ci = e.Column.DisplayIndex;
                    TextBox tb = e.EditingElement as TextBox;
                    if (tb != null && ci >= 0 && ci < row.Cells.Length)
                    {
                        row.Cells[ci] = tb.Text;
                        row.Text = string.Join("    ", row.Cells);
                    }
                }
            };
            if (data.Count > 0)
                dg.SelectedIndex = Math.Max(-1, Math.Min(data.Count - 1, c.Prop.ListSelected));
            dg.SelectionChanged += delegate
            {
                if (c.SuppressListEvent) return;
                int idx = dg.SelectedIndex;
                string text = idx >= 0 && idx < data.Count ? data[idx].Text : "";
                c.Prop.ListSelected = idx;
                Raise(c.Id, Const.EV_SELCHANGE, idx, text);
            };
            dg.Loaded += delegate
            {
                c.SuppressListEvent = true;
                if (data.Count > 0)
                    dg.SelectedIndex = Math.Max(-1, Math.Min(data.Count - 1, c.Prop.ListSelected));
                c.SuppressListEvent = false;
            };
            frame.Child = dg;
            return root;
        }

        private static FrameworkElement BuildTreeView(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            Grid root = new Grid();
            Border frame = new Border();
            frame.Background = c.Prop.LabelTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            frame.ClipToBounds = true;
            root.Children.Add(frame);

            TreeView tv = new TreeView();
            tv.Background = Brushes.Transparent;
            tv.BorderThickness = new Thickness(0);
            tv.Foreground = new SolidColorBrush(fg);
            tv.FontFamily = UiFont;
            tv.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            tv.Padding = new Thickness(0);
            tv.IsEnabled = c.Prop.Enabled != 0;

            string items = Text.FromBytes(c.Prop.ListItems).Replace("\r", "");
            string[] lines = items.Split('\n');
            List<TreeViewItem> flat = new List<TreeViewItem>();
            List<int> depthStack = new List<int>();
            List<TreeViewItem> itemStack = new List<TreeViewItem>();
            for (int i = 0; i < lines.Length; i++)
            {
                string line = lines[i];
                if (line.Length == 0 && i == lines.Length - 1) break;
                int depth = 0;
                int p = 0;
                while (p < line.Length && (line[p] == '\t' || line[p] == ' '))
                {
                    if (line[p] == '\t') depth++;
                    else depth += (p + 1 < line.Length && line[p + 1] == ' ') ? 0 : 1;
                    p++;
                }
                depth = Math.Max(0, depth);
                TreeViewItem node = new TreeViewItem();
                node.Header = line.Substring(p);
                node.IsExpanded = true;
                node.Tag = flat.Count;
                while (itemStack.Count > depth) itemStack.RemoveAt(itemStack.Count - 1);
                if (itemStack.Count > 0)
                    itemStack[itemStack.Count - 1].Items.Add(node);
                else
                    tv.Items.Add(node);
                if (itemStack.Count == depth)
                    itemStack.Add(node);
                else
                    itemStack[depth] = node;
                flat.Add(node);
            }

            if (flat.Count > 0)
            {
                int sel = Math.Max(-1, Math.Min(flat.Count - 1, c.Prop.ListSelected));
                if (sel >= 0) flat[sel].IsSelected = true;
            }
            tv.SelectedItemChanged += delegate(object sender, RoutedPropertyChangedEventArgs<object> e)
            {
                if (c.SuppressListEvent) return;
                TreeViewItem node = e.NewValue as TreeViewItem;
                if (node == null || !(node.Tag is int)) return;
                int idx = (int)node.Tag;
                c.Prop.ListSelected = idx;
                Raise(c.Id, Const.EV_SELCHANGE, idx, node.Header == null ? "" : node.Header.ToString());
            };
            tv.Loaded += delegate { c.SuppressListEvent = false; };
            frame.Child = tv;
            return root;
        }

        private static FrameworkElement BuildStatusBar(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            Grid root = new Grid();
            Border frame = new Border();
            frame.Background = c.Prop.LabelTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            frame.ClipToBounds = true;
            root.Children.Add(frame);

            Grid content = new Grid();
            content.ColumnDefinitions.Add(new ColumnDefinition());
            content.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            content.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            frame.Child = content;

            TextBlock left = new TextBlock();
            left.Text = Text.FromBytes(c.Prop.Text);
            left.FontFamily = UiFont;
            left.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            ApplyTextFont(c, left, U(c, Math.Max(6, c.Prop.FontSize)));
            left.Foreground = new SolidColorBrush(fg);
            left.VerticalAlignment = VerticalAlignment.Center;
            left.TextTrimming = TextTrimming.CharacterEllipsis;
            left.TextAlignment = c.Prop.TextAlign == 1 ? TextAlignment.Center
                               : c.Prop.TextAlign == 2 ? TextAlignment.Right
                               : TextAlignment.Left;
            Grid.SetColumn(left, 0);
            content.Children.Add(left);

            string rightText = Text.FromBytes(c.Prop.StatusRight);
            if (!string.IsNullOrEmpty(rightText))
            {
                Border sep = new Border();
                sep.Width = U(c, 1);
                sep.Margin = new Thickness(U(c, 8), U(c, 2), U(c, 8), U(c, 2));
                sep.Background = new SolidColorBrush(Mix(bd, bg, 0.4));
                Grid.SetColumn(sep, 1);
                content.Children.Add(sep);

                TextBlock right = new TextBlock();
                right.Text = rightText;
                right.FontFamily = UiFont;
                right.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                ApplyTextFont(c, right, U(c, Math.Max(6, c.Prop.FontSize)));
                right.Foreground = new SolidColorBrush(fg);
                right.VerticalAlignment = VerticalAlignment.Center;
                right.TextAlignment = TextAlignment.Right;
                right.Margin = new Thickness(U(c, 4), 0, 0, 0);
                right.Padding = new Thickness(U(c, 4), 0, 0, 0);
                Grid.SetColumn(right, 2);
                content.Children.Add(right);
            }

            if (c.Prop.Enabled != 0)
            {
                frame.MouseLeftButtonUp += delegate
                {
                    Raise(c.Id, Const.EV_CLICK, 0, "");
                };
            }
            return root;
        }

        private static FrameworkElement BuildShape(Comp c)
        {
            Color fill = ColorOf(c.Prop.ShapeFill);
            Color stroke = ColorOf(c.Prop.ShapeStroke);
            double opacity = Math.Max(0, Math.Min(100, c.Prop.ShapeOpacity)) / 100.0;
            Brush fillBrush = opacity <= 0
                ? Brushes.Transparent
                : new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), fill.R, fill.G, fill.B));
            Brush strokeBrush = new SolidColorBrush(stroke);
            double strokeWidth = U(c, Math.Max(0, c.Prop.ShapeStrokeWidth));

            System.Windows.Shapes.Shape shape;
            if (c.Prop.ShapeType == 1)
            {
                shape = new System.Windows.Shapes.Ellipse();
            }
            else if (c.Prop.ShapeType == 2)
            {
                System.Windows.Shapes.Line line = new System.Windows.Shapes.Line();
                line.X1 = 0;
                line.Y1 = 0;
                if (c.Prop.ShapeLineDir == 1)
                {
                    line.X2 = 0;
                    line.Y2 = 1;
                }
                else if (c.Prop.ShapeLineDir == 2)
                {
                    line.X2 = 1;
                    line.Y2 = 1;
                }
                else
                {
                    line.X2 = 1;
                    line.Y2 = 0;
                }
                line.Stretch = Stretch.Fill;
                shape = line;
            }
            else if (c.Prop.ShapeType == 3)
            {
                System.Windows.Shapes.Path path = new System.Windows.Shapes.Path();
                string data = Text.FromBytes(c.Prop.ShapePath);
                try
                {
                    path.Data = string.IsNullOrEmpty(data) ? null : Geometry.Parse(data);
                }
                catch
                {
                    path.Data = new RectangleGeometry(new Rect(0, 0, 1, 1));
                }
                path.Stretch = Stretch.Fill;
                shape = path;
            }
            else
            {
                System.Windows.Shapes.Rectangle rect = new System.Windows.Shapes.Rectangle();
                rect.RadiusX = U(c, Math.Max(0, c.Prop.Radius));
                rect.RadiusY = rect.RadiusX;
                shape = rect;
            }

            shape.Fill = c.Prop.ShapeType == 2 ? Brushes.Transparent : fillBrush;
            shape.Stroke = strokeWidth > 0 ? strokeBrush : Brushes.Transparent;
            shape.StrokeThickness = strokeWidth;
            shape.Stretch = c.Prop.ShapeType == 2 || c.Prop.ShapeType == 3
                ? Stretch.Fill : Stretch.Fill;
            shape.Cursor = Cursors.Hand;

            Grid root = new Grid();
            root.Children.Add(shape);
            root.MouseLeftButtonUp += delegate
            {
                Raise(c.Id, Const.EV_CLICK, 0, "");
            };
            return root;
        }

        private static FrameworkElement BuildToolbar(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            Border frame = new Border();
            frame.Background = c.Prop.LabelTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            frame.ClipToBounds = true;

            bool vertical = c.Prop.ToolOrient != 0;
            StackPanel panel = new StackPanel();
            panel.Orientation = vertical ? Orientation.Vertical : Orientation.Horizontal;
            panel.VerticalAlignment = vertical ? VerticalAlignment.Top : VerticalAlignment.Center;
            frame.Child = panel;

            List<MenuEntry> entries = ParseMenuTree(Text.FromBytes(c.Prop.Text));
            for (int i = 0; i < entries.Count; i++)
            {
                int index = i;
                MenuEntry entry = entries[i];
                double spacing = U(c, Math.Max(0, c.Prop.ToolSpacing));
                if (!vertical)
                    spacing = 0;

                if (entry.IsSeparator)
                {
                    Border sep = new Border();
                    if (vertical)
                    {
                        sep.Height = U(c, 1);
                        sep.HorizontalAlignment = HorizontalAlignment.Stretch;
                        sep.Margin = new Thickness(0, spacing, 0, spacing);
                    }
                    else
                    {
                        sep.Width = U(c, 1);
                        sep.VerticalAlignment = VerticalAlignment.Stretch;
                        sep.Margin = new Thickness(spacing, 0, spacing, 0);
                    }
                    sep.Background = new SolidColorBrush(Mix(bd, bg, 0.4));
                    panel.Children.Add(sep);
                    continue;
                }

                Border button = new Border();
                button.Padding = new Thickness(U(c, 8), U(c, 4), U(c, 8), U(c, 4));
                button.Margin = vertical
                    ? new Thickness(0, 0, 0, spacing)
                    : new Thickness(0, 0, U(c, Math.Max(0, c.Prop.ToolSpacing)), 0);
                button.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
                button.Background = Brushes.Transparent;
                button.Cursor = entry.Enabled ? Cursors.Hand : Cursors.Arrow;
                button.ToolTip = entry.Text;
                if (!entry.Enabled)
                    button.Opacity = 0.45;

                StackPanel content = new StackPanel();
                content.Orientation = vertical ? Orientation.Horizontal : Orientation.Vertical;
                content.HorizontalAlignment = HorizontalAlignment.Center;
                content.VerticalAlignment = VerticalAlignment.Center;

                if (!string.IsNullOrEmpty(entry.IconPath))
                {
                    Border icon = new Border();
                    double size = U(c, Math.Max(8, c.Prop.ToolIconSize));
                    icon.Width = size;
                    icon.Height = size;
                    icon.Margin = vertical ? new Thickness(0, 0, U(c, 6), 0) : new Thickness(0, 0, 0, U(c, 2));
                    icon.Background = LoadImageBrush(entry.IconPath, 1);
                    content.Children.Add(icon);
                }

                if (c.Prop.ToolShowText != 0 || string.IsNullOrEmpty(entry.IconPath))
                {
                    StackPanel textLine = new StackPanel();
                    textLine.Orientation = Orientation.Horizontal;
                    textLine.HorizontalAlignment = HorizontalAlignment.Center;

                    if (entry.Checked)
                    {
                        TextBlock check = new TextBlock();
                        check.Text = "\u2713";
                        check.FontFamily = UiFont;
                        check.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                        check.Foreground = new SolidColorBrush(fg);
                        check.VerticalAlignment = VerticalAlignment.Center;
                        check.Margin = new Thickness(0, 0, U(c, 3), 0);
                        textLine.Children.Add(check);
                    }

                    TextBlock text = new TextBlock();
                    text.Text = entry.Text;
                    text.FontFamily = UiFont;
                    text.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                    ApplyTextFont(c, text, U(c, Math.Max(6, c.Prop.FontSize)));
                    text.Foreground = new SolidColorBrush(entry.Enabled ? fg : Mix(fg, bg, 55));
                    text.VerticalAlignment = VerticalAlignment.Center;
                    text.HorizontalAlignment = HorizontalAlignment.Center;
                    textLine.Children.Add(text);
                    content.Children.Add(textLine);
                }
                else if (entry.Checked)
                {
                    TextBlock check = new TextBlock();
                    check.Text = "\u2713";
                    check.FontFamily = UiFont;
                    check.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
                    check.Foreground = new SolidColorBrush(fg);
                    check.HorizontalAlignment = HorizontalAlignment.Center;
                    content.Children.Add(check);
                }

                button.Child = content;
                if (entry.Enabled)
                {
                    button.MouseEnter += delegate
                    {
                        button.Background = new SolidColorBrush(Color.FromRgb(229, 241, 251));
                    };
                    button.MouseLeave += delegate { button.Background = Brushes.Transparent; };
                }
                string itemText = entry.Text;
                button.MouseLeftButtonUp += delegate
                {
                    if (!entry.Enabled)
                        return;
                    Raise(c.Id, Const.EV_MENU, index, itemText);
                };
                panel.Children.Add(button);
            }
            return frame;
        }

        private static FrameworkElement BuildNotify(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            Color accent = c.Prop.NotifyType == 1 ? Color.FromRgb(46, 139, 87)
                         : c.Prop.NotifyType == 2 ? Color.FromRgb(230, 150, 30)
                         : c.Prop.NotifyType == 3 ? Color.FromRgb(210, 60, 60)
                         : Color.FromRgb(30, 111, 184);

            Border frame = new Border();
            frame.Background = c.Prop.LabelTransparent != 0
                ? Brushes.Transparent
                : new SolidColorBrush(bg);
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            frame.ClipToBounds = true;
            frame.Cursor = Cursors.Hand;

            Grid content = new Grid();
            content.ColumnDefinitions.Add(new ColumnDefinition());
            content.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            frame.Child = content;

            StackPanel info = new StackPanel();
            info.Orientation = Orientation.Horizontal;
            Grid.SetColumn(info, 0);
            content.Children.Add(info);

            Border icon = new Border();
            icon.Width = U(c, 22);
            icon.Height = U(c, 22);
            icon.CornerRadius = new CornerRadius(U(c, 4));
            icon.Margin = new Thickness(0, U(c, 1), U(c, 10), 0);
            string iconPath = Text.FromBytes(c.Prop.NotifyIcon);
            if (!string.IsNullOrEmpty(iconPath))
                icon.Background = LoadImageBrush(iconPath, 1);
            else
            {
                icon.Background = new SolidColorBrush(accent);
                TextBlock glyph = new TextBlock();
                glyph.Text = c.Prop.NotifyType == 1 ? "\u2713"
                           : c.Prop.NotifyType == 2 ? "!"
                           : c.Prop.NotifyType == 3 ? "\u00D7" : "i";
                glyph.Foreground = Brushes.White;
                glyph.FontFamily = UiFont;
                glyph.FontSize = U(c, 14);
                glyph.FontWeight = FontWeights.Bold;
                glyph.HorizontalAlignment = HorizontalAlignment.Center;
                glyph.VerticalAlignment = VerticalAlignment.Center;
                icon.Child = glyph;
            }
            info.Children.Add(icon);

            StackPanel texts = new StackPanel();
            texts.VerticalAlignment = VerticalAlignment.Center;
            TextBlock title = new TextBlock();
            title.Text = Text.FromBytes(c.Prop.Title);
            title.FontFamily = UiFont;
            title.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            title.FontWeight = FontWeights.Bold;
            title.Foreground = new SolidColorBrush(fg);
            title.TextTrimming = TextTrimming.CharacterEllipsis;
            title.TextAlignment = c.Prop.TextAlign == 1 ? TextAlignment.Center
                               : c.Prop.TextAlign == 2 ? TextAlignment.Right
                               : TextAlignment.Left;
            texts.Children.Add(title);

            TextBlock body = new TextBlock();
            body.Text = Text.FromBytes(c.Prop.Text);
            body.FontFamily = UiFont;
            body.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            ApplyTextFont(c, body, U(c, Math.Max(6, c.Prop.FontSize)));
            body.Foreground = new SolidColorBrush(Mix(fg, bg, 15));
            body.TextWrapping = TextWrapping.Wrap;
            body.TextTrimming = TextTrimming.CharacterEllipsis;
            body.Margin = new Thickness(0, U(c, 2), 0, 0);
            texts.Children.Add(body);
            info.Children.Add(texts);

            if (c.Prop.NotifyClosable != 0)
            {
                Button close = new Button();
                close.Content = "\u00D7";
                close.Width = U(c, 24);
                close.Height = U(c, 24);
                close.Margin = new Thickness(U(c, 6), 0, 0, 0);
                close.Padding = new Thickness(0);
                close.Background = Brushes.Transparent;
                close.BorderThickness = new Thickness(0);
                close.Foreground = new SolidColorBrush(Mix(fg, bg, 35));
                close.FontFamily = UiFont;
                close.FontSize = U(c, 16);
                close.VerticalAlignment = VerticalAlignment.Top;
                close.Cursor = Cursors.Hand;
                close.Click += delegate(object s, RoutedEventArgs e)
                {
                    e.Handled = true;
                    Raise(c.Id, Const.EV_CLOSE, 0, "");
                };
                Grid.SetColumn(close, 1);
                content.Children.Add(close);
            }

            frame.MouseLeftButtonUp += delegate
            {
                Raise(c.Id, Const.EV_CLICK, 0, "");
            };
            return frame;
        }

        private static FrameworkElement BuildPager(Comp c)
        {
            int size = c.Prop.PagerSize > 0 ? c.Prop.PagerSize : 20;
            int pages = c.Prop.PagerMode != 0
                ? c.Prop.PagerPages
                : (c.Prop.PagerTotal > 0 ? (c.Prop.PagerTotal + size - 1) / size : 0);
            int page = Math.Max(0, pages > 0 ? Math.Min(pages - 1, c.Prop.PagerPage) : c.Prop.PagerPage);

            Border frame = new Border();
            frame.Background = new SolidColorBrush(ColorOf(c.Prop.Bg));
            frame.CornerRadius = new CornerRadius(U(c, c.Prop.Radius));
            frame.Padding = new Thickness(U(c, 4));
            StackPanel row = new StackPanel();
            row.Orientation = Orientation.Horizontal;
            row.VerticalAlignment = VerticalAlignment.Center;
            Button prev = new Button();
            prev.Content = "上一页";
            prev.Width = U(c, 64);
            prev.FontFamily = UiFont;
            prev.FontSize = U(c, Math.Max(8, c.Prop.FontSize));
            Button next = new Button();
            next.Content = "下一页";
            next.Width = U(c, 64);
            next.FontFamily = UiFont;
            next.FontSize = U(c, Math.Max(8, c.Prop.FontSize));
            TextBlock info = new TextBlock();
            info.Margin = new Thickness(U(c, 8), 0, U(c, 8), 0);
            info.VerticalAlignment = VerticalAlignment.Center;
            info.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            info.FontSize = U(c, Math.Max(8, c.Prop.FontSize));
            info.Text = pages > 0 ? ("第 " + (page + 1) + " / " + pages + " 页") : "第 1 页";
            prev.IsEnabled = page > 0;
            next.IsEnabled = pages == 0 || page + 1 < pages;
            prev.Click += delegate
            {
                if (c.Prop.PagerPage > 0)
                {
                    c.Prop.PagerPage--;
                    Raise(c.Id, Const.EV_SELCHANGE, c.Prop.PagerPage, "");
                    RebuildChild(c);
                }
            };
            next.Click += delegate
            {
                c.Prop.PagerPage++;
                Raise(c.Id, Const.EV_SELCHANGE, c.Prop.PagerPage, "");
                RebuildChild(c);
            };
            row.Children.Add(prev);
            row.Children.Add(info);
            row.Children.Add(next);
            frame.Child = row;
            return frame;
        }

        private static string TrimPath(string path)
        {
            return string.IsNullOrEmpty(path) ? string.Empty : path.Trim().Trim('"');
        }

        private static FrameworkElement BuildImage(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();
            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            if (c.Prop.LabelFrost != 0)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (c.Prop.LabelTransparent != 0)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.ClipToBounds = true;
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            Grid content = new Grid();
            frame.Child = content;

            Image image = new Image();
            image.Stretch = c.Prop.ImageMode == 1 ? Stretch.Uniform
                          : c.Prop.ImageMode == 2 ? Stretch.None : Stretch.Fill;
            // Uniform/Fill 必须让它填满可用区域，否则图片会按像素原尺寸测量，
            // 在 200% DPI 下就只显示左上角一块。
            image.HorizontalAlignment = c.Prop.ImageMode == 2
                ? HorizontalAlignment.Center : HorizontalAlignment.Stretch;
            image.VerticalAlignment = c.Prop.ImageMode == 2
                ? VerticalAlignment.Center : VerticalAlignment.Stretch;
            content.Children.Add(image);

            System.Windows.Shapes.Rectangle tiled = new System.Windows.Shapes.Rectangle();
            tiled.Visibility = Visibility.Collapsed;
            content.Children.Add(tiled);

            TextBlock status = new TextBlock();
            status.Text = "加载中…";
            status.HorizontalAlignment = HorizontalAlignment.Center;
            status.VerticalAlignment = VerticalAlignment.Center;
            status.TextWrapping = TextWrapping.Wrap;
            status.TextAlignment = TextAlignment.Center;
            status.Margin = new Thickness(4);
            status.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            status.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            content.Children.Add(status);

            Action<AnimatedImage> apply = delegate(AnimatedImage anim)
            {
                if (anim == null || anim.Frames.Count == 0)
                {
                    status.Text = string.IsNullOrEmpty(anim != null ? anim.Error : null)
                        ? "无图片" : "加载失败：" + anim.Error;
                    Raise(c.Id, Const.EV_LOAD, 0, null);
                    return;
                }
                Raise(c.Id, Const.EV_LOAD, 1, null);
                status.Visibility = Visibility.Collapsed;
                if (c.Prop.ImageMode == 3)
                {
                    ImageBrush brush = new ImageBrush(anim.Frames[0]);
                    brush.Stretch = Stretch.UniformToFill;
                    brush.TileMode = TileMode.Tile;
                    brush.ViewportUnits = BrushMappingMode.Absolute;
                    brush.Viewport = new Rect(0, 0, Math.Max(8, anim.Frames[0].PixelWidth),
                                              Math.Max(8, anim.Frames[0].PixelHeight));
                    tiled.Fill = brush;
                    tiled.Visibility = Visibility.Visible;
                    if (anim.Frames.Count > 1)
                    {
                        int i = 0;
                        DispatcherTimer timer = new DispatcherTimer();
                        timer.Interval = anim.FrameDelay > TimeSpan.Zero ? anim.FrameDelay
                                                                         : TimeSpan.FromMilliseconds(100);
                        timer.Tick += delegate
                        {
                            i = (i + 1) % anim.Frames.Count;
                            brush.ImageSource = anim.Frames[i];
                        };
                        timer.Start();
                        tiled.Tag = timer;
                    }
                }
                else
                {
                    image.Source = anim.Frames[0];
                    if (anim.Frames.Count > 1)
                    {
                        int i = 0;
                        DispatcherTimer timer = new DispatcherTimer();
                        timer.Interval = anim.FrameDelay > TimeSpan.Zero ? anim.FrameDelay
                                                                         : TimeSpan.FromMilliseconds(100);
                        timer.Tick += delegate
                        {
                            i = (i + 1) % anim.Frames.Count;
                            image.Source = anim.Frames[i];
                        };
                        timer.Start();
                        image.Tag = timer;
                    }
                }
            };

            string source = TrimPath(Text.FromBytes(c.Prop.ImageSource));
            string animName = TrimPath(Text.FromBytes(c.Prop.ImageAnim));
            if (source.Length == 0)
                status.Text = "未设置图片";
            else
                ImageSourceLoader.Load(source, apply, animName);

            content.MouseLeftButtonUp += delegate { Raise(c.Id, Const.EV_CLICK, 0, null); };
            return root;
        }

        private static FrameworkElement BuildLink(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            Color visited = ColorOf(c.Prop.LinkVisited);
            Color hover = ColorOf(c.Prop.LinkHover);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();
            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            if (c.Prop.LabelFrost != 0)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (c.Prop.LabelTransparent != 0)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            TextBlock tb = new TextBlock();
            tb.VerticalAlignment = VerticalAlignment.Center;
            tb.HorizontalAlignment = HorizontalAlignment.Stretch;
            switch (c.Prop.TextAlign)
            {
                case 0: tb.TextAlignment = TextAlignment.Left; break;
                case 2: tb.TextAlignment = TextAlignment.Right; break;
                default: tb.TextAlignment = TextAlignment.Center; break;
            }
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                tb.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { tb.FontFamily = UiFont; }
            tb.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            tb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            tb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            tb.Foreground = new SolidColorBrush(fg);

            Hyperlink link = new Hyperlink();
            link.Inlines.Add(new Run(Text.FromBytes(c.Prop.Text)));
            link.Foreground = new SolidColorBrush(c.Prop.Enabled != 0 ? fg : Color.FromRgb(150, 150, 150));
            link.IsEnabled = c.Prop.Enabled != 0;
            link.TextDecorations = c.Prop.FontUnderline != 0 ? TextDecorations.Underline : null;
            link.MouseEnter += delegate { link.Foreground = new SolidColorBrush(hover); };
            link.MouseLeave += delegate { link.Foreground = new SolidColorBrush(fg); };
            link.Click += delegate
            {
                string url = TrimPath(Text.FromBytes(c.Prop.LinkUrl));
                if (string.IsNullOrEmpty(url))
                    url = TrimPath(Text.FromBytes(c.Prop.Text));
                link.Foreground = new SolidColorBrush(visited);
                if (!string.IsNullOrEmpty(url))
                {
                    try
                    {
                        System.Diagnostics.Process.Start(new System.Diagnostics.ProcessStartInfo(url)
                        {
                            UseShellExecute = true
                        });
                    }
                    catch { }
                }
                Raise(c.Id, Const.EV_CLICK, 0, url);
            };
            tb.Inlines.Add(link);
            frame.Child = tb;
            return root;
        }

        private static FrameworkElement BuildDate(Comp c)
        {
            DatePicker picker = new DatePicker();
            picker.SelectedDateFormat = DatePickerFormat.Short;
            picker.IsTodayHighlighted = true;
            if (c.Prop.LabelFrost != 0)
            {
                picker.Background = Brushes.Transparent;
                picker.BorderBrush = Brushes.Transparent;
                // DatePicker 内部的 DatePickerTextBox 默认是不透明白底，会挡住磨砂快照。
                Style tbStyle = new Style(typeof(DatePickerTextBox));
                tbStyle.Setters.Add(new Setter(Control.BackgroundProperty, Brushes.Transparent));
                tbStyle.Setters.Add(new Setter(Control.BorderThicknessProperty, new Thickness(0)));
                picker.Resources.Add(typeof(DatePickerTextBox), tbStyle);

                // 下拉日历本身是一个 Popup，无法直接模糊主窗口；这里用半透明玻璃底色。
                Style calStyle = new Style(typeof(Calendar));
                calStyle.Setters.Add(new Setter(Control.BackgroundProperty,
                    new SolidColorBrush(Color.FromArgb(205, 255, 255, 255))));
                calStyle.Setters.Add(new Setter(Control.BorderBrushProperty,
                    new SolidColorBrush(Color.FromArgb(160, 180, 180, 180))));
                calStyle.Setters.Add(new Setter(Control.BorderThicknessProperty, new Thickness(1)));
                picker.CalendarStyle = calStyle;
            }
            DateTime value, min, max;
            if (DateTime.TryParse(Text.FromBytes(c.Prop.DateText), out value))
                picker.SelectedDate = value;
            if (DateTime.TryParse(Text.FromBytes(c.Prop.DateMin), out min))
                picker.DisplayDateStart = min;
            if (DateTime.TryParse(Text.FromBytes(c.Prop.DateMax), out max))
                picker.DisplayDateEnd = max;
            bool suppress = true;
            picker.SelectedDateChanged += delegate
            {
                if (suppress) return;
                string s = picker.SelectedDate.HasValue
                    ? picker.SelectedDate.Value.ToString("yyyy-MM-dd") : "";
                Raise(c.Id, Const.EV_TEXT, 0, s);
            };
            suppress = false;
            c.DateBox = picker;
            return picker;
        }

        private static FrameworkElement BuildCalendar(Comp c)
        {
            Grid host = new Grid();
            bool showWeek = c.Prop.CalShowWeek != 0;
            // 周数列按“物理像素”算，再换算成当前 DPI 下的逻辑单位，避免高 DPI 时挤掉日列。
            double weekW = showWeek ? U(c, 30) : 0;
            host.ColumnDefinitions.Add(new ColumnDefinition
            {
                Width = showWeek ? new GridLength(weekW) : new GridLength(0)
            });
            host.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

            Calendar cal = new Calendar();
            cal.SelectionMode = c.Prop.CalMode == 1 ? CalendarSelectionMode.SingleRange
                             : c.Prop.CalMode == 2 ? CalendarSelectionMode.MultipleRange
                             : CalendarSelectionMode.SingleDate;
            cal.IsTodayHighlighted = c.Prop.CalShowToday != 0;
            cal.Background = new SolidColorBrush(ColorOf(c.Prop.Bg));
            cal.BorderBrush = new SolidColorBrush(ColorOf(c.Prop.Border));
            cal.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));

            if (c.Prop.LabelFrost != 0)
            {
                // 磨砂：Calendar 自身和内部 CalendarItem 的白底都要透明，才能看到快照。
                cal.Background = Brushes.Transparent;
                cal.BorderBrush = Brushes.Transparent;
                Style itemStyle = new Style(typeof(CalendarItem));
                itemStyle.Setters.Add(new Setter(Control.BackgroundProperty, Brushes.Transparent));
                itemStyle.Setters.Add(new Setter(Control.BorderBrushProperty, Brushes.Transparent));
                cal.Resources.Add(typeof(CalendarItem), itemStyle);
            }

            DateTime min, max, value;
            if (DateTime.TryParse(Text.FromBytes(c.Prop.CalMin), out min))
                cal.DisplayDateStart = min;
            if (DateTime.TryParse(Text.FromBytes(c.Prop.CalMax), out max))
                cal.DisplayDateEnd = max;
            if (DateTime.TryParse(Text.FromBytes(c.Prop.CalDate), out value))
            {
                try
                {
                    cal.DisplayDate = value;
                    cal.SelectedDate = value;
                }
                catch (Exception ex)
                {
                    Bridge.Log("calendar date: " + ex.Message);
                }
            }

            bool suppress = true;
            cal.SelectedDatesChanged += delegate
            {
                if (suppress) return;
                string s = PrimaryCalendarDate(cal);
                CopyString(ref c.Prop.CalDate, s);
                Raise(c.Id, Const.EV_TEXT, 0, s);
            };
            suppress = false;

            Canvas overlay = new Canvas();
            overlay.IsHitTestVisible = false;
            Grid.SetColumnSpan(overlay, 2);

            // Calendar 的日按钮是固定尺寸，组件较小时会把右侧几列裁掉；用 Viewbox 等比缩放铺满。
            Viewbox fit = new Viewbox();
            fit.Stretch = Stretch.Uniform;
            fit.StretchDirection = StretchDirection.Both;
            fit.Child = cal;
            Grid.SetColumn(fit, 1);
            host.Children.Add(fit);
            host.Children.Add(overlay);

            if (showWeek)
            {
                Action updateWeek = delegate
                {
                    overlay.Children.Clear();
                    if (cal.DisplayMode != CalendarMode.Month)
                        return;
                    FrameworkElement monthView = FindNamedChild(cal, "PART_MonthView") as FrameworkElement;
                    if (monthView == null || monthView.ActualHeight <= 0)
                        return;
                    try
                    {
                        // Viewbox 会等比缩放并居中：monthView 的位置用 TransformToVisual 取真实值，
                        // 行高按缩放比例换算（monthView 的布局尺寸是缩放前的）。
                        double cw = Math.Max(1, cal.ActualWidth);
                        double ch = Math.Max(1, cal.ActualHeight);
                        double scale = Math.Min(fit.ActualWidth / cw, fit.ActualHeight / ch);
                        if (scale <= 0 || scale > 4) scale = 1;
                        Point origin = monthView.TransformToVisual(overlay).Transform(new Point(0, 0));
                        double rowH = monthView.ActualHeight / 7.0 * scale;
                        DateTime display = cal.DisplayDate;
                        DateTime first = new DateTime(display.Year, display.Month, 1);
                        int lead = ((int)first.DayOfWeek + 6) % 7;
                        DateTime monday = first.AddDays(-lead);
                        for (int r = 0; r < 6; r++)
                        {
                            TextBlock tb = new TextBlock();
                            tb.Text = IsoWeekNumber(monday.AddDays(r * 7)).ToString();
                            tb.FontSize = Math.Max(6, U(c, 11));
                            tb.Foreground = new SolidColorBrush(Color.FromRgb(128, 128, 128));
                            tb.Measure(new Size(double.PositiveInfinity, double.PositiveInfinity));
                            Canvas.SetLeft(tb, Math.Max(1, weekW / 2 - tb.DesiredSize.Width / 2));
                            Canvas.SetTop(tb, origin.Y + (r + 1) * rowH +
                                             (rowH - tb.DesiredSize.Height) / 2);
                            overlay.Children.Add(tb);
                        }
                    }
                    catch (Exception ex)
                    {
                        Bridge.Log("calendar week numbers: " + ex.Message);
                    }
                };
                cal.Loaded += delegate { updateWeek(); };
                cal.DisplayDateChanged += delegate { updateWeek(); };
                cal.DisplayModeChanged += delegate { updateWeek(); };
                cal.SizeChanged += delegate { updateWeek(); };
            }

            c.CalendarBox = cal;
            return host;
        }

        private static FrameworkElement BuildColorPicker(Comp c)
        {
            if (c.Prop.ColorPanelMode != 0)
            {
                Border panelRoot = new Border();
                panelRoot.Background = new SolidColorBrush(ColorOf(c.Prop.Bg));
                panelRoot.BorderBrush = new SolidColorBrush(ColorOf(c.Prop.Border));
                panelRoot.BorderThickness = new Thickness(c.Prop.LabelBorderless != 0 ? 0 : 1);
                panelRoot.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
                panelRoot.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
                panelRoot.Child = BuildColorPanelContent(c, null, null, null);
                return panelRoot;
            }

            Color col = ColorOf(c.Prop.ColorValue);
            Border root = new Border();
            root.Background = new SolidColorBrush(ColorOf(c.Prop.Bg));
            root.BorderBrush = new SolidColorBrush(ColorOf(c.Prop.Border));
            root.BorderThickness = new Thickness(c.Prop.LabelBorderless != 0 ? 0 : 1);
            root.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
            root.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Cursor = Cursors.Hand;

            Grid g = new Grid();
            g.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

            Border swatch = new Border();
            swatch.Width = U(c, 30);
            swatch.Height = U(c, 20);
            swatch.CornerRadius = new CornerRadius(3);
            swatch.Background = Brushes.White;
            swatch.BorderBrush = new SolidColorBrush(Color.FromRgb(210, 210, 210));
            swatch.BorderThickness = new Thickness(1);
            Border fill = new Border();
            fill.CornerRadius = new CornerRadius(2);
            fill.Background = new SolidColorBrush(Color.FromArgb(
                (byte)Math.Max(0, Math.Min(255, c.Prop.ColorAlpha)), col.R, col.G, col.B));
            swatch.Child = fill;
            g.Children.Add(swatch);

            TextBlock hex = new TextBlock();
            hex.Text = HexOf(col);
            hex.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            hex.FontSize = Math.Max(6, U(c, Math.Max(6, c.Prop.FontSize)));
            hex.VerticalAlignment = VerticalAlignment.Center;
            hex.Margin = new Thickness(U(c, 8), 0, 0, 0);
            Grid.SetColumn(hex, 1);
            g.Children.Add(hex);
            root.Child = g;

            c.CompactFill = fill;
            c.CompactHex = hex;
            c.OpenPalette = delegate { ToggleColorPalette(c); };
            root.MouseLeftButtonUp += delegate { ToggleColorPalette(c); };
            return root;
        }

        // 取色面板直接铺在宿主窗口的 Canvas 上，不用 Popup：
        // 子窗口宿主里 Popup 的 DPI/屏幕坐标换算不可靠，内嵌覆盖层最稳。
        private static Comp s_openPalette = null;

        private static void SchedulePaletteSnapshot(Comp owner)
        {
            if (owner == null || owner.Win == null)
                return;
            if (owner.PaletteSnapshotTimer == null)
            {
                owner.PaletteSnapshotTimer = new DispatcherTimer();
                owner.PaletteSnapshotTimer.Interval = TimeSpan.FromMilliseconds(120);
                owner.PaletteSnapshotTimer.Tick += delegate
                {
                    owner.PaletteSnapshotTimer.Stop();
                    // 有面板开着时不要抓（会把面板自己抓进去）；等关闭后再刷新。
                    if (s_openPalette != null || !owner.Win.IsVisible)
                        return;
                    owner.PaletteSnapshot = CaptureContentBitmap(owner);
                };
            }
            owner.PaletteSnapshotTimer.Stop();
            owner.PaletteSnapshotTimer.Start();
        }

        private static void ToggleColorPalette(Comp c)
        {
            if (c == null) return;
            if (s_openPalette != null && s_openPalette != c)
                CloseColorPalette(s_openPalette);
            if (c.PalettePanel != null)
            {
                CloseColorPalette(c);
                return;
            }
            Comp owner;
            if (!s_comps.TryGetValue(c.OwnerId, out owner) || owner.Canvas == null)
                return;
            FrameworkElement anchor = c.Element;
            if (anchor == null)
                return;

            // 打开面板前后记录 WPF 窗口位置：宿主/布局若挪了窗口，马上恢复。
            IntPtr winHwnd = IntPtr.Zero;
            RECT winBefore = new RECT();
            bool hasWinRect = false;
            if (owner.Win != null)
            {
                winHwnd = new WindowInteropHelper(owner.Win).Handle;
                if (winHwnd != IntPtr.Zero)
                    hasWinRect = NativeMethods.GetWindowRect(winHwnd, out winBefore);
            }

            // 关键：在面板插入窗口之前先截取窗口内容。
            // 旧实现是先插入面板，再「隐藏面板 + UpdateLayout + Render」，
            // 这会强制整窗重排，正是窗体错误位移/形变的来源。
            // 先抓图时画面上还没有面板，既不用隐藏任何元素，也不用触发布局。
            bool frosted = FrostOn(c);
            BitmapSource shot = null;
            if (frosted)
            {
                shot = owner.PaletteSnapshot;
                if (shot == null)
                {
                    // 首次还没有预抓图时才现场抓一次；之后都用后台缓存。
                    shot = CaptureContentBitmap(owner);
                    owner.PaletteSnapshot = shot;
                }
            }

            Border backdrop = new Border();
            backdrop.Background = Brushes.Transparent;
            backdrop.Width = Math.Max(1, owner.Canvas.ActualWidth);
            backdrop.Height = Math.Max(1, owner.Canvas.ActualHeight);
            Canvas.SetLeft(backdrop, 0);
            Canvas.SetTop(backdrop, 0);
            Panel.SetZIndex(backdrop, 1000);
            backdrop.MouseLeftButtonUp += delegate { CloseColorPalette(c); };
            owner.Canvas.Children.Add(backdrop);

            Border box = new Border();
            box.Background = frosted ? Brushes.Transparent : Brushes.White;
            box.BorderBrush = new SolidColorBrush(Color.FromRgb(200, 200, 200));
            box.BorderThickness = new Thickness(1);
            box.CornerRadius = new CornerRadius(U(c, 6));
            box.Padding = new Thickness(U(c, 8));
            box.Effect = frosted ? null : new DropShadowEffect { BlurRadius = 16, ShadowDepth = 2, Opacity = 0.25 };
            box.Child = BuildColorPanelContent(c, delegate { CloseColorPalette(c); },
                                               c.CompactFill, c.CompactHex);

            Grid host = new Grid();
            if (frosted)
            {
                Border glass = new Border();
                glass.Background = new SolidColorBrush(Color.FromArgb(145, 255, 255, 255));
                glass.CornerRadius = new CornerRadius(U(c, 6));
                host.Children.Add(glass);
            }
            host.Children.Add(box);
            if (frosted)
                host.Effect = new DropShadowEffect { BlurRadius = 16, ShadowDepth = 2, Opacity = 0.25 };

            FrameworkElement panelEl = host;
            Panel.SetZIndex(panelEl, 1001);

            // 先在脱离视觉树的状态下量好尺寸、算好位置，再一次性挂到 Canvas；
            // 否则面板会先以 (0,0) 出现在错误位置，下一帧才跳到目标位置。
            panelEl.Measure(new Size(double.PositiveInfinity, double.PositiveInfinity));
            Size want = panelEl.DesiredSize;
            double left = Canvas.GetLeft(anchor);
            double top = Canvas.GetTop(anchor);
            if (double.IsNaN(left)) left = 0;
            if (double.IsNaN(top)) top = 0;
            double windowW = owner.Canvas.ActualWidth;
            double windowH = owner.Canvas.ActualHeight;
            if (left + want.Width > windowW)
                left = Math.Max(0, windowW - want.Width - U(c, 4));
            double scale = owner.Scale <= 0 ? 1.0 : owner.Scale;
            double anchorH = (c.Rect.Bottom - c.Rect.Top) / scale;
            if (anchorH <= 0) anchorH = anchor.ActualHeight;
            double below = top + anchorH + U(c, 4);
            if (below + want.Height > windowH)
            {
                double above = top - want.Height - U(c, 4);
                below = above >= 0 ? above : Math.Max(0, windowH - want.Height - U(c, 4));
            }
            Canvas.SetLeft(panelEl, left);
            Canvas.SetTop(panelEl, below);
            owner.Canvas.Children.Add(panelEl);
            // 用「面板出现之前的截图」按面板最终位置裁一块做磨砂底：
            // 全程不隐藏面板、不强制 UpdateLayout，窗口不会因此重排/位移。
            if (frosted && shot != null)
                ApplyPanelFrost(c, host, shot, left + owner.Margin, below + owner.Margin,
                                want.Width, want.Height);


            c.PalettePanel = panelEl;
            c.PaletteBackdrop = backdrop;
            s_openPalette = c;

            if (hasWinRect && winHwnd != IntPtr.Zero)
            {
                owner.Win.Dispatcher.BeginInvoke(DispatcherPriority.Loaded, new Action(delegate
                {
                    try
                    {
                        RECT now;
                        if (!NativeMethods.GetWindowRect(winHwnd, out now) ||
                            (now.Left == winBefore.Left && now.Top == winBefore.Top &&
                             now.Right == winBefore.Right && now.Bottom == winBefore.Bottom))
                            return;
                        NativeMethods.SetWindowPos(winHwnd, IntPtr.Zero, winBefore.Left, winBefore.Top,
                            winBefore.Right - winBefore.Left, winBefore.Bottom - winBefore.Top,
                            0x0004 | 0x0010);   // NOZORDER | NOACTIVATE
                        Bridge.Log("palette: restored window rect");
                    }
                    catch (Exception ex)
                    {
                        Bridge.Log("palette restore: " + ex.Message);
                    }
                }));
            }
        }

        private static void CloseColorPalette(Comp c)
        {
            if (c == null) return;
            Comp owner;
            if (s_comps.TryGetValue(c.OwnerId, out owner) && owner.Canvas != null)
            {
                if (c.PalettePanel != null)
                    owner.Canvas.Children.Remove(c.PalettePanel);
                if (c.PaletteBackdrop != null)
                    owner.Canvas.Children.Remove(c.PaletteBackdrop);
            }
            c.PalettePanel = null;
            c.PaletteBackdrop = null;
            if (s_openPalette == c)
                s_openPalette = null;
            if (s_comps.TryGetValue(c.OwnerId, out owner))
                SchedulePaletteSnapshot(owner);
        }
        // 在面板插入窗口之前抓取整块窗口内容。此时画面上还只有窗口本身的元素，
        // 不需要隐藏任何东西，也不触发 UpdateLayout，所以不会引起窗口重排。
        private static BitmapSource CaptureContentBitmap(Comp owner)
        {
            try
            {
                if (owner == null || owner.Win == null || owner.Win.Content == null)
                    return null;
                FrameworkElement content = owner.Win.Content as FrameworkElement;
                if (content == null)
                    return null;
                int pw = (int)Math.Ceiling(content.ActualWidth);
                int ph = (int)Math.Ceiling(content.ActualHeight);
                if (pw < 1 || ph < 1)
                    return null;
                RenderTargetBitmap rtb = new RenderTargetBitmap(pw, ph, 96, 96, PixelFormats.Pbgra32);
                rtb.Render(content);
                rtb.Freeze();
                return rtb;
            }
            catch (Exception ex)
            {
                Bridge.Log("palette capture: " + ex.Message);
                return null;
            }
        }

        // 后台截图：用 PrintWindow 直接把窗口已经渲染好的内容读出来，
        // 不走 WPF 的 RenderTargetBitmap/UpdateLayout，不会在点击面板时触发重排。
        private static BitmapSource CaptureWindowContentPrint(Comp owner)
        {
            try
            {
                if (owner == null || owner.Win == null)
                    return null;
                IntPtr hwnd = new WindowInteropHelper(owner.Win).Handle;
                if (hwnd == IntPtr.Zero)
                    return null;

                RECT r;
                if (!NativeMethods.GetWindowRect(hwnd, out r))
                    return null;
                int w = r.Right - r.Left;
                int h = r.Bottom - r.Top;
                if (w < 8 || h < 8)
                    return null;

                double dpi = 1.0;
                try { dpi = VisualTreeHelper.GetDpi(owner.Win).DpiScaleX; } catch { }
                if (dpi <= 0.1)
                    dpi = 1.0;

                int margin = Math.Max(0, (int)Math.Round(owner.Margin * dpi));
                int cw = w - margin * 2;
                int ch = h - margin * 2;
                if (cw < 4 || ch < 4)
                    return null;

                using (System.Drawing.Bitmap full = new System.Drawing.Bitmap(w, h,
                           System.Drawing.Imaging.PixelFormat.Format32bppArgb))
                {
                    bool ok;
                    using (System.Drawing.Graphics g = System.Drawing.Graphics.FromImage(full))
                    {
                        IntPtr hdc = g.GetHdc();
                        ok = NativeMethods.PrintWindow(hwnd, hdc, 2);   // PW_RENDERFULLCONTENT
                        g.ReleaseHdc(hdc);
                    }
                    if (!ok)
                        return null;

                    if (Environment.GetEnvironmentVariable("ELWP_DEBUG_PALETTE") == "1")
                    {
                        try
                        {
                            full.Save(Path.Combine(Path.GetTempPath(), "ELWP-palette-print.png"),
                                      System.Drawing.Imaging.ImageFormat.Png);
                        }
                        catch { }
                    }

                    using (System.Drawing.Bitmap crop = full.Clone(
                               new System.Drawing.Rectangle(margin, margin, cw, ch),
                               System.Drawing.Imaging.PixelFormat.Format32bppArgb))
                    {
                        System.Drawing.Rectangle rect = new System.Drawing.Rectangle(0, 0, cw, ch);
                        System.Drawing.Imaging.BitmapData data = crop.LockBits(rect,
                            System.Drawing.Imaging.ImageLockMode.ReadOnly,
                            System.Drawing.Imaging.PixelFormat.Format32bppArgb);
                        byte[] pixels = new byte[data.Stride * ch];
                        Marshal.Copy(data.Scan0, pixels, 0, pixels.Length);
                        crop.UnlockBits(data);

                        // 全透明/全同色通常意味着 PrintWindow 没取到内容，退回 WPF 渲染。
                        bool anyAlpha = false;
                        bool same = true;
                        byte r0 = pixels.Length > 3 ? pixels[0] : (byte)0;
                        byte g0 = pixels.Length > 3 ? pixels[1] : (byte)0;
                        byte b0 = pixels.Length > 3 ? pixels[2] : (byte)0;
                        for (int i = 0; i < pixels.Length; i += 4)
                        {
                            if (pixels[i + 3] != 0)
                                anyAlpha = true;
                            if (pixels[i] != r0 || pixels[i + 1] != g0 || pixels[i + 2] != b0)
                                same = false;
                        }
                        if (!anyAlpha || same)
                            return null;

                        BitmapSource src = BitmapSource.Create(cw, ch, 96 * dpi, 96 * dpi,
                            PixelFormats.Bgra32, null, pixels, data.Stride);
                        src.Freeze();
                        return src;
                    }
                }
            }
            catch (Exception ex)
            {
                Bridge.Log("palette print: " + ex.Message);
                return null;
            }
        }

        // 面板磨砂：把「面板出现之前」的窗口截图按面板最终位置裁剪、模糊后垫在面板下面。
        private static void ApplyPanelFrost(Comp c, Grid host, BitmapSource shot,
                                            double left, double top, double width, double height)
        {
            try
            {
                if (shot == null || host == null || width < 1 || height < 1)
                    return;
                int pw = shot.PixelWidth;
                int ph = shot.PixelHeight;
                if (pw < 1 || ph < 1)
                    return;
                int x = Math.Max(0, Math.Min(pw - 1, (int)Math.Round(left)));
                int y = Math.Max(0, Math.Min(ph - 1, (int)Math.Round(top)));
                int cw = Math.Min((int)Math.Round(width), pw - x);
                int ch = Math.Min((int)Math.Round(height), ph - y);
                if (cw < 1 || ch < 1)
                    return;
                Image img = new Image();
                img.Source = new CroppedBitmap(shot, new Int32Rect(x, y, cw, ch));
                img.Stretch = Stretch.Fill;
                img.Width = width;
                img.Height = height;
                img.IsHitTestVisible = false;
                img.Effect = new BlurEffect { Radius = U(c, Math.Max(1, c.Prop.LabelFrostBlur)) };
                host.Children.Insert(0, img);
            }
            catch (Exception ex)
            {
                Bridge.Log("palette frost: " + ex.Message);
            }
        }


        // 色环取色：外圈色相环 + 内嵌饱和度/明度方块，拖动实时更新。
        private sealed class ColorWheel : Grid
        {
            private readonly double size;
            private readonly double innerR;
            private readonly double outerR;
            private readonly double side;
            private readonly Canvas canvas;
            private readonly Image svImage;
            private readonly System.Windows.Shapes.Ellipse ringDot;
            private readonly System.Windows.Shapes.Ellipse svDot;
            private readonly Action<Color, bool> onChange;
            private double hue;
            private double sat;
            private double val;
            private bool draggingRing;
            private bool draggingSv;

            public ColorWheel(double px, Color initial, Action<Color, bool> onChange)
            {
                this.size = Math.Max(40, px);
                this.onChange = onChange;
                Width = size;
                Height = size;
                Background = Brushes.Transparent;
                outerR = size / 2.0 - 1;
                innerR = Math.Max(6, outerR - Math.Max(10, size * 0.15));
                side = Math.Max(10, innerR * 1.32);

                canvas = new Canvas();
                canvas.Width = size;
                canvas.Height = size;
                canvas.IsHitTestVisible = false;
                Children.Add(canvas);

                Image ring = new Image();
                ring.Width = size;
                ring.Height = size;
                ring.Source = MakeHueRing((int)Math.Ceiling(size * 2), innerR * 2, outerR * 2);
                canvas.Children.Add(ring);

                svImage = new Image();
                svImage.Width = side;
                svImage.Height = side;
                double svX = (size - side) / 2.0;
                Canvas.SetLeft(svImage, svX);
                Canvas.SetTop(svImage, svX);
                canvas.Children.Add(svImage);

                ringDot = new System.Windows.Shapes.Ellipse();
                ringDot.Width = U25(size);
                ringDot.Height = U25(size);
                ringDot.Stroke = Brushes.White;
                ringDot.StrokeThickness = 2;
                ringDot.Fill = Brushes.Transparent;
                ringDot.Effect = new DropShadowEffect { BlurRadius = 3, ShadowDepth = 0, Opacity = 0.45 };
                canvas.Children.Add(ringDot);

                svDot = new System.Windows.Shapes.Ellipse();
                svDot.Width = U25(size);
                svDot.Height = U25(size);
                svDot.Stroke = Brushes.White;
                svDot.StrokeThickness = 2;
                svDot.Fill = Brushes.Transparent;
                svDot.Effect = new DropShadowEffect { BlurRadius = 3, ShadowDepth = 0, Opacity = 0.45 };
                canvas.Children.Add(svDot);

                RgbToHsv(initial, out hue, out sat, out val);
                UpdateSvImage();
                UpdateMarkers();

                MouseLeftButtonDown += delegate(object sender, MouseButtonEventArgs e)
                {
                    Point p = e.GetPosition(this);
                    double cx = size / 2.0;
                    double dx = p.X - cx;
                    double dy = p.Y - cx;
                    double d = Math.Sqrt(dx * dx + dy * dy);
                    if (d >= innerR - 4 && d <= outerR + 4)
                    {
                        draggingRing = true;
                        SetHue(Math.Atan2(dy, dx) * 180.0 / Math.PI);
                    }
                    else
                    {
                        double svLeft = (size - side) / 2.0;
                        if (p.X >= svX - 2 && p.X <= svX + side + 2 &&
                            p.Y >= svLeft - 2 && p.Y <= svLeft + side + 2)
                        {
                            draggingSv = true;
                            SetSv(p.X - svLeft, p.Y - svLeft);
                        }
                    }
                    if (draggingRing || draggingSv)
                    {
                        CaptureMouse();
                        e.Handled = true;
                    }
                };
                MouseMove += delegate(object sender, MouseEventArgs e)
                {
                    if (!draggingRing && !draggingSv)
                        return;
                    Point p = e.GetPosition(this);
                    double cx = size / 2.0;
                    if (draggingRing)
                        SetHue(Math.Atan2(p.Y - cx, p.X - cx) * 180.0 / Math.PI);
                    else
                        SetSv(p.X - (size - side) / 2.0, p.Y - (size - side) / 2.0);
                };
                MouseLeftButtonUp += delegate
                {
                    if (!draggingRing && !draggingSv)
                        return;
                    draggingRing = false;
                    draggingSv = false;
                    ReleaseMouseCapture();
                    if (onChange != null)
                        onChange(CurrentColor(), true);
                };
                LostMouseCapture += delegate
                {
                    draggingRing = false;
                    draggingSv = false;
                };
            }

            public void SetColor(Color color)
            {
                double h, s, v;
                RgbToHsv(color, out h, out s, out v);
                hue = h;
                sat = s;
                val = v;
                UpdateSvImage();
                UpdateMarkers();
            }

            private static double U25(double px)
            {
                return Math.Max(8, px * 0.075);
            }

            private Color CurrentColor()
            {
                return HsvToRgb(hue, sat, val);
            }

            private void SetHue(double deg)
            {
                hue = ((deg % 360) + 360) % 360;
                UpdateSvImage();
                UpdateMarkers();
                if (onChange != null)
                    onChange(CurrentColor(), false);
            }

            private void SetSv(double x, double y)
            {
                double max = Math.Max(1, side - 1);
                sat = Math.Max(0, Math.Min(1, x / max));
                val = Math.Max(0, Math.Min(1, 1 - y / max));
                UpdateMarkers();
                if (onChange != null)
                    onChange(CurrentColor(), false);
            }

            private void UpdateSvImage()
            {
                svImage.Source = MakeSvSquare((int)Math.Ceiling(side * 2), hue);
            }

            private void UpdateMarkers()
            {
                double cx = size / 2.0;
                double rad = (innerR + outerR) / 2.0;
                double ang = hue * Math.PI / 180.0;
                double dot = U25(size);
                Canvas.SetLeft(ringDot, cx + Math.Cos(ang) * rad - dot / 2);
                Canvas.SetTop(ringDot, cx + Math.Sin(ang) * rad - dot / 2);

                double svX = (size - side) / 2.0;
                Canvas.SetLeft(svDot, svX + sat * (side - 1) - dot / 2);
                Canvas.SetTop(svDot, svX + (1 - val) * (side - 1) - dot / 2);
            }
        }

        private static BitmapSource MakeHueRing(int px, double innerR, double outerR)
        {
            byte[] buf = new byte[px * px * 4];
            double cx = (px - 1) / 2.0;
            double outer2 = outerR * outerR;
            double inner2 = innerR * innerR;
            for (int y = 0; y < px; y++)
            {
                for (int x = 0; x < px; x++)
                {
                    double dx = x - cx;
                    double dy = y - cx;
                    double d2 = dx * dx + dy * dy;
                    if (d2 < inner2 || d2 > outer2)
                        continue;
                    double ang = Math.Atan2(dy, dx) * 180.0 / Math.PI;
                    Color col = HsvToRgb(ang, 1, 1);
                    int k = (y * px + x) * 4;
                    buf[k] = col.B;
                    buf[k + 1] = col.G;
                    buf[k + 2] = col.R;
                    buf[k + 3] = 255;
                }
            }
            return BitmapSource.Create(px, px, 96, 96, PixelFormats.Bgra32, null, buf, px * 4);
        }

        private static BitmapSource MakeSvSquare(int px, double hue)
        {
            if (px < 2) px = 2;
            byte[] buf = new byte[px * px * 4];
            for (int y = 0; y < px; y++)
            {
                double v = 1.0 - (double)y / (px - 1);
                for (int x = 0; x < px; x++)
                {
                    double s = (double)x / (px - 1);
                    Color col = HsvToRgb(hue, s, v);
                    int k = (y * px + x) * 4;
                    buf[k] = col.B;
                    buf[k + 1] = col.G;
                    buf[k + 2] = col.R;
                    buf[k + 3] = 255;
                }
            }
            return BitmapSource.Create(px, px, 96, 96, PixelFormats.Bgra32, null, buf, px * 4);
        }

        private static Color HsvToRgb(double h, double s, double v)
        {
            h = ((h % 360) + 360) % 360;
            double c = v * s;
            double x = c * (1 - Math.Abs((h / 60.0) % 2 - 1));
            double m = v - c;
            double r = 0, g = 0, b = 0;
            int seg = (int)(h / 60) % 6;
            switch (seg)
            {
                case 0: r = c; g = x; break;
                case 1: r = x; g = c; break;
                case 2: g = c; b = x; break;
                case 3: g = x; b = c; break;
                case 4: r = x; b = c; break;
                default: r = c; b = x; break;
            }
            return Color.FromRgb((byte)Math.Round((r + m) * 255),
                                 (byte)Math.Round((g + m) * 255),
                                 (byte)Math.Round((b + m) * 255));
        }

        private static void RgbToHsv(Color color, out double h, out double s, out double v)
        {
            double r = color.R / 255.0;
            double g = color.G / 255.0;
            double b = color.B / 255.0;
            double max = Math.Max(r, Math.Max(g, b));
            double min = Math.Min(r, Math.Min(g, b));
            double d = max - min;
            v = max;
            s = max <= 0 ? 0 : d / max;
            if (d <= 0)
            {
                h = 0;
                return;
            }
            if (max == r)
                h = 60 * (((g - b) / d) % 6);
            else if (max == g)
                h = 60 * ((b - r) / d + 2);
            else
                h = 60 * ((r - g) / d + 4);
            if (h < 0) h += 360;
        }

        // 取色面板内容：色环 + 预览/十六进制/RGB + 预设色板 + 透明度。
        // pop 为 null 时是面板模式（内容直接铺在组件里），否则放在弹出层里。
        // 十六进制/RGB 输入即时生效，不设“确认”；右侧图标按钮改为复制对应色值。
        private static StackPanel BuildColorPanelContent(Comp c, Action close, Border outerFill, TextBlock outerHex)
        {
            Color col = ColorOf(c.Prop.ColorValue);
            int alpha = Math.Max(0, Math.Min(255, c.Prop.ColorAlpha));
            bool compact = close != null;
            bool updating = false;
            ColorWheel wheel = null;

            TextBox hexInput = new TextBox();
            TextBox[] rgbBoxes = new TextBox[3];
            Border previewFill = new Border();

            Action<Color, bool, bool> setColor = delegate(Color nc, bool raiseEvent, bool syncWheel)
            {
                c.Prop.ColorValue = ToColorRef(nc);
                string hx = HexOf(nc);
                updating = true;
                try
                {
                    if (hexInput.Text != hx) hexInput.Text = hx;
                    for (int i = 0; i < 3; i++)
                    {
                        string v = (i == 0 ? nc.R : (i == 1 ? nc.G : nc.B)).ToString();
                        if (rgbBoxes[i] != null && rgbBoxes[i].Text != v)
                            rgbBoxes[i].Text = v;
                    }
                }
                finally
                {
                    updating = false;
                }
                byte a = (byte)Math.Max(0, Math.Min(255, c.Prop.ColorAlpha));
                SolidColorBrush brush = new SolidColorBrush(Color.FromArgb(a, nc.R, nc.G, nc.B));
                if (previewFill != null) previewFill.Background = brush;
                if (outerFill != null) outerFill.Background = brush;
                if (outerHex != null) outerHex.Text = hx;
                if (syncWheel && wheel != null) wheel.SetColor(nc);
                if (raiseEvent) Raise(c.Id, Const.EV_TEXT, 0, hx);
            };

            Action<Color, bool> wheelChanged = delegate(Color nc, bool final)
            {
                setColor(nc, final, false);
            };

            StackPanel panel = new StackPanel();

            Grid top = new Grid();
            top.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            top.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

            double wheelSize = compact ? U(c, 140) : U(c, 104);
            wheel = new ColorWheel(wheelSize, col, wheelChanged);
            Grid.SetColumn(wheel, 0);
            top.Children.Add(wheel);

            StackPanel right = new StackPanel();
            right.Margin = new Thickness(U(c, 10), 0, 0, 0);

            Border previewBox = new Border();
            previewBox.Width = U(c, 44);
            previewBox.Height = U(c, 44);
            previewBox.CornerRadius = new CornerRadius(U(c, 6));
            previewBox.Background = Brushes.White;
            previewBox.BorderBrush = new SolidColorBrush(Color.FromRgb(220, 220, 220));
            previewBox.BorderThickness = new Thickness(1);
            previewFill.CornerRadius = new CornerRadius(U(c, 5));
            previewFill.Background = new SolidColorBrush(Color.FromArgb((byte)alpha, col.R, col.G, col.B));
            previewBox.Child = previewFill;
            right.Children.Add(previewBox);

            StackPanel hexRow = new StackPanel();
            hexRow.Orientation = Orientation.Horizontal;
            hexRow.Margin = new Thickness(0, U(c, 6), 0, 0);
            hexInput.Text = HexOf(col);
            hexInput.Width = U(c, 92);
            hexInput.FontSize = Math.Max(6, U(c, 12));
            hexInput.VerticalContentAlignment = VerticalAlignment.Center;
            hexInput.TextChanged += delegate
            {
                if (updating) return;
                Color typed;
                if (TryParseColor(hexInput.Text, out typed))
                    setColor(typed, true, true);
            };
            Button hexCopy = IconButton(c, "复制十六进制色值", "M 2,2 H 11 V 12 M 5,5 H 14 V 15 H 5 Z",
                delegate { CopyText(HexOf(ColorOf(c.Prop.ColorValue))); });
            hexRow.Children.Add(hexInput);
            hexRow.Children.Add(hexCopy);
            right.Children.Add(hexRow);

            StackPanel rgbRow = new StackPanel();
            rgbRow.Orientation = Orientation.Horizontal;
            rgbRow.Margin = new Thickness(0, U(c, 6), 0, 0);
            int[] rgbValues = { col.R, col.G, col.B };
            string[] rgbLabels = { "R", "G", "B" };
            for (int i = 0; i < 3; i++)
            {
                TextBlock rl = new TextBlock();
                rl.Text = rgbLabels[i];
                rl.FontSize = Math.Max(6, U(c, 11));
                rl.Foreground = Brushes.Gray;
                rl.VerticalAlignment = VerticalAlignment.Center;
                rl.Margin = new Thickness(0, 0, U(c, 2), 0);
                rgbRow.Children.Add(rl);
                TextBox tb = new TextBox();
                tb.Text = rgbValues[i].ToString();
                tb.Width = U(c, 40);
                tb.FontSize = Math.Max(6, U(c, 12));
                tb.VerticalContentAlignment = VerticalAlignment.Center;
                tb.Margin = new Thickness(0, 0, U(c, 4), 0);
                rgbRow.Children.Add(tb);
                rgbBoxes[i] = tb;
            }

            Action<bool> applyRgb = delegate(bool raiseEvent)
            {
                int rr, gg, bb;
                if (!int.TryParse(rgbBoxes[0].Text, out rr)) return;
                if (!int.TryParse(rgbBoxes[1].Text, out gg)) return;
                if (!int.TryParse(rgbBoxes[2].Text, out bb)) return;
                rr = Math.Max(0, Math.Min(255, rr));
                gg = Math.Max(0, Math.Min(255, gg));
                bb = Math.Max(0, Math.Min(255, bb));
                setColor(Color.FromRgb((byte)rr, (byte)gg, (byte)bb), raiseEvent, true);
            };
            for (int i = 0; i < 3; i++)
            {
                rgbBoxes[i].TextChanged += delegate
                {
                    if (updating) return;
                    applyRgb(false);
                };
                rgbBoxes[i].LostFocus += delegate { applyRgb(true); };
                rgbBoxes[i].KeyDown += delegate(object sender, KeyEventArgs e)
                {
                    if (e.Key == Key.Enter)
                        applyRgb(true);
                };
            }

            Button rgbCopy = IconButton(c, "复制 RGB 值", "M 2,2 H 11 V 12 M 5,5 H 14 V 15 H 5 Z",
                delegate
                {
                    Color cur = ColorOf(c.Prop.ColorValue);
                    CopyText(cur.R + ", " + cur.G + ", " + cur.B);
                });
            rgbRow.Children.Add(rgbCopy);
            right.Children.Add(rgbRow);

            StackPanel pickRow = new StackPanel();
            pickRow.Orientation = Orientation.Horizontal;
            pickRow.Margin = new Thickness(0, U(c, 6), 0, 0);
            Button pickButton = IconButton(c, "屏幕取色：单击屏幕任意位置",
                "M 8,2.5 A 5.5,5.5 0 1 0 8,13.5 A 5.5,5.5 0 1 0 8,2.5 " +
                "M 8,0 L 8,2.5 M 8,13.5 L 8,16 M 0,8 L 2.5,8 M 13.5,8 L 16,8",
                delegate
                {
                    if (close != null) close();
                    StartScreenPick(c, delegate(Color nc) { setColor(nc, true, true); });
                });
            TextBlock pickText = new TextBlock();
            pickText.Text = "屏幕取色";
            pickText.FontSize = Math.Max(6, U(c, 11));
            pickText.Foreground = Brushes.Gray;
            pickText.VerticalAlignment = VerticalAlignment.Center;
            pickText.Margin = new Thickness(U(c, 4), 0, 0, 0);
            pickRow.Children.Add(pickButton);
            pickRow.Children.Add(pickText);
            right.Children.Add(pickRow);

            Grid.SetColumn(right, 1);
            top.Children.Add(right);
            panel.Children.Add(top);

            Border sep = new Border();
            sep.Height = 1;
            sep.Background = new SolidColorBrush(Color.FromRgb(232, 232, 232));
            sep.Margin = new Thickness(0, U(c, 8), 0, U(c, 6));
            panel.Children.Add(sep);

            WrapPanel colors = new WrapPanel();
            if (compact) colors.Width = U(c, 216);
            List<Color> palette = ParseColorPresets(c.Prop.ColorPresets);
            foreach (Color pc in palette)
            {
                Border chip = new Border();
                chip.Width = U(c, 20);
                chip.Height = U(c, 20);
                chip.Margin = new Thickness(U(c, 2));
                chip.CornerRadius = new CornerRadius(U(c, 5));
                chip.Background = new SolidColorBrush(pc);
                chip.BorderBrush = new SolidColorBrush(Color.FromRgb(228, 228, 228));
                chip.BorderThickness = new Thickness(1);
                chip.Cursor = Cursors.Hand;
                chip.ToolTip = HexOf(pc);
                Color picked = pc;
                chip.MouseLeftButtonUp += delegate
                {
                    if (close != null) close();
                    setColor(picked, true, true);
                };
                colors.Children.Add(chip);
            }
            panel.Children.Add(colors);

            if (c.Prop.ColorShowAlpha != 0)
            {
                StackPanel alphaRow = new StackPanel();
                alphaRow.Orientation = Orientation.Horizontal;
                alphaRow.Margin = new Thickness(0, U(c, 6), 0, 0);
                TextBlock label = new TextBlock();
                label.Text = "透明度";
                label.FontSize = Math.Max(6, U(c, 11));
                label.Foreground = Brushes.Gray;
                label.VerticalAlignment = VerticalAlignment.Center;
                Slider slider = new Slider();
                slider.Minimum = 0;
                slider.Maximum = 255;
                slider.Value = alpha;
                slider.Width = U(c, 150);
                slider.Margin = new Thickness(U(c, 8), 0, U(c, 8), 0);
                TextBlock value = new TextBlock();
                value.Text = alpha.ToString();
                value.FontSize = Math.Max(6, U(c, 11));
                value.Foreground = Brushes.Gray;
                value.VerticalAlignment = VerticalAlignment.Center;
                slider.ValueChanged += delegate
                {
                    int a = (int)slider.Value;
                    c.Prop.ColorAlpha = a;
                    value.Text = a.ToString();
                    Color cur = ColorOf(c.Prop.ColorValue);
                    previewFill.Background = new SolidColorBrush(Color.FromArgb((byte)a, cur.R, cur.G, cur.B));
                    if (outerFill != null)
                        outerFill.Background = new SolidColorBrush(Color.FromArgb((byte)a, cur.R, cur.G, cur.B));
                };
                alphaRow.Children.Add(label);
                alphaRow.Children.Add(slider);
                alphaRow.Children.Add(value);
                panel.Children.Add(alphaRow);
            }

            return panel;
        }

        private static void CopyText(string text)
        {
            try
            {
                Clipboard.SetText(text ?? "");
            }
            catch (Exception ex)
            {
                Bridge.Log("clipboard: " + ex.Message);
            }
        }


        private static Button IconButton(Comp c, string tip, string geometry, Action click)
        {
            Button b = new Button();
            b.Width = U(c, 40);
            b.Height = U(c, 30);
            b.Padding = new Thickness(0);
            b.Margin = new Thickness(U(c, 4), 0, 0, 0);
            b.ToolTip = tip;
            b.Background = Brushes.Transparent;
            b.BorderThickness = new Thickness(0);
            b.Cursor = Cursors.Hand;
            System.Windows.Shapes.Path icon = new System.Windows.Shapes.Path();
            icon.Data = Geometry.Parse(geometry);
            icon.Stretch = Stretch.Uniform;
            icon.Width = U(c, 18);
            icon.Height = U(c, 18);
            icon.Stroke = new SolidColorBrush(Color.FromRgb(80, 80, 80));
            icon.StrokeThickness = U(c, 1.5);
            icon.StrokeStartLineCap = PenLineCap.Round;
            icon.StrokeEndLineCap = PenLineCap.Round;
            icon.StrokeLineJoin = PenLineJoin.Round;
            b.Content = icon;
            b.Click += delegate { click(); };
            return b;
        }



        private static bool TryParseColor(string text, out Color color)
        {
            color = Colors.Transparent;
            if (string.IsNullOrEmpty(text)) return false;
            string s = text.Trim();
            if (s.StartsWith("#")) s = s.Substring(1);
            if (s.Length != 6) return false;
            int v;
            if (!int.TryParse(s, System.Globalization.NumberStyles.HexNumber,
                              System.Globalization.CultureInfo.InvariantCulture, out v))
                return false;
            color = Color.FromRgb((byte)((v >> 16) & 0xFF), (byte)((v >> 8) & 0xFF), (byte)(v & 0xFF));
            return true;
        }

        private static BitmapSource CaptureDesktop(out int originX, out int originY)
        {
            originX = NativeMethods.GetSystemMetrics(NativeMethods.SM_XVIRTUALSCREEN);
            originY = NativeMethods.GetSystemMetrics(NativeMethods.SM_YVIRTUALSCREEN);
            int w = NativeMethods.GetSystemMetrics(NativeMethods.SM_CXVIRTUALSCREEN);
            int h = NativeMethods.GetSystemMetrics(NativeMethods.SM_CYVIRTUALSCREEN);
            if (w <= 0 || h <= 0)
                return null;

            IntPtr screen = NativeMethods.GetDC(IntPtr.Zero);
            IntPtr mem = NativeMethods.CreateCompatibleDC(screen);
            IntPtr bmp = NativeMethods.CreateCompatibleBitmap(screen, w, h);
            IntPtr old = NativeMethods.SelectObject(mem, bmp);
            NativeMethods.BitBlt(mem, 0, 0, w, h, screen, originX, originY, NativeMethods.SRCCOPY);
            NativeMethods.SelectObject(mem, old);

            NativeMethods.BITMAPINFO bmi = new NativeMethods.BITMAPINFO();
            bmi.bmiHeader.biSize = (uint)Marshal.SizeOf(typeof(NativeMethods.BITMAPINFOHEADER));
            bmi.bmiHeader.biWidth = w;
            bmi.bmiHeader.biHeight = -h;
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = 0;
            byte[] bits = new byte[w * h * 4];
            NativeMethods.GetDIBits(mem, bmp, 0, (uint)h, bits, ref bmi, 0);

            NativeMethods.DeleteObject(bmp);
            NativeMethods.DeleteDC(mem);
            NativeMethods.ReleaseDC(IntPtr.Zero, screen);

            BitmapSource src = BitmapSource.Create(w, h, 96, 96, PixelFormats.Bgr32, null, bits, w * 4);
            src.Freeze();
            return src;
        }

        private static Color SamplePixel(BitmapSource src, int x, int y)
        {
            if (src == null || x < 0 || y < 0 || x >= src.PixelWidth || y >= src.PixelHeight)
                return Colors.Transparent;
            byte[] px = new byte[4];
            src.CopyPixels(new Int32Rect(x, y, 1, 1), px, 4, 0);
            return Color.FromRgb(px[2], px[1], px[0]);
        }

        private static void StartScreenPick(Comp c, Action<Color> onPicked)
        {
            try
            {
                StartScreenPickCore(c, onPicked);
            }
            catch (Exception ex)
            {
                Bridge.Log("screen pick: " + ex);
            }
        }

        private static void StartScreenPickCore(Comp c, Action<Color> onPicked)
        {
            int ox, oy;
            BitmapSource shot = CaptureDesktop(out ox, out oy);

            Window overlay = new Window();
            overlay.WindowStyle = WindowStyle.None;
            overlay.ResizeMode = ResizeMode.NoResize;
            overlay.AllowsTransparency = true;
            overlay.Background = new SolidColorBrush(Color.FromArgb(1, 0, 0, 0));
            overlay.Topmost = true;
            overlay.ShowInTaskbar = false;
            overlay.WindowStartupLocation = WindowStartupLocation.Manual;
            overlay.Left = SystemParameters.VirtualScreenLeft;
            overlay.Top = SystemParameters.VirtualScreenTop;
            overlay.Width = SystemParameters.VirtualScreenWidth;
            overlay.Height = SystemParameters.VirtualScreenHeight;
            overlay.Cursor = Cursors.Cross;

            TextBlock hint = new TextBlock();
            hint.Text = "单击取屏幕颜色，Esc / 右键取消";
            hint.Foreground = Brushes.White;
            hint.Background = new SolidColorBrush(Color.FromArgb(170, 0, 0, 0));
            hint.Padding = new Thickness(12, 6, 12, 6);
            hint.HorizontalAlignment = HorizontalAlignment.Center;
            hint.VerticalAlignment = VerticalAlignment.Top;
            hint.Margin = new Thickness(0, 24, 0, 0);
            hint.FontSize = 14;
            overlay.Content = new Grid { Children = { hint } };

            overlay.MouseLeftButtonUp += delegate
            {
                NativeMethods.POINT pt;
                NativeMethods.GetCursorPos(out pt);
                Color picked = SamplePixel(shot, pt.X - ox, pt.Y - oy);
                overlay.Close();
                if (picked.A != 0 && onPicked != null)
                    onPicked(picked);
            };
            overlay.MouseRightButtonUp += delegate { overlay.Close(); };
            overlay.KeyDown += delegate(object sender, KeyEventArgs e)
            {
                if (e.Key == Key.Escape)
                    overlay.Close();
            };
            overlay.Show();
            overlay.Activate();
            overlay.Focus();
        }


        private static string HexOf(Color c)
        {
            return "#" + c.R.ToString("X2") + c.G.ToString("X2") + c.B.ToString("X2");
        }

        private static uint ToColorRef(Color c)
        {
            return (uint)(c.R | (c.G << 8) | (c.B << 16));
        }

        private static List<Color> ParseColorPresets(byte[] field)
        {
            List<Color> list = new List<Color>();
            string text = Text.FromBytes(field);
            if (!string.IsNullOrEmpty(text))
            {
                foreach (string raw in text.Split(new char[] { '\r', '\n', ' ', ',', ';', '\t' },
                                                  StringSplitOptions.RemoveEmptyEntries))
                {
                    string s = raw.Trim();
                    if (s.StartsWith("#")) s = s.Substring(1);
                    if (s.Length != 6) continue;
                    int v;
                    if (!int.TryParse(s, System.Globalization.NumberStyles.HexNumber, System.Globalization.CultureInfo.InvariantCulture, out v))
                        continue;
                    list.Add(Color.FromRgb((byte)((v >> 16) & 0xFF), (byte)((v >> 8) & 0xFF), (byte)(v & 0xFF)));
                }
            }
            if (list.Count == 0)
            {
                string[] def =
                {
                    "#F44336", "#E91E63", "#9C27B0", "#3F51B5", "#2196F3", "#00BCD4", "#009688", "#4CAF50",
                    "#FFC107", "#FF9800", "#FF5722", "#795548", "#607D8B", "#000000", "#FFFFFF", "#3A6EA5"
                };
                foreach (string s in def)
                {
                    int v;
                    if (int.TryParse(s.Substring(1), System.Globalization.NumberStyles.HexNumber, System.Globalization.CultureInfo.InvariantCulture, out v))
                        list.Add(Color.FromRgb((byte)((v >> 16) & 0xFF), (byte)((v >> 8) & 0xFF), (byte)(v & 0xFF)));
                }
            }
            return list;
        }

        private static string PrimaryCalendarDate(Calendar cal)
        {
            if (cal.SelectedDate.HasValue)
                return cal.SelectedDate.Value.ToString("yyyy-MM-dd");
            if (cal.SelectedDates != null && cal.SelectedDates.Count > 0)
                return cal.SelectedDates[0].ToString("yyyy-MM-dd");
            return "";
        }

        private static int IsoWeekNumber(DateTime d)
        {
            DateTime thu = d.AddDays(3 - (((int)d.DayOfWeek + 6) % 7));
            return (thu.DayOfYear - 1) / 7 + 1;
        }

        private static DependencyObject FindNamedChild(DependencyObject root, string name)
        {
            if (root == null)
                return null;
            FrameworkElement fe = root as FrameworkElement;
            if (fe != null && fe.Name == name)
                return fe;
            int n = VisualTreeHelper.GetChildrenCount(root);
            for (int i = 0; i < n; i++)
            {
                DependencyObject found = FindNamedChild(VisualTreeHelper.GetChild(root, i), name);
                if (found != null)
                    return found;
            }
            return null;
        }

        private static FrameworkElement BuildSeparator(Comp c)
        {
            Grid g = new Grid();
            Border line = new Border();
            line.Background = new SolidColorBrush(ColorOf(c.Prop.SepColor));
            int thick = Math.Max(1, (int)U(c, Math.Max(1, c.Prop.SepThickness)));
            if (c.Prop.SepOrient == 1)
            {
                line.Width = thick;
                line.HorizontalAlignment = HorizontalAlignment.Center;
                line.VerticalAlignment = VerticalAlignment.Stretch;
            }
            else
            {
                line.Height = thick;
                line.HorizontalAlignment = HorizontalAlignment.Stretch;
                line.VerticalAlignment = VerticalAlignment.Center;
            }
            g.Children.Add(line);
            return g;
        }

        private static FrameworkElement BuildTip(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();
            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            if (c.Prop.LabelFrost != 0)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            TextBlock text = new TextBlock();
            text.Text = Text.FromBytes(c.Prop.Text);
            text.TextWrapping = TextWrapping.Wrap;
            text.VerticalAlignment = VerticalAlignment.Center;
            text.HorizontalAlignment = HorizontalAlignment.Left;
            text.Foreground = new SolidColorBrush(fg);
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                text.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { text.FontFamily = UiFont; }
            text.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            text.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            text.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            frame.Child = text;
            root.Visibility = c.Prop.TipVisible != 0 ? Visibility.Visible : Visibility.Collapsed;

            Action schedule = delegate
            {
                if (c.Prop.TipAutoHide <= 0)
                    return;
                DispatcherTimer timer = new DispatcherTimer();
                timer.Interval = TimeSpan.FromMilliseconds(Math.Max(300, c.Prop.TipAutoHide));
                timer.Tick += delegate
                {
                    timer.Stop();
                    root.Visibility = Visibility.Collapsed;
                    c.Prop.TipVisible = 0;
                };
                timer.Start();
                root.Tag = timer;
            };
            if (c.Prop.TipVisible != 0)
                schedule();
            return root;
        }

        private static FrameworkElement BuildCombo(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();
            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            if (c.Prop.LabelFrost != 0)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (c.Prop.LabelTransparent != 0)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            ComboBox cb = new ComboBox();
            cb.Background = Brushes.Transparent;
            cb.BorderThickness = new Thickness(0);
            cb.Padding = new Thickness(0);
            cb.Margin = new Thickness(0);
            cb.IsEditable = c.Prop.ComboEditable != 0;
            cb.IsEnabled = c.Prop.Enabled != 0;
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                cb.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { cb.FontFamily = UiFont; }
            double size = U(c, Math.Max(6, c.Prop.FontSize));
            cb.FontSize = size;
            cb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            cb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            cb.Foreground = new SolidColorBrush(fg);

            string raw = Text.FromBytes(c.Prop.ComboItems);
            string[] lines = (raw ?? string.Empty).Split(new string[] { "\r\n", "\n" },
                                                        StringSplitOptions.None);
            int count = 0;
            foreach (string line in lines)
            {
                string s = line.TrimEnd('\r');
                if (s.Length == 0)
                    continue;
                cb.Items.Add(s);
                count++;
            }
            if (count > 0)
                cb.SelectedIndex = Math.Max(0, Math.Min(count - 1, c.Prop.SelectedIndex));
            if (c.Prop.ComboEditable != 0 && c.Prop.Text != null)
                cb.Text = Text.FromBytes(c.Prop.Text);

            frame.Child = cb;

            cb.SelectionChanged += delegate
            {
                int idx = cb.SelectedIndex;
                if (idx < 0)
                    return;
                c.Prop.SelectedIndex = idx;
                if (c.Prop.ComboEditable != 0 && cb.SelectedItem != null)
                {
                    string sel = cb.SelectedItem.ToString();
                    CopyString(ref c.Prop.Text, sel);
                }
                Raise(c.Id, Const.EV_SELCHANGE, idx, null);
            };
            if (c.Prop.ComboEditable != 0)
            {
                cb.AddHandler(TextBoxBase.TextChangedEvent, new TextChangedEventHandler(delegate
                {
                    CopyString(ref c.Prop.Text, cb.Text ?? string.Empty);
                    Raise(c.Id, Const.EV_TEXT, 0, cb.Text ?? string.Empty);
                }));
            }
            return root;
        }

        private static FrameworkElement BuildNumber(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();
            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            if (c.Prop.LabelFrost != 0)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (c.Prop.LabelTransparent != 0)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            Grid content = new Grid();
            content.ColumnDefinitions.Add(new ColumnDefinition());
            content.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(U(c, 22)) });
            frame.Child = content;

            TextBox tb = new TextBox();
            tb.Text = c.Prop.NumberValue.ToString("F" + Math.Max(0, Math.Min(6, c.Prop.NumberDecimals)),
                                                  System.Globalization.CultureInfo.InvariantCulture);
            tb.BorderThickness = new Thickness(0);
            tb.Background = Brushes.Transparent;
            tb.Padding = new Thickness(0);
            tb.Margin = new Thickness(0);
            tb.VerticalContentAlignment = VerticalAlignment.Center;
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                tb.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { tb.FontFamily = UiFont; }
            tb.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            tb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            tb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            tb.Foreground = new SolidColorBrush(fg);
            tb.IsEnabled = c.Prop.Enabled != 0;
            switch (c.Prop.TextAlign)
            {
                case 0: tb.TextAlignment = TextAlignment.Left; break;
                case 2: tb.TextAlignment = TextAlignment.Right; break;
                default: tb.TextAlignment = TextAlignment.Center; break;
            }
            content.Children.Add(tb);

            StackPanel spin = new StackPanel();
            spin.VerticalAlignment = VerticalAlignment.Stretch;
            spin.Width = U(c, 22);
            Grid.SetColumn(spin, 1);
            content.Children.Add(spin);

            Button up = new Button();
            up.Content = "▲";
            up.FontSize = U(c, 8);
            up.Padding = new Thickness(0);
            up.Margin = new Thickness(0);
            up.Height = U(c, 16);
            up.Background = Brushes.Transparent;
            up.BorderThickness = new Thickness(0);
            up.Foreground = new SolidColorBrush(fg);
            spin.Children.Add(up);

            Button down = new Button();
            down.Content = "▼";
            down.FontSize = U(c, 8);
            down.Padding = new Thickness(0);
            down.Margin = new Thickness(0);
            down.Height = U(c, 16);
            down.Background = Brushes.Transparent;
            down.BorderThickness = new Thickness(0);
            down.Foreground = new SolidColorBrush(fg);
            spin.Children.Add(down);

            Action<double> setValue = delegate(double value)
            {
                double lo = Math.Min(c.Prop.NumberMin, c.Prop.NumberMax);
                double hi = Math.Max(c.Prop.NumberMin, c.Prop.NumberMax);
                if (value < lo) value = lo;
                if (value > hi) value = hi;
                c.Prop.NumberValue = value;
                tb.Text = value.ToString("F" + Math.Max(0, Math.Min(6, c.Prop.NumberDecimals)),
                                         System.Globalization.CultureInfo.InvariantCulture);
                Raise(c.Id, Const.EV_NUMBER, 0,
                      value.ToString("R", System.Globalization.CultureInfo.InvariantCulture));
            };
            up.Click += delegate { setValue(c.Prop.NumberValue + Math.Max(0.000001, c.Prop.NumberStep)); };
            down.Click += delegate { setValue(c.Prop.NumberValue - Math.Max(0.000001, c.Prop.NumberStep)); };

            Action commit = delegate
            {
                double v;
                if (double.TryParse(tb.Text, System.Globalization.NumberStyles.Float,
                                    System.Globalization.CultureInfo.InvariantCulture, out v))
                    setValue(v);
                else
                    setValue(c.Prop.NumberValue);
            };
            tb.LostFocus += delegate { commit(); };
            tb.KeyDown += delegate(object s, KeyEventArgs e)
            {
                if (e.Key == Key.Enter)
                {
                    commit();
                    e.Handled = true;
                }
            };
            return root;
        }

        private static FrameworkElement BuildRadio(Comp c)
        {
            Color bg = ColorOf(c.Prop.Bg);
            Color fg = ColorOf(c.Prop.Fg);
            Color bd = ColorOf(c.Prop.Border);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            Grid root = new Grid();

            Border frame = new Border();
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            bool transparentBg = c.Prop.LabelTransparent != 0;
            bool frost = c.Prop.LabelFrost != 0;
            if (frost)
                frame.Background = new SolidColorBrush(Color.FromArgb(150, bg.R, bg.G, bg.B));
            else if (transparentBg)
                frame.Background = Brushes.Transparent;
            else
                frame.Background = new SolidColorBrush(Color.FromArgb((byte)(255 * opacity), bg.R, bg.G, bg.B));
            frame.BorderBrush = new SolidColorBrush(bd);
            frame.BorderThickness = c.Prop.LabelBorderless != 0
                ? new Thickness(0)
                : new Thickness(U(c, Math.Max(1, c.Prop.LabelBorderWidth)));
            frame.CornerRadius = new CornerRadius(radius);
            frame.Padding = new Thickness(U(c, Math.Max(0, c.Prop.Padding)));
            root.Children.Add(frame);

            RadioButton rb = new RadioButton();
            rb.Content = Text.FromBytes(c.Prop.Text);
            rb.IsChecked = c.Prop.CheckedState != 0;
            rb.IsEnabled = c.Prop.Enabled != 0;
            c.RadioControl = rb;
            string group = Text.FromBytes(c.Prop.RadioGroup);
            if (!string.IsNullOrEmpty(group))
                rb.GroupName = group;
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                rb.FontFamily = string.IsNullOrEmpty(name) ? UiFont : new FontFamily(name);
            }
            catch { rb.FontFamily = UiFont; }
            double size = U(c, Math.Max(6, c.Prop.FontSize));
            rb.FontSize = size;
            rb.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            rb.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            rb.Foreground = new SolidColorBrush(fg);
            rb.Padding = new Thickness(0);
            rb.Margin = new Thickness(0);
            rb.VerticalContentAlignment = VerticalAlignment.Center;
            switch (c.Prop.TextAlign)
            {
                case 0: rb.HorizontalContentAlignment = HorizontalAlignment.Left; break;
                case 2: rb.HorizontalContentAlignment = HorizontalAlignment.Right; break;
                default: rb.HorizontalContentAlignment = HorizontalAlignment.Center; break;
            }
            frame.Child = rb;

            rb.Checked += delegate
            {
                c.Prop.CheckedState = 1;
                UncheckRadioSiblings(c);
                Raise(c.Id, Const.EV_CHECK, 1, null);
            };
            rb.Unchecked += delegate { c.Prop.CheckedState = 0; Raise(c.Id, Const.EV_CHECK, 0, null); };
            return root;
        }

        // 同一路径 = 同一窗口 + 同一直接容器（分组框/布局/标签页等）+ 同一页；路径内只能选中一个。
        private static bool SameRadioPath(Comp a, Comp b)
        {
            if (a.OwnerId != b.OwnerId || a.ParentId != b.ParentId)
                return false;
            if (a.ParentId != 0 && a.Prop.PageIndex != b.Prop.PageIndex)
                return false;
            return true;
        }

        private static void UncheckRadioSiblings(Comp self)
        {
            foreach (Comp other in s_comps.Values)
            {
                if (other.Id == self.Id || other.Kind != Const.K_RADIO)
                    continue;
                if (!SameRadioPath(self, other))
                    continue;
                if (other.Prop.CheckedState == 0)
                    continue;
                other.Prop.CheckedState = 0;
                if (other.RadioControl != null)
                    other.RadioControl.IsChecked = false;   // 触发它自己的 Unchecked 事件
                else
                    Raise(other.Id, Const.EV_CHECK, 0, null);
            }
        }

        private static FrameworkElement BuildButton(Comp c)
        {
            Grid root = new Grid();
            ImageBrush image = LoadImageBrush(c);

            Border back = new Border();
            ApplyBackground(back, c,
                            image != null ? (Brush)image : new SolidColorBrush(ColorOf(c.Prop.Bg)),
                            ColorOf(c.Prop.Border), false,
                            U(c, Math.Max(0, c.Prop.Radius)));
            root.Children.Add(back);

            TextBlock t = new TextBlock();
            t.Text = Text.FromBytes(c.Prop.Text);
            t.FontFamily = UiFont;
            t.FontSize = U(c, Math.Max(6, c.Prop.FontSize));
            ApplyTextFont(c, t, U(c, Math.Max(6, c.Prop.FontSize)));
            switch (c.Prop.TextAlign)
            {
                case 0: t.TextAlignment = TextAlignment.Left; break;
                case 2: t.TextAlignment = TextAlignment.Right; break;
                default: t.TextAlignment = TextAlignment.Center; break;
            }
            switch (c.Prop.TextValign)
            {
                case 0: t.VerticalAlignment = VerticalAlignment.Top; break;
                case 2: t.VerticalAlignment = VerticalAlignment.Bottom; break;
                default: t.VerticalAlignment = VerticalAlignment.Center; break;
            }
            t.FontWeight = FontWeights.SemiBold;
            t.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            // 横向必须拉伸，TextAlignment 才有意义；左右对齐时留一点内边距。
            t.HorizontalAlignment = HorizontalAlignment.Stretch;
            if (c.Prop.TextAlign != 1)
                t.Margin = new Thickness(U(c, 10), 0, U(c, 10), 0);
            t.TextTrimming = TextTrimming.CharacterEllipsis;
            t.IsHitTestVisible = false;
            t.Visibility = string.IsNullOrEmpty(t.Text)
                ? Visibility.Collapsed : Visibility.Visible;   // 有底图时仍可显示文字
            root.Children.Add(t);

            root.FocusVisualStyle = null;
            root.Cursor = Cursors.Hand;
            root.RenderTransformOrigin = new Point(0.5, 0.5);
            root.IsEnabled = c.Prop.Enabled != 0;
            root.Opacity = c.Prop.Enabled != 0 ? 1.0 : 0.55;

            ScaleTransform scale = new ScaleTransform(1, 1);
            root.RenderTransform = scale;

            root.MouseEnter += delegate
            {
                if (c.Prop.Animate != 0)
                    AnimateScale(scale, 1.02, 90);
            };
            root.MouseLeave += delegate
            {
                if (c.Prop.Animate != 0)
                    AnimateScale(scale, 1.0, 110);
            };
            root.MouseLeftButtonDown += delegate
            {
                if (c.Prop.Animate != 0)
                    AnimateScale(scale, 0.98, 60);
            };
            root.MouseLeftButtonUp += delegate
            {
                if (c.Prop.Animate != 0)
                    AnimateScale(scale, 1.0, 90);
                Raise(c.Id, Const.EV_CLICK, 0, null);
            };
            return root;
        }

        private static FrameworkElement BuildMenu(Comp c)
        {
            if (c.Prop.MenuMode != 0)
            {
                Border hidden = new Border();
                hidden.Visibility = Visibility.Collapsed;
                hidden.IsHitTestVisible = false;
                return hidden;
            }

            Grid root = new Grid();

            Border bg = new Border();
            ImageBrush image = LoadImageBrush(Text.FromBytes(c.Prop.MenuImage), c.Prop.MenuImageMode);
            bg.Background = image != null ? (Brush)image : new SolidColorBrush(ColorOf(c.Prop.MenuBg));
            bg.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.MenuRadius)));
            bg.BorderBrush = new SolidColorBrush(Mix(ColorOf(c.Prop.MenuBg), Colors.Black, 0.08));
            bg.BorderThickness = new Thickness(U(c, 1));
            bg.Opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;
            if (c.Prop.MenuBlur != 0)
            {
                BlurEffect blur = new BlurEffect();
                blur.Radius = U(c, 10);
                bg.Effect = blur;
            }
            root.Children.Add(bg);

            StackPanel panel = new StackPanel();
            bool vertical = (c.Prop.MenuOrient & 1) != 0 && !c.InTitle;
            int align = (c.Prop.MenuOrient >> 4) & 3;
            panel.Orientation = vertical ? Orientation.Vertical : Orientation.Horizontal;
            panel.VerticalAlignment = vertical ? VerticalAlignment.Stretch : VerticalAlignment.Center;
            panel.HorizontalAlignment = vertical
                ? HorizontalAlignment.Stretch
                : (align == 1 ? HorizontalAlignment.Center
                   : align == 2 ? HorizontalAlignment.Right
                   : HorizontalAlignment.Left);
            panel.Margin = new Thickness(6, 0, 6, 0);
            root.Children.Add(panel);

            List<MenuEntry> entries = ParseMenuTree(Text.FromBytes(c.Prop.MenuItems));
            for (int i = 0; i < entries.Count; i++)
            {
                int index = i;
                MenuEntry entry = entries[i];
                if (entry.IsSeparator)
                {
                    Border sep = new Border();
                    if (vertical)
                    {
                        sep.Height = U(c, 1);
                        sep.HorizontalAlignment = HorizontalAlignment.Stretch;
                    }
                    else
                    {
                        sep.Width = U(c, 1);
                        sep.VerticalAlignment = VerticalAlignment.Stretch;
                    }
                    sep.Margin = new Thickness(U(c, 4), U(c, 4), U(c, 4), U(c, 4));
                    sep.Background = new SolidColorBrush(Mix(ColorOf(c.Prop.MenuBg), Colors.Black, 0.18));
                    panel.Children.Add(sep);
                    continue;
                }

                Border item = new Border();
                item.Padding = new Thickness(U(c, 8), U(c, 6), U(c, 10), U(c, 6));
                item.Margin = new Thickness(U(c, 2), 0, U(c, 2), 0);
                item.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.MenuRadius)));
                item.Background = Brushes.Transparent;
                item.Cursor = entry.Enabled ? Cursors.Hand : Cursors.Arrow;
                if (!entry.Enabled)
                    item.Opacity = 0.45;

                Grid line = new Grid();
                line.HorizontalAlignment = HorizontalAlignment.Stretch;
                line.ColumnDefinitions.Add(new ColumnDefinition());
                line.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
                item.Child = line;

                StackPanel content = new StackPanel();
                content.Orientation = Orientation.Horizontal;
                content.VerticalAlignment = VerticalAlignment.Center;

                if (entry.Checked)
                {
                    TextBlock check = new TextBlock();
                    check.Text = "\u2713";
                    check.FontFamily = UiFont;
                    check.FontSize = U(c, Math.Max(6, c.Prop.MenuFontSize));
                    check.Foreground = new SolidColorBrush(ColorOf(c.Prop.MenuFg));
                    check.VerticalAlignment = VerticalAlignment.Center;
                    check.Margin = new Thickness(0, 0, U(c, 4), 0);
                    content.Children.Add(check);
                }

                if (!string.IsNullOrEmpty(entry.IconPath))
                {
                    Border icon = new Border();
                    icon.Width = U(c, 16);
                    icon.Height = U(c, 16);
                    icon.Margin = new Thickness(0, 0, U(c, 4), 0);
                    icon.Background = LoadImageBrush(entry.IconPath, 1);
                    content.Children.Add(icon);
                }

                TextBlock tb = new TextBlock();
                tb.Text = entry.Text;
                tb.FontFamily = UiFont;
                tb.FontSize = U(c, Math.Max(6, c.Prop.MenuFontSize));
                ApplyTextFont(c, tb, U(c, Math.Max(6, c.Prop.MenuFontSize)));
                tb.Foreground = new SolidColorBrush(ColorOf(c.Prop.MenuFg));
                tb.VerticalAlignment = VerticalAlignment.Center;
                tb.HorizontalAlignment = HorizontalAlignment.Left;
                content.Children.Add(tb);

                Grid.SetColumn(content, 0);
                line.Children.Add(content);

                item.MouseLeftButtonDown += delegate(object s, MouseButtonEventArgs e) { e.Handled = true; };
                if (entry.Enabled)
                {
                    item.MouseEnter += delegate { item.Background = new SolidColorBrush(Color.FromRgb(229, 241, 251)); };
                    item.MouseLeave += delegate { item.Background = Brushes.Transparent; };
                }
                item.MouseLeftButtonUp += delegate
                {
                    if (!entry.Enabled)
                        return;
                    if (entry.Children.Count == 0)
                    {
                        Raise(c.Id, Const.EV_MENU, index, entry.Text);
                        return;
                    }

                    Popup cm = new Popup();
                    cm.PlacementTarget = item;
                    cm.Placement = PlacementMode.Bottom;
                    cm.AllowsTransparency = true;
                    cm.StaysOpen = false;
                    cm.PopupAnimation = PopupAnimation.Fade;

                    Border menuBox = new Border();
                    menuBox.Background = new SolidColorBrush(ColorOf(c.Prop.MenuBg));
                    menuBox.BorderBrush = new SolidColorBrush(Mix(ColorOf(c.Prop.MenuBg), Colors.Black, 0.12));
                    menuBox.BorderThickness = new Thickness(U(c, 1));
                    menuBox.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.MenuRadius)));
                    menuBox.Padding = new Thickness(U(c, 4));
                    menuBox.Effect = new DropShadowEffect
                    {
                        BlurRadius = U(c, 14),
                        ShadowDepth = U(c, 3),
                        Opacity = 0.18,
                        Color = Colors.Black
                    };

                    StackPanel menuPanel = new StackPanel();
                    menuBox.Child = menuPanel;
                    cm.Child = menuBox;

                    foreach (MenuEntry child in entry.Children)
                    {
                        if (child.IsSeparator)
                        {
                            Border sep = new Border();
                            sep.Height = U(c, 1);
                            sep.Margin = new Thickness(U(c, 8), U(c, 4), U(c, 8), U(c, 4));
                            sep.Background = new SolidColorBrush(Mix(ColorOf(c.Prop.MenuBg), Colors.Black, 0.18));
                            menuPanel.Children.Add(sep);
                            continue;
                        }

                        Border row = new Border();
                        row.Padding = new Thickness(U(c, 10), U(c, 5), U(c, 20), U(c, 5));
                        row.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.MenuRadius) / 2));
                        row.Background = Brushes.Transparent;
                        row.Cursor = child.Enabled ? Cursors.Hand : Cursors.Arrow;
                        if (!child.Enabled)
                            row.Opacity = 0.45;

                        Grid rowGrid = new Grid();
                        rowGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
                        rowGrid.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
                        rowGrid.ColumnDefinitions.Add(new ColumnDefinition());
                        row.Child = rowGrid;

                        TextBlock check = new TextBlock();
                        check.Text = child.Checked ? "\u2713" : "";
                        check.FontFamily = UiFont;
                        check.FontSize = U(c, Math.Max(6, c.Prop.MenuFontSize));
                        check.Foreground = new SolidColorBrush(ColorOf(c.Prop.MenuFg));
                        check.VerticalAlignment = VerticalAlignment.Center;
                        check.Width = U(c, 16);
                        Grid.SetColumn(check, 0);
                        rowGrid.Children.Add(check);

                        Border icon = new Border();
                        icon.Width = U(c, 16);
                        icon.Height = U(c, 16);
                        icon.Margin = new Thickness(U(c, 2), 0, U(c, 6), 0);
                        if (!string.IsNullOrEmpty(child.IconPath))
                            icon.Background = LoadImageBrush(child.IconPath, 1);
                        Grid.SetColumn(icon, 1);
                        rowGrid.Children.Add(icon);

                        TextBlock text = new TextBlock();
                        text.Text = child.Text;
                        text.FontFamily = UiFont;
                        text.FontSize = U(c, Math.Max(6, c.Prop.MenuFontSize));
                        ApplyTextFont(c, text, U(c, Math.Max(6, c.Prop.MenuFontSize)));
                        text.Foreground = new SolidColorBrush(ColorOf(c.Prop.MenuFg));
                        text.VerticalAlignment = VerticalAlignment.Center;
                        Grid.SetColumn(text, 2);
                        rowGrid.Children.Add(text);

                        if (child.Enabled)
                        {
                            row.MouseEnter += delegate
                            {
                                row.Background = new SolidColorBrush(Color.FromRgb(229, 241, 251));
                            };
                            row.MouseLeave += delegate { row.Background = Brushes.Transparent; };
                        }
                        string childText = child.Text;
                        row.MouseLeftButtonUp += delegate
                        {
                            if (!child.Enabled)
                                return;
                            cm.IsOpen = false;
                            Raise(c.Id, Const.EV_MENU, index, entry.Text + "/" + childText);
                        };
                        menuPanel.Children.Add(row);
                    }

                    cm.IsOpen = true;
                };

                panel.Children.Add(item);
            }
            return root;
        }

        private static Comp CompByHwnd(IntPtr hwnd)
        {
            if (hwnd == IntPtr.Zero)
                return null;
            foreach (Comp c in s_comps.Values)
                if (c.Hwnd == hwnd)
                    return c;
            return null;
        }

        private static FrameworkElement ContextHost(Comp target)
        {
            if (target == null)
                return null;
            if (target.Kind == Const.K_WINDOW)
                return target.Win;
            return target.Element;
        }

        private static void DetachContextMenu(Comp c)
        {
            if (c == null)
                return;
            FrameworkElement host = ContextHost(c.ContextTarget);
            if (host != null && c.ContextMenu != null && ReferenceEquals(host.ContextMenu, c.ContextMenu))
                host.ContextMenu = null;
            c.ContextMenu = null;
            c.ContextTarget = null;
        }

        private static void ApplyContextMenu(Comp c)
        {
            if (c == null || c.Kind != Const.K_MENU)
                return;
            DetachContextMenu(c);
            if (c.Prop.MenuMode == 0 || c.ContextTargetHandle == 0)
                return;

            Comp target = CompByHwnd(new IntPtr(c.ContextTargetHandle));
            FrameworkElement host = ContextHost(target);
            if (host == null)
            {
                Bridge.Log("context menu id=" + c.Id + " target not found hwnd=" + c.ContextTargetHandle);
                return;
            }

            ContextMenu cm = BuildContextMenu(c);
            if (cm == null)
                return;
            cm.PlacementTarget = host;
            host.ContextMenu = cm;
            c.ContextMenu = cm;
            c.ContextTarget = target;
        }

        private static object BuildContextMenuItem(Comp c, MenuEntry entry, int topIndex, string path)
        {
            if (entry.IsSeparator)
                return new Separator();

            MenuItem item = new MenuItem();
            item.Header = entry.Text;
            item.IsEnabled = entry.Enabled;
            item.IsCheckable = entry.Checked;
            item.IsChecked = entry.Checked;
            item.FontFamily = UiFont;
            item.FontSize = U(c, Math.Max(6, c.Prop.MenuFontSize));

            if (!string.IsNullOrEmpty(entry.IconPath))
            {
                Border icon = new Border();
                icon.Width = U(c, 16);
                icon.Height = U(c, 16);
                icon.Background = LoadImageBrush(entry.IconPath, 1);
                item.Icon = icon;
            }

            if (entry.Children.Count > 0)
            {
                foreach (MenuEntry child in entry.Children)
                {
                    string childPath = path + "/" + child.Text;
                    object childItem = BuildContextMenuItem(c, child, topIndex, childPath);
                    if (childItem is MenuItem)
                        item.Items.Add(childItem);
                    else if (childItem != null)
                        item.Items.Add(childItem);
                }
            }
            else
            {
                string leafPath = path;
                item.Click += delegate
                {
                    Raise(c.Id, Const.EV_MENU, topIndex, leafPath);
                };
            }
            return item;
        }

        private static ContextMenu BuildContextMenu(Comp c)
        {
            List<MenuEntry> entries = ParseMenuTree(Text.FromBytes(c.Prop.MenuItems));
            ContextMenu cm = new ContextMenu();
            cm.Background = new SolidColorBrush(ColorOf(c.Prop.MenuBg));
            cm.Foreground = new SolidColorBrush(ColorOf(c.Prop.MenuFg));
            cm.BorderBrush = new SolidColorBrush(Mix(ColorOf(c.Prop.MenuBg), Colors.Black, 0.12));
            cm.BorderThickness = new Thickness(U(c, 1));
            cm.Padding = new Thickness(U(c, 4));
            cm.FontFamily = UiFont;
            cm.FontSize = U(c, Math.Max(6, c.Prop.MenuFontSize));
            cm.HasDropShadow = true;
            cm.Placement = PlacementMode.MousePoint;
            cm.Closed += delegate { cm.Placement = PlacementMode.MousePoint; };

            for (int i = 0; i < entries.Count; i++)
            {
                object item = BuildContextMenuItem(c, entries[i], i, entries[i].Text);
                if (item != null)
                    cm.Items.Add(item);
            }
            return cm;
        }

        private static ImageBrush LoadImageBrush(Comp c)
        {
            return LoadImageBrush(Text.FromBytes(c.Prop.ImageFile), c.Prop.ImageMode);
        }

        private static ImageBrush LoadImageBrush(string path, int mode)
        {
            if (string.IsNullOrEmpty(path) || !File.Exists(path))
                return null;

            try
            {
                // 直接按字节解码，WPF 内置 PNG/JPEG/BMP/GIF 解码器都能处理；
                // 不用 UriSource，避免路径/文件锁导致 JPG 等格式加载失败。
                byte[] bytes = File.ReadAllBytes(path);
                BitmapImage img = new BitmapImage();
                using (MemoryStream ms = new MemoryStream(bytes))
                {
                    img.BeginInit();
                    img.CacheOption = BitmapCacheOption.OnLoad;
                    img.StreamSource = ms;
                    img.EndInit();
                }
                img.Freeze();

                ImageBrush brush = new ImageBrush(img);
                brush.Stretch = mode == 1 ? Stretch.Uniform
                              : mode == 2 ? Stretch.UniformToFill
                              : Stretch.Fill;
                brush.AlignmentX = AlignmentX.Center;
                brush.AlignmentY = AlignmentY.Center;
                return brush;
            }
            catch (Exception ex)
            {
                Bridge.Log("image load failed: " + path + " " + ex.Message);
                return null;
            }
        }

        private static ImageSource LoadWindowIcon(Comp c)
        {
            string path = Text.FromBytes(c.Prop.IconFile);
            if (string.IsNullOrEmpty(path) || !File.Exists(path))
                return null;
            try
            {
                if (path.EndsWith(".ico", StringComparison.OrdinalIgnoreCase))
                {
                    using (System.Drawing.Icon ico = new System.Drawing.Icon(path))
                    {
                        BitmapSource src = Imaging.CreateBitmapSourceFromHIcon(
                            ico.Handle, Int32Rect.Empty,
                            BitmapSizeOptions.FromEmptyOptions());
                        src.Freeze();
                        return src;
                    }
                }

                byte[] bytes = File.ReadAllBytes(path);
                BitmapImage img = new BitmapImage();
                using (MemoryStream ms = new MemoryStream(bytes))
                {
                    img.BeginInit();
                    img.CacheOption = BitmapCacheOption.OnLoad;
                    img.StreamSource = ms;
                    img.EndInit();
                }
                img.Freeze();
                return img;
            }
            catch (Exception ex)
            {
                Bridge.Log("window icon: " + path + " " + ex.Message);
                return null;
            }
        }

        // ------------------------------------------------------------------
        // 更新

        private static void Set(BridgeCommand cmd)
        {
            Comp c;
            if (!s_comps.TryGetValue(cmd.BridgeId, out c))
                return;

            string text = Text.FromBytes(cmd.Text);
            if (c.Kind == Const.K_MEDIA && cmd.PropId >= 900)
            {
                Media.Command(c, cmd.PropId, cmd.IntValue, text);
                return;
            }
            if (c.Kind == Const.K_WEB && cmd.PropId >= 1000)
            {
                Web.Command(c, cmd.PropId, cmd.IntValue, text);
                return;
            }
            if (c.Kind == Const.K_DRAW && cmd.PropId >= 1100)
            {
                Draw.Command(c, cmd.PropId, text);
                return;
            }
            if (c.Kind == Const.K_CHART && cmd.PropId >= 1200)
            {
                Chart.Command(c, cmd.PropId, text);
                return;
            }
            if (c.Kind == Const.K_ANIM && cmd.PropId >= 1300)
            {
                Animation.Command(c, cmd.PropId);
                return;
            }
            if (c.Kind == Const.K_TRANS && cmd.PropId >= 1400)
            {
                Trans.Command(c, cmd.PropId);
                return;
            }
            if ((c.Kind == Const.K_FLASH || c.Kind == Const.K_FLASH_PLAYER) && cmd.PropId >= 1500)
            {
                Flash.Command(c, cmd.PropId, text);
                return;
            }
            switch (cmd.PropId)
            {
                case Const.P_TITLE:          CopyString(ref c.Prop.Title, text); break;
                case Const.P_TEXT:           CopyString(ref c.Prop.Text, text); break;
                case Const.P_STATUS_RIGHT:   CopyString(ref c.Prop.StatusRight, text); break;
                case Const.P_NOTIFY_TYPE:    c.Prop.NotifyType = cmd.IntValue; break;
                case Const.P_NOTIFY_ICON:    CopyString(ref c.Prop.NotifyIcon, text); break;
                case Const.P_NOTIFY_CLOSABLE:c.Prop.NotifyClosable = cmd.IntValue; break;
                case Const.P_NOTIFY_AUTOCLOSE: c.Prop.NotifyAutoClose = cmd.IntValue; break;
                case Const.P_TOOL_ICON_SIZE: c.Prop.ToolIconSize = cmd.IntValue; break;
                case Const.P_TOOL_SHOWTEXT:  c.Prop.ToolShowText = cmd.IntValue; break;
                case Const.P_TOOL_ORIENT:    c.Prop.ToolOrient = cmd.IntValue; break;
                case Const.P_TOOL_SPACING:   c.Prop.ToolSpacing = cmd.IntValue; break;
                case Const.P_SHAPE_TYPE:     c.Prop.ShapeType = cmd.IntValue; break;
                case Const.P_SHAPE_FILL:     c.Prop.ShapeFill = (uint)cmd.IntValue; break;
                case Const.P_SHAPE_STROKE:   c.Prop.ShapeStroke = (uint)cmd.IntValue; break;
                case Const.P_SHAPE_STROKE_W: c.Prop.ShapeStrokeWidth = cmd.IntValue; break;
                case Const.P_SHAPE_PATH:     CopyString(ref c.Prop.ShapePath, text); break;
                case Const.P_SHAPE_OPACITY:  c.Prop.ShapeOpacity = cmd.IntValue; break;
                case Const.P_SHAPE_LINE_DIR: c.Prop.ShapeLineDir = cmd.IntValue; break;
                case Const.P_MEDIA_FILE:     CopyString(ref c.Prop.MediaFile, text); Media.Open(c, text); return;
                case Const.P_MEDIA_AUTOPLAY: c.Prop.MediaAutoplay = cmd.IntValue; break;
                case Const.P_MEDIA_LOOP:     c.Prop.MediaLoop = cmd.IntValue; Media.Apply(c); break;
                case Const.P_MEDIA_MUTE:     c.Prop.MediaMute = cmd.IntValue; Media.Apply(c); break;
                case Const.P_MEDIA_VOLUME:   c.Prop.MediaVolume = cmd.IntValue; Media.Apply(c); break;
                case Const.P_MEDIA_CONTROLS: c.Prop.MediaControls = cmd.IntValue; RebuildChild(c); return;
                case Const.P_MEDIA_FRAMEMODE:c.Prop.MediaFrameMode = cmd.IntValue; Media.RefreshLabels(c); break;
                case Const.P_MEDIA_STRETCH:  c.Prop.MediaStretch = cmd.IntValue; Media.Apply(c); break;
                case Const.P_MEDIA_TIME:     c.Prop.MediaTime = cmd.IntValue; Media.SeekTime(c, cmd.IntValue); return;
                case Const.P_MEDIA_FRAME:    c.Prop.MediaFrame = cmd.IntValue; Media.SeekFrame(c, cmd.IntValue); return;
                case Const.P_MEDIA_DURATION: c.Prop.MediaDuration = cmd.IntValue; break;
                case Const.P_MEDIA_FRAMES:   c.Prop.MediaFrames = cmd.IntValue; break;
                case Const.P_MEDIA_TRANSPARENT: c.Prop.MediaTransparent = cmd.IntValue; RebuildChild(c); return;
                case Const.P_WEB_URL:        CopyString(ref c.Prop.WebUrl, text); Web.Navigate(c, text); return;
                case Const.P_WEB_DEVTOOLS:   c.Prop.WebDevTools = cmd.IntValue; Web.Apply(c); return;
                case Const.P_WEB_USERDATA:   CopyString(ref c.Prop.WebUserData, text); return;
                case Const.P_WEB_CAPTURE:    c.Prop.WebCapture = cmd.IntValue; Web.Apply(c); return;
                case Const.P_WEB_FILTER:     CopyString(ref c.Prop.WebFilter, text); Web.Apply(c); return;
                case Const.P_WEB_REDIRECT:   CopyString(ref c.Prop.WebRedirect, text); Web.Apply(c); return;
                case Const.P_WEB_INTERCEPT:  c.Prop.WebIntercept = cmd.IntValue; Web.Apply(c); return;
                case Const.P_WEB_WS_CAPTURE:
                    c.Prop.WebWsCapture = cmd.IntValue;
                    if (cmd.IntValue != 0) Web.InstallWebSocket(c);
                    return;
                case Const.P_WEB_WS_RULES:
                    CopyString(ref c.Prop.WebWsRules, text);
                    c.WebWsRules = text;
                    Web.UpdateWebSocketRules(c);
                    return;
                case Const.P_WEB_INJECT:     CopyString(ref c.Prop.WebInject, text); Web.Inject(c, text); return;
                case Const.P_WEB_RADIUS:     c.Prop.WebRadius = cmd.IntValue; Web.ApplyRadius(c); return;
                case Const.P_DRAW_PEN:       c.Prop.DrawPen = cmd.IntValue; Draw.Apply(c); return;
                case Const.P_DRAW_WIDTH:     c.Prop.DrawWidth = cmd.IntValue; Draw.Apply(c); return;
                case Const.P_DRAW_MODE:      c.Prop.DrawMode = cmd.IntValue; Draw.Apply(c); return;
                case Const.P_DRAW_READONLY:  c.Prop.DrawReadonly = cmd.IntValue; Draw.Apply(c); return;
                case Const.P_CHART_TYPE:     c.Prop.ChartType = cmd.IntValue; Chart.Apply(c); return;
                case Const.P_CHART_DATA:     CopyString(ref c.Prop.ChartData, text); Chart.Apply(c); return;
                case Const.P_CHART_TITLE:    CopyString(ref c.Prop.ChartTitle, text); Chart.Apply(c); return;
                case Const.P_CHART_LEGEND:   c.Prop.ChartLegend = cmd.IntValue; Chart.Apply(c); return;
                case Const.P_CHART_VALUES:   c.Prop.ChartValues = cmd.IntValue; Chart.Apply(c); return;
                case Const.P_CHART_GRID:     c.Prop.ChartGrid = cmd.IntValue; Chart.Apply(c); return;
                case Const.P_CHART_COLOR1:   c.Prop.ChartColor1 = cmd.IntValue; Chart.Apply(c); return;
                case Const.P_CHART_COLOR2:   c.Prop.ChartColor2 = cmd.IntValue; Chart.Apply(c); return;
                case Const.P_CHART_COLOR3:   c.Prop.ChartColor3 = cmd.IntValue; Chart.Apply(c); return;
                case Const.P_ANIM_TARGET:    c.Prop.AnimTarget = cmd.IntValue; Animation.Stop(c); return;
                case Const.P_ANIM_PROP:      c.Prop.AnimProp = cmd.IntValue; return;
                case Const.P_ANIM_FROM:      c.Prop.AnimFrom = cmd.DoubleValue; return;
                case Const.P_ANIM_TO:        c.Prop.AnimTo = cmd.DoubleValue; return;
                case Const.P_ANIM_DURATION:  c.Prop.AnimDuration = cmd.IntValue; return;
                case Const.P_ANIM_DELAY:     c.Prop.AnimDelay = cmd.IntValue; return;
                case Const.P_ANIM_EASING:    c.Prop.AnimEasing = cmd.IntValue; return;
                case Const.P_ANIM_LOOP:      c.Prop.AnimLoop = cmd.IntValue; return;
                case Const.P_ANIM_AUTOREVERSE: c.Prop.AnimAutoReverse = cmd.IntValue; return;
                case Const.P_ANIM_AUTOSTART: c.Prop.AnimAutoStart = cmd.IntValue; return;
                case Const.P_TRANS_TARGET:   c.Prop.TransTarget = cmd.IntValue; Trans.Apply(c); return;
                case Const.P_TRANS_ROTATE:   c.Prop.TransRotate = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_SCALEX:   c.Prop.TransScaleX = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_SCALEY:   c.Prop.TransScaleY = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_TRANSLATEX: c.Prop.TransTranslateX = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_TRANSLATEY: c.Prop.TransTranslateY = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_SKEWX:    c.Prop.TransSkewX = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_SKEWY:    c.Prop.TransSkewY = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_ORIGINX:  c.Prop.TransOriginX = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_ORIGINY:  c.Prop.TransOriginY = cmd.DoubleValue; Trans.Apply(c); return;
                case Const.P_TRANS_AUTOAPPLY: c.Prop.TransAutoApply = cmd.IntValue; return;
                case Const.P_FLASH_URL:       CopyString(ref c.Prop.FlashUrl, text); Flash.Load(c, text); return;
                case Const.P_FLASH_ENGINE:    c.Prop.FlashEngine = cmd.IntValue; return;
                case Const.P_FLASH_AUTOPLAY:  c.Prop.FlashAutoplay = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_LOOP:      c.Prop.FlashLoop = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_SCALE:     c.Prop.FlashScale = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_CONTROLS:  c.Prop.FlashControls = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_MUTE:      c.Prop.FlashMute = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_FULLSCREEN: c.Prop.FlashFullscreen = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_RUFFLE_DIR: CopyString(ref c.Prop.FlashRuffleDir, text); Flash.Reload(c); return;
                case Const.P_FLASH_VARS:      CopyString(ref c.Prop.FlashVars, text); Flash.Reload(c); return;
                case Const.P_FLASH_REDIRECT:  CopyString(ref c.Prop.FlashRedirect, text); Flash.SetRedirect(c, text); return;
                case Const.P_FLASH_MENU:      c.Prop.FlashMenu = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_MOVIE_DATA: CopyString(ref c.Prop.FlashMovieData, text); Flash.Reload(c); return;
                case Const.P_FLASH_SCRIPT_ACCESS: c.Prop.FlashScriptAccess = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_SW_REMOTE: CopyString(ref c.Prop.FlashSwRemote, text); Flash.Reload(c); return;
                case Const.P_FLASH_EMBED_MOVIE: c.Prop.FlashEmbedMovie = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_DEVICE_FONT: c.Prop.FlashDeviceFont = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_BASE:      CopyString(ref c.Prop.FlashBase, text); Flash.Reload(c); return;
                case Const.P_FLASH_SALIGN:    CopyString(ref c.Prop.FlashSAlign, text); Flash.Reload(c); return;
                case Const.P_FLASH_WMODE:     c.Prop.FlashWMode = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_ALIGN_MODE: c.Prop.FlashAlignMode = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_QUALITY:   c.Prop.FlashQuality = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_CURRENT_FRAME: c.Prop.FlashCurrentFrame = cmd.IntValue; Flash.GotoFrame(c, cmd.IntValue); return;
                case Const.P_FLASH_PLAYING:   c.Prop.FlashPlaying = cmd.IntValue; Flash.SetPlaying(c, cmd.IntValue != 0); return;
                case Const.P_FLASH_TAB_ORDER: c.Prop.FlashTabOrder = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_FLASH_BGCOLOR:   c.Prop.FlashBgColor = cmd.IntValue; Flash.Reload(c); return;
                case Const.P_WIN_TRANSPARENT: c.Prop.WinTransparent = cmd.IntValue; break;
                case Const.P_SOLID_TOPLINE:
                    c.Prop.SolidTopLine = cmd.IntValue;
                    ApplyChromeState(c);
                    break;
                case Const.P_MENU_ITEMS:     CopyString(ref c.Prop.MenuItems, text); break;
                case Const.P_BG:
                    c.Prop.Bg = (uint)cmd.IntValue;
                    if (c.Kind == Const.K_DRAW) Draw.Apply(c);
                    if (c.Kind == Const.K_CHART) Chart.Apply(c);
                    if (c.Kind == Const.K_FLASH || c.Kind == Const.K_FLASH_PLAYER) Flash.ApplySkin(c);
                    break;
                case Const.P_FG:
                    c.Prop.Fg = (uint)cmd.IntValue;
                    if (c.Kind == Const.K_CHART) Chart.Apply(c);
                    break;
                case Const.P_BORDER:
                    c.Prop.Border = (uint)cmd.IntValue;
                    if (c.Kind == Const.K_DRAW) Draw.Apply(c);
                    if (c.Kind == Const.K_CHART) Chart.Apply(c);
                    if (c.Kind == Const.K_FLASH || c.Kind == Const.K_FLASH_PLAYER) Flash.ApplySkin(c);
                    break;
                case Const.P_MENU_BG:        c.Prop.MenuBg = (uint)cmd.IntValue; break;
                case Const.P_MENU_FG:        c.Prop.MenuFg = (uint)cmd.IntValue; break;
                case Const.P_EFFECT_COLOR:   c.Prop.EffectColor = (uint)cmd.IntValue; c.Prop.EffectAlpha = 255; break;
                case Const.P_RADIUS:
                    c.Prop.Radius = cmd.IntValue;
                    if (c.Kind == Const.K_DRAW) Draw.Apply(c);
                    if (c.Kind == Const.K_CHART) Chart.Apply(c);
                    if (c.Kind == Const.K_FLASH || c.Kind == Const.K_FLASH_PLAYER) Flash.ApplySkin(c);
                    break;
                case Const.P_PADDING:        c.Prop.Padding = cmd.IntValue; break;
                case Const.P_FONTSIZE:
                    c.Prop.FontSize = cmd.IntValue;
                    if (c.Kind == Const.K_CHART) Chart.Apply(c);
                    break;
                case Const.P_MENU_FONT:      c.Prop.MenuFontSize = cmd.IntValue; break;
                case Const.P_MENU_RADIUS:    c.Prop.MenuRadius = cmd.IntValue; break;
                case Const.P_EFFECT:         c.Prop.Effect = cmd.IntValue; break;
                case Const.P_EFFECT_BLUR:    c.Prop.EffectBlur = cmd.IntValue; break;
                case Const.P_EFFECT_DEPTH:   c.Prop.EffectDepth = cmd.IntValue; break;
                case Const.P_EFFECT_DIR:     c.Prop.EffectDir = cmd.IntValue; break;
                case Const.P_EFFECT_OPACITY: c.Prop.EffectOpacity = cmd.IntValue; break;
                case Const.P_ENABLED:        c.Prop.Enabled = cmd.IntValue; break;
                case Const.P_BORDERLESS:     c.Prop.Borderless = cmd.IntValue; break;
                case Const.P_ANIMATE:        c.Prop.Animate = cmd.IntValue; break;
                case Const.P_HIDE_HOST:      c.Prop.HideHost = cmd.IntValue; break;
                case Const.P_IMAGE:          CopyString(ref c.Prop.ImageFile, text);
                    if (!string.IsNullOrEmpty(text)) c.Prop.Effect = 0; break;
                case Const.P_IMAGE_MODE:     c.Prop.ImageMode = cmd.IntValue; break;
                case Const.P_MOVABLE:        c.Prop.Movable = cmd.IntValue; break;
                case Const.P_BTN_MIN:        c.Prop.BtnMin = cmd.IntValue; break;
                case Const.P_BTN_MAX:        c.Prop.BtnMax = cmd.IntValue; break;
                case Const.P_BTN_CLOSE:      c.Prop.BtnClose = cmd.IntValue; break;
                case Const.P_DPI_SCALE:
                    c.Prop.DpiScale = cmd.IntValue;
                    if (c.Kind == Const.K_DRAW) Draw.Apply(c);
                    if (c.Kind == Const.K_CHART) Chart.Apply(c);
                    if (c.Kind == Const.K_FLASH || c.Kind == Const.K_FLASH_PLAYER) Flash.ApplySkin(c);
                    break;
                case Const.P_MENU_ORIENT:    c.Prop.MenuOrient = cmd.IntValue; break;
                case Const.P_MENU_IMAGE:     CopyString(ref c.Prop.MenuImage, text); break;
                case Const.P_MENU_IMAGE_MODE:c.Prop.MenuImageMode = cmd.IntValue; break;
                case Const.P_MENU_OPACITY:   c.Prop.MenuOpacity = cmd.IntValue; break;
                case Const.P_MENU_BLUR:
                    c.Prop.MenuBlur = cmd.IntValue;
                    if (c.Kind == Const.K_WINDOW)
                    {
                        ApplyEffect(c);
                        RestartBackdropTimer(c);
                    }
                    break;
                case Const.P_MENU_IN_TITLE:
                    c.Prop.MenuOrient = (c.Prop.MenuOrient & 1) | (cmd.IntValue != 0 ? 2 : 0);
                    break;
                case Const.P_MENU_ALIGN:
                    c.Prop.MenuOrient = (c.Prop.MenuOrient & ~0x30) | ((cmd.IntValue & 3) << 4);
                    break;
                case Const.P_MENU_MODE:
                    c.Prop.MenuMode = cmd.IntValue != 0 ? 1 : 0;
                    break;
                case Const.P_CONTEXT_TARGET:
                    c.ContextTargetHandle = cmd.IntValue;
                    ApplyContextMenu(c);
                    return;
                case Const.P_CONTEXT_TARGET_ID:
                    c.Prop.CtxTargetUnitId = (uint)cmd.IntValue;
                    return;
                case Const.P_CONTEXT_OPEN:
                    if (c.ContextMenu != null)
                    {
                        FrameworkElement host = ContextHost(c.ContextTarget);
                        if (host != null)
                        {
                            c.ContextMenu.PlacementTarget = host;
                            c.ContextMenu.Placement = PlacementMode.Bottom;
                        }
                        c.ContextMenu.IsOpen = true;
                    }
                    return;
                case Const.P_FONT_NAME:      CopyString(ref c.Prop.FontName, text); break;
                case Const.P_FONT_BOLD:      c.Prop.FontBold = cmd.IntValue; break;
                case Const.P_FONT_ITALIC:    c.Prop.FontItalic = cmd.IntValue; break;
                case Const.P_FONT_UNDERLINE: c.Prop.FontUnderline = cmd.IntValue; break;
                case Const.P_TEXT_ALIGN:     c.Prop.TextAlign = cmd.IntValue; break;
                case Const.P_TEXT_VALIGN:    c.Prop.TextValign = cmd.IntValue; break;
                case Const.P_GRID_COLS:      CopyString(ref c.Prop.GridCols, text); break;
                case Const.P_GRID_ROWS:      CopyString(ref c.Prop.GridRows, text); break;
                case Const.P_GRID_GAP_X:     c.Prop.GridGapX = cmd.IntValue; break;
                case Const.P_GRID_GAP_Y:     c.Prop.GridGapY = cmd.IntValue; break;
                case Const.P_STACK_ORIENT:   c.Prop.StackOrient = cmd.IntValue; break;
                case Const.P_STACK_SPACING:  c.Prop.StackSpacing = cmd.IntValue; break;
                case Const.P_STACK_STRETCH:  c.Prop.StackStretch = cmd.IntValue; break;
                case Const.P_WRAP_ORIENT:    c.Prop.WrapOrient = cmd.IntValue; break;
                case Const.P_WRAP_GAP_X:     c.Prop.WrapGapX = cmd.IntValue; break;
                case Const.P_WRAP_GAP_Y:     c.Prop.WrapGapY = cmd.IntValue; break;
                case Const.P_DOCK_EDGE:      c.Prop.DockEdge = cmd.IntValue; break;
                case Const.P_GRID_ROW:       c.Prop.GridRow = cmd.IntValue; break;
                case Const.P_GRID_COL:       c.Prop.GridCol = cmd.IntValue; break;
                case Const.P_GRID_ROWSPAN:   c.Prop.GridRowSpan = cmd.IntValue; break;
                case Const.P_GRID_COLSPAN:   c.Prop.GridColSpan = cmd.IntValue; break;
                case Const.P_TAB_INDEX:      c.Prop.TabIndex = cmd.IntValue; break;
                case Const.P_TAB_ITEMS:      CopyString(ref c.Prop.TabItems, text); break;
                case Const.P_EXPANDED:       c.Prop.Expanded = cmd.IntValue; break;
                case Const.P_PAGE:           c.Prop.PageIndex = cmd.IntValue; break;
                case Const.P_TAB_HEADER_POS: c.Prop.TabHeaderPos = cmd.IntValue; break;
                case Const.P_TAB_TEXT_VERT:  c.Prop.TabTextVert = cmd.IntValue; break;
                case Const.P_TAB_HIDE_HEAD:  c.Prop.TabHideHeader = cmd.IntValue; break;
                case Const.P_TAB_HEADER_BG:  c.Prop.TabHeaderBg = (uint)cmd.IntValue; break;
                case Const.P_TAB_HEADER_SEL: c.Prop.TabHeaderSel = (uint)cmd.IntValue; break;
                case Const.P_TAB_HEADER_FG:  c.Prop.TabHeaderFg = (uint)cmd.IntValue; break;
                case Const.P_TAB_HEADER_IMG: CopyString(ref c.Prop.TabImageFile, text); break;
                case Const.P_TAB_PAGE_BG:    c.Prop.TabPageBg = (uint)cmd.IntValue; break;
                case Const.P_TAB_DEF_COLORS: c.Prop.TabDefaultColors = cmd.IntValue; break;
                case Const.P_TAB_HEADER_W:   c.Prop.TabHeaderW = cmd.IntValue; break;
                case Const.P_TAB_HEADER_H:   c.Prop.TabHeaderH = cmd.IntValue; break;
                case Const.P_TAB_NAV:        c.Prop.TabHeaderNav = cmd.IntValue; break;
                case Const.P_TRANSPARENT_BG: c.Prop.LabelTransparent = cmd.IntValue; break;
                case Const.P_LABEL_BORDERLESS: c.Prop.LabelBorderless = cmd.IntValue; break;
                case Const.P_BORDER_WIDTH:   c.Prop.LabelBorderWidth = cmd.IntValue; break;
                case Const.P_LABEL_FROST:    c.Prop.LabelFrost = cmd.IntValue; break;
                case Const.P_FROST_BLUR:     c.Prop.LabelFrostBlur = cmd.IntValue; break;
                case Const.P_EDIT_HINT:      CopyString(ref c.Prop.EditHint, text); break;
                case Const.P_EDIT_MULTILINE: c.Prop.EditMultiline = cmd.IntValue; break;
                case Const.P_EDIT_READONLY:  c.Prop.EditReadOnly = cmd.IntValue; break;
                case Const.P_EDIT_MAXLEN:    c.Prop.EditMaxLength = cmd.IntValue; break;
                case Const.P_PWD_CHAR:       CopyString(ref c.Prop.PasswordChar, text); break;
                case Const.P_CHECKED:
                    c.Prop.CheckedState = cmd.IntValue;
                    if (c.Kind == Const.K_RADIO && cmd.IntValue != 0)
                        UncheckRadioSiblings(c);
                    break;
                case Const.P_CHECKED_BG:      c.Prop.CheckedBg = (uint)cmd.IntValue; break;
                case Const.P_CHECKED_FG:      c.Prop.CheckedFg = (uint)cmd.IntValue; break;
                case Const.P_SEL_INDEX:       c.Prop.SelectedIndex = cmd.IntValue; break;
                case Const.P_NUMBER_VALUE:    c.Prop.NumberValue = cmd.DoubleValue; break;
                case Const.P_NUMBER_MIN:      c.Prop.NumberMin = cmd.DoubleValue; break;
                case Const.P_NUMBER_MAX:      c.Prop.NumberMax = cmd.DoubleValue; break;
                case Const.P_NUMBER_STEP:     c.Prop.NumberStep = cmd.DoubleValue; break;
                case Const.P_NUMBER_DECIMALS: c.Prop.NumberDecimals = cmd.IntValue; break;
                case Const.P_SLIDER_MIN:      c.Prop.SliderMin = cmd.DoubleValue; break;
                case Const.P_SLIDER_MAX:      c.Prop.SliderMax = cmd.DoubleValue; break;
                case Const.P_SLIDER_VALUE:    c.Prop.SliderValue = cmd.DoubleValue; break;
                case Const.P_SLIDER_STEP:     c.Prop.SliderStep = cmd.DoubleValue; break;
                case Const.P_SLIDER_ORIENT:   c.Prop.SliderOrient = cmd.IntValue; break;
                case Const.P_SLIDER_SHOWVALUE:c.Prop.SliderShowValue = cmd.IntValue; break;
                case Const.P_PROGRESS_MIN:    c.Prop.ProgressMin = cmd.DoubleValue; break;
                case Const.P_PROGRESS_MAX:    c.Prop.ProgressMax = cmd.DoubleValue; break;
                case Const.P_PROGRESS_VALUE:  c.Prop.ProgressValue = cmd.DoubleValue; break;
                case Const.P_PROGRESS_ORIENT: c.Prop.ProgressOrient = cmd.IntValue; break;
                case Const.P_PROGRESS_SHOWTEXT:c.Prop.ProgressShowText = cmd.IntValue; break;
                case Const.P_PROGRESS_INDETERMINATE:c.Prop.ProgressIndeterminate = cmd.IntValue; break;
                case Const.P_PROGRESS_SYSTEMSTYLE:c.Prop.ProgressSystemStyle = cmd.IntValue; break;
                case Const.P_PROGRESS_BGIMAGE:CopyString(ref c.Prop.ProgressBgImage, text); break;
                case Const.P_PROGRESS_FILLIMAGE:CopyString(ref c.Prop.ProgressFillImage, text); break;
                case Const.P_PROGRESS_THUMBIMAGE:CopyString(ref c.Prop.ProgressThumbImage, text); break;
                case Const.P_PROGRESS_IMAGEMODE:c.Prop.ProgressImageMode = cmd.IntValue; break;
                case Const.P_IMAGE_SOURCE:    CopyString(ref c.Prop.ImageSource, text); break;
                case Const.P_IMAGE_ANIM:      CopyString(ref c.Prop.ImageAnim, text); break;
                case Const.P_LINK_TEXT:       CopyString(ref c.Prop.Text, text); break;
                case Const.P_LINK_URL:        CopyString(ref c.Prop.LinkUrl, text); break;
                case Const.P_LINK_VISITED:    c.Prop.LinkVisited = (uint)cmd.IntValue; break;
                case Const.P_LINK_HOVER:      c.Prop.LinkHover = (uint)cmd.IntValue; break;
                case Const.P_TIP_TEXT:        CopyString(ref c.Prop.Text, text); break;
                case Const.P_TIP_AUTOHIDE:    c.Prop.TipAutoHide = cmd.IntValue; break;
                case Const.P_TIP_VISIBLE:     c.Prop.TipVisible = cmd.IntValue; break;
                case Const.P_SEP_ORIENT:      c.Prop.SepOrient = cmd.IntValue; break;
                case Const.P_SEP_THICKNESS:   c.Prop.SepThickness = cmd.IntValue; break;
                case Const.P_SEP_COLOR:       c.Prop.SepColor = (uint)cmd.IntValue; break;
                case Const.P_DATE_TEXT:      CopyString(ref c.Prop.DateText, text); break;
                case Const.P_DATE_FORMAT:    CopyString(ref c.Prop.DateFormat, text); break;
                case Const.P_DATE_MIN:       CopyString(ref c.Prop.DateMin, text); break;
                case Const.P_DATE_MAX:       CopyString(ref c.Prop.DateMax, text); break;
                case Const.P_DATE_SHOWWEEK:  c.Prop.DateShowWeek = cmd.IntValue; break;
                case Const.P_DATE_EDITABLE:  c.Prop.DateEditable = cmd.IntValue; break;
                case Const.P_DATE_OPEN:
                    if (c.DateBox != null) c.DateBox.IsDropDownOpen = true;
                    return;
                case Const.P_CAL_DATE:       CopyString(ref c.Prop.CalDate, text); break;
                case Const.P_CAL_MIN:        CopyString(ref c.Prop.CalMin, text); break;
                case Const.P_CAL_MAX:        CopyString(ref c.Prop.CalMax, text); break;
                case Const.P_CAL_SHOWWEEK:   c.Prop.CalShowWeek = cmd.IntValue; break;
                case Const.P_CAL_SHOWTODAY:  c.Prop.CalShowToday = cmd.IntValue; break;
                case Const.P_CAL_MODE:       c.Prop.CalMode = cmd.IntValue; break;
                case Const.P_COLOR_VALUE:    c.Prop.ColorValue = (uint)cmd.IntValue; break;
                case Const.P_COLOR_ALPHA:    c.Prop.ColorAlpha = cmd.IntValue; break;
                case Const.P_COLOR_SHOWALPHA: c.Prop.ColorShowAlpha = cmd.IntValue; break;
                case Const.P_COLOR_PRESETS:  CopyString(ref c.Prop.ColorPresets, text); break;
                case Const.P_COLOR_PANEL:    c.Prop.ColorPanelMode = cmd.IntValue; break;
                case Const.P_SOLID_REGION:   c.Prop.SolidRegion = cmd.IntValue; break;
                case Const.P_SOLID_RADIUS:   c.Prop.SolidRadius = cmd.IntValue; break;
                case Const.P_ICON:           CopyString(ref c.Prop.IconFile, text); break;
                case Const.P_SPIN_STYLE:     c.Prop.SpinStyle = cmd.IntValue; break;
                case Const.P_SPIN_WIDTH:     c.Prop.SpinWidth = cmd.IntValue; break;
                case Const.P_SPIN_RADIUS:    c.Prop.SpinRadius = cmd.IntValue; break;
                case Const.P_SPIN_SPEED:     c.Prop.SpinSpeed = cmd.IntValue; break;
                case Const.P_SPIN_AUTO:      c.Prop.SpinAuto = cmd.IntValue; break;
                case Const.P_LIST_ITEMS:     CopyString(ref c.Prop.ListItems, text);
                    c.VirtualRows = null; c.TableFilterCol = -1; c.TableFilterKey = ""; break;
                case Const.P_LIST_SELECTED:  c.Prop.ListSelected = cmd.IntValue; break;
                case Const.P_LIST_MULTI:     c.Prop.ListMulti = cmd.IntValue; break;
                case Const.P_LIST_SCROLL:    c.Prop.ListScroll = cmd.IntValue; break;
                case Const.P_VIEW_COLUMNS:   CopyString(ref c.Prop.ViewColumns, text); break;
                case Const.P_VIEW_MODE:      c.Prop.ViewMode = cmd.IntValue; break;
                case Const.P_TABLE_ALT_BG:   c.Prop.TableAltBg = (uint)cmd.IntValue; break;
                case Const.P_TABLE_EDITABLE: c.Prop.TableEditable = cmd.IntValue; break;
                case Const.P_TABLE_ROWNO:    c.Prop.TableRowNo = cmd.IntValue; break;
                case Const.P_PAGER_MODE:     c.Prop.PagerMode = cmd.IntValue; break;
                case Const.P_PAGER_PAGE:     c.Prop.PagerPage = cmd.IntValue; break;
                case Const.P_PAGER_SIZE:     c.Prop.PagerSize = cmd.IntValue; break;
                case Const.P_PAGER_TOTAL:    c.Prop.PagerTotal = cmd.IntValue; break;
                case Const.P_PAGER_PAGES:    c.Prop.PagerPages = cmd.IntValue; break;
                case Const.P_BIND_SOURCE:    return;   // 原生负责解析并推送行数据
                case Const.P_BIND_PAGER:     return;
                case Const.P_BIND_SOURCE_ID: c.Prop.BindUnitId = (uint)cmd.IntValue; break;
                case Const.P_BIND_PAGER_ID:  c.Prop.BindPagerUnitId = (uint)cmd.IntValue; break;
                case Const.P_BIND_AUTO_COLUMNS: c.Prop.BindAutoColumns = cmd.IntValue; break;
                case Const.P_BIND_AUTO_REFRESH: c.Prop.BindAutoRefresh = cmd.IntValue; break;
                case Const.P_TABLE_FILTER:
                    c.TableFilterKey = "";
                    c.TableFilterCol = -1;
                    if (!string.IsNullOrEmpty(text))
                    {
                        string[] parts = text.Split(new char[] { '|' }, 3);
                        if (parts.Length >= 3)
                        {
                            int.TryParse(parts[0], out c.TableFilterCol);
                            int.TryParse(parts[1], out c.TableFilterMode);
                            c.TableFilterKey = parts[2];
                        }
                    }
                    break;
                case Const.P_VIEW_IMPORT:
                    try
                    {
                        if (File.Exists(text))
                            c.VirtualRows = File.ReadAllLines(text, Encoding.UTF8);
                    }
                    catch (Exception ex)
                    {
                        Bridge.Log("view import: " + ex.Message);
                    }
                    c.VirtualStructure = cmd.IntValue;
                    c.Prop.ListSelected = 0;
                    c.TableFilterCol = -1;
                    c.TableFilterKey = "";
                    break;
                case Const.P_SPIN_PLAYING:
                    c.Prop.SpinPlaying = cmd.IntValue;
                    if (cmd.IntValue != 0)
                        StartLoading(c);
                    else
                        StopLoading(c);
                    return;
                case Const.P_COLOR_OPEN:
                    if (c.OpenPalette != null) c.OpenPalette();
                    return;
                case Const.P_COMBO_SET:       SetComboItem(c, cmd.IntValue, text, 0); return;
                case Const.P_COMBO_INSERT:    SetComboItem(c, cmd.IntValue, text, 1); return;
                case Const.P_COMBO_REMOVE:    SetComboItem(c, cmd.IntValue, text, 2); return;
                case Const.P_COMBO_ITEMS:     CopyString(ref c.Prop.ComboItems, text); break;
                case Const.P_EDITABLE:        c.Prop.ComboEditable = cmd.IntValue; break;
                case Const.P_RADIO_GROUP:    CopyString(ref c.Prop.RadioGroup, text); break;
                case Const.P_APPEND_TEXT:    AppendText(c, text); return;
                case Const.P_APPEND_RTF:     AppendRtfFile(c, text); return;
                case Const.P_SET_RTF:        SetRtfFile(c, text); return;
                case Const.P_APPEND_IMAGE:   AppendImageFile(c, text); return;
                case Const.P_CLEAR:          ClearContent(c); return;
                case Const.P_EXPORT_TEXT:    ExportTextFile(c, text); return;
                case Const.P_IMPORT_TEXT:    ImportTextFile(c, text); return;
                case Const.P_EXPORT_RTF:     ExportRtfFile(c, text); return;
                case Const.P_IMPORT_RTF:     ImportRtfFile(c, text); return;
                default: return;
            }

            if (c.Kind == Const.K_RICHTEXT)
            {
                if (cmd.PropId == Const.P_TEXT)
                {
                    c.RichRtf = null;
                }
                else if (IsRichInPlaceProp(cmd.PropId) && c.RichBox != null)
                {
                    ApplyRichStyle(c, cmd.PropId);
                    RelayoutOwner(c);
                    return;
                }
                else if (c.RichBox != null)
                {
                    string rtf = CaptureRichRtf(c.RichBox);
                    if (rtf != null)
                        c.RichRtf = rtf;
                }
            }

            if (c.Kind == Const.K_WINDOW)
            {
                if (cmd.PropId == Const.P_DPI_SCALE)
                    RecomputeScale(c);
                if (cmd.PropId == Const.P_BTN_MIN || cmd.PropId == Const.P_BTN_MAX ||
                    cmd.PropId == Const.P_BTN_CLOSE || cmd.PropId == Const.P_MOVABLE ||
                    cmd.PropId == Const.P_BORDERLESS || cmd.PropId == Const.P_ICON)
                    RebuildTitleBar(c);
                ApplyWindowStyle(c);
                ApplyEffect(c);
                ApplyWindowGeometry(c);
                ApplyAero(c);
                RefreshBackdrop(c);
                SchedulePaletteSnapshot(c);
            }
            else
            {
                if (cmd.PropId == Const.P_DPI_SCALE)
                {
                    Comp owner;
                    if (s_comps.TryGetValue(c.OwnerId, out owner))
                        c.Scale = c.Prop.DpiScale != 0 ? owner.Scale : 1.0;
                }
                if (c.Kind == Const.K_LISTBOX || c.Kind == Const.K_LISTVIEW || c.Kind == Const.K_TABLE || c.Kind == Const.K_TREE)
                    c.SuppressListEvent = true;
                RebuildChild(c);
                RelayoutOwner(c);
                if (c.Kind == Const.K_MENU)
                    ApplyContextMenu(c);
            }
        }

        private static void AppendText(Comp c, string text)
        {
            if (string.IsNullOrEmpty(text) || c.Prop.EditReadOnly != 0)
                return;
            if (c.Kind == Const.K_RICHTEXT && c.RichBox != null)
            {
                RichTextBox rtb = c.RichBox;
                rtb.CaretPosition = rtb.Document.ContentEnd;
                rtb.Selection.Select(rtb.CaretPosition, rtb.CaretPosition);
                rtb.Selection.Text = text;
            }
            else if (c.Kind == Const.K_EDIT && c.EditBox != null)
            {
                c.EditBox.Text += text;
                c.EditBox.CaretIndex = c.EditBox.Text.Length;
            }
            else if (c.Kind == Const.K_PASSWORD && c.PwdBox != null)
            {
                c.PwdBox.Password += text;
            }
        }

        private static string ReadTempRtf(string path)
        {
            try
            {
                if (string.IsNullOrEmpty(path) || !File.Exists(path))
                    return null;
                string text = File.ReadAllText(path, Encoding.UTF8);
                File.Delete(path);
                return text;
            }
            catch (Exception ex)
            {
                Bridge.Log("rich read temp: " + ex.Message);
                return null;
            }
        }

        private static void AppendRtfFile(Comp c, string path)
        {
            string rtf = ReadTempRtf(path);
            if (string.IsNullOrEmpty(rtf) || c.Kind != Const.K_RICHTEXT || c.RichBox == null)
                return;
            RichTextBox rtb = c.RichBox;
            rtb.CaretPosition = rtb.Document.ContentEnd;
            rtb.Selection.Select(rtb.CaretPosition, rtb.CaretPosition);
            LoadRtfIntoSelection(rtb, rtf);
        }

        private static void SetRtfFile(Comp c, string path)
        {
            string rtf = ReadTempRtf(path);
            if (string.IsNullOrEmpty(rtf) || c.Kind != Const.K_RICHTEXT || c.RichBox == null)
                return;
            RichTextBox rtb = c.RichBox;
            c.SuppressRichChanged = true;
            try
            {
                rtb.Document = new FlowDocument { PagePadding = new Thickness(0) };
                if (!LoadRichRtf(rtb, rtf))
                    rtb.Document = CreateRichDocument(c, U(c, Math.Max(6, c.Prop.FontSize)));
                c.RichRtf = rtf;
            }
            finally { c.SuppressRichChanged = false; }
            CopyString(ref c.Prop.Text, RichTextOf(rtb));
        }

        private static void AppendImageFile(Comp c, string path)
        {
            if (c.Kind != Const.K_RICHTEXT || c.RichBox == null ||
                string.IsNullOrEmpty(path) || !File.Exists(path))
                return;
            try
            {
                BitmapImage bi = new BitmapImage();
                bi.BeginInit();
                bi.UriSource = new Uri(Path.GetFullPath(path), UriKind.Absolute);
                bi.CacheOption = BitmapCacheOption.OnLoad;
                bi.EndInit();
                RichTextBox rtb = c.RichBox;
                rtb.CaretPosition = rtb.Document.ContentEnd;
                rtb.Selection.Select(rtb.CaretPosition, rtb.CaretPosition);
                InsertRichImage(rtb, bi);
            }
            catch (Exception ex)
            {
                Bridge.Log("rich append image: " + ex.Message);
            }
        }

        private static void ClearContent(Comp c)
        {
            if (c.Prop.EditReadOnly != 0)
                return;
            if (c.Kind == Const.K_RICHTEXT && c.RichBox != null)
            {
                c.RichBox.Document = new FlowDocument { PagePadding = new Thickness(0) };
                c.RichBox.Document.Blocks.Add(new Paragraph());
                c.RichRtf = null;
            }
            else if (c.Kind == Const.K_EDIT && c.EditBox != null)
            {
                c.EditBox.Text = string.Empty;
            }
            else if (c.Kind == Const.K_PASSWORD && c.PwdBox != null)
            {
                c.PwdBox.Password = string.Empty;
            }
        }

        private static void ExportTextFile(Comp c, string path)
        {
            try
            {
                string text = string.Empty;
                if (c.Kind == Const.K_RICHTEXT && c.RichBox != null)
                    text = RichTextOf(c.RichBox);
                else if (c.Kind == Const.K_EDIT && c.EditBox != null)
                    text = c.EditBox.Text;
                else if (c.Kind == Const.K_PASSWORD && c.PwdBox != null)
                    text = c.PwdBox.Password;
                File.WriteAllText(path, text, new UTF8Encoding(false));
            }
            catch (Exception ex) { Bridge.Log("export text: " + ex.Message); }
        }

        private static void ImportTextFile(Comp c, string path)
        {
            try
            {
                if (string.IsNullOrEmpty(path) || !File.Exists(path))
                    return;
                string text = File.ReadAllText(path, new UTF8Encoding(false)).TrimStart('\uFEFF');
                if (c.Kind == Const.K_RICHTEXT && c.RichBox != null)
                {
                    CopyString(ref c.Prop.Text, text);
                    c.RichRtf = null;
                    c.SuppressRichChanged = true;
                    try { c.RichBox.Document = CreateRichDocument(c, U(c, Math.Max(6, c.Prop.FontSize))); }
                    finally { c.SuppressRichChanged = false; }
                }
                else if (c.Kind == Const.K_EDIT && c.EditBox != null)
                {
                    c.EditBox.Text = text;
                }
                else if (c.Kind == Const.K_PASSWORD && c.PwdBox != null)
                {
                    c.PwdBox.Password = text;
                }
            }
            catch (Exception ex) { Bridge.Log("import text: " + ex.Message); }
        }

        private static void ExportRtfFile(Comp c, string path)
        {
            if (c.Kind != Const.K_RICHTEXT || c.RichBox == null)
                return;
            try
            {
                string rtf = CaptureRichRtf(c.RichBox);
                File.WriteAllText(path, rtf ?? string.Empty, new UTF8Encoding(false));
            }
            catch (Exception ex) { Bridge.Log("export rtf: " + ex.Message); }
        }

        private static void ImportRtfFile(Comp c, string path)
        {
            if (c.Kind != Const.K_RICHTEXT || c.RichBox == null)
                return;
            try
            {
                if (string.IsNullOrEmpty(path) || !File.Exists(path))
                    return;
                string rtf = File.ReadAllText(path, new UTF8Encoding(false)).TrimStart('\uFEFF');
                SetRtfText(c, rtf);
            }
            catch (Exception ex) { Bridge.Log("import rtf: " + ex.Message); }
        }

        private static void SetRtfText(Comp c, string rtf)
        {
            if (c.RichBox == null || string.IsNullOrEmpty(rtf))
                return;
            c.SuppressRichChanged = true;
            try
            {
                c.RichBox.Document = new FlowDocument { PagePadding = new Thickness(0) };
                if (!LoadRichRtf(c.RichBox, rtf))
                    c.RichBox.Document = CreateRichDocument(c, U(c, Math.Max(6, c.Prop.FontSize)));
                c.RichRtf = rtf;
            }
            finally { c.SuppressRichChanged = false; }
            CopyString(ref c.Prop.Text, RichTextOf(c.RichBox));
        }

        private static void SetComboItem(Comp c, int index, string text, int op)
        {
            if (c.Kind != Const.K_COMBO)
                return;
            string raw = Text.FromBytes(c.Prop.ComboItems);
            List<string> items = new List<string>();
            foreach (string line in (raw ?? string.Empty).Split(new string[] { "\r\n", "\n" },
                                                                 StringSplitOptions.None))
            {
                string s = line.TrimEnd('\r');
                if (s.Length > 0)
                    items.Add(s);
            }
            if (index < 0) index = 0;
            if (index > items.Count) index = items.Count;

            if (op == 0)
            {
                if (index < items.Count) items[index] = text ?? string.Empty;
                else if (items.Count < 64) items.Add(text ?? string.Empty);
            }
            else if (op == 1)
            {
                if (items.Count < 64) items.Insert(index, text ?? string.Empty);
            }
            else if (index < items.Count)
            {
                items.RemoveAt(index);
            }

            CopyString(ref c.Prop.ComboItems, string.Join("\n", items.ToArray()));
            if (c.Prop.SelectedIndex >= items.Count)
                c.Prop.SelectedIndex = items.Count > 0 ? items.Count - 1 : 0;
            RebuildChild(c);
            RelayoutOwner(c);
        }

        private static string Utf8String(byte[] bytes)
        {
            if (bytes == null || bytes.Length == 0)
                return string.Empty;
            int n = Array.IndexOf(bytes, (byte)0);
            if (n < 0)
                n = bytes.Length;
            return n == 0 ? string.Empty : Encoding.UTF8.GetString(bytes, 0, n);
        }

        private static void SetUtf8String(byte[] bytes, string value)
        {
            if (bytes == null)
                return;
            Array.Clear(bytes, 0, bytes.Length);
            if (string.IsNullOrEmpty(value))
                return;
            byte[] b = Encoding.UTF8.GetBytes(value);
            int n = Math.Min(b.Length, bytes.Length - 1);
            Array.Copy(b, 0, bytes, 0, n);
        }

        // 带超时的消息框：WPF MessageBox 没有超时参数，用自绘模态窗口 + DispatcherTimer。
        private static int ShowTimedMessage(DialogRequest req, string title, string text)
        {
            Window w = new Window();
            w.Title = string.IsNullOrEmpty(title) ? "提示" : title;
            w.WindowStyle = WindowStyle.SingleBorderWindow;
            w.ResizeMode = ResizeMode.NoResize;
            w.SizeToContent = SizeToContent.WidthAndHeight;
            w.ShowInTaskbar = false;
            w.Topmost = true;
            w.Background = Brushes.White;
            w.FontFamily = UiFont;
            w.MinWidth = U(null, 320);
            w.MaxWidth = U(null, 620);

            StackPanel root = new StackPanel();
            root.Margin = new Thickness(U(null, 20), U(null, 18), U(null, 20), U(null, 16));
            StackPanel row = new StackPanel();
            row.Orientation = Orientation.Horizontal;

            TextBlock icon = new TextBlock();
            icon.FontSize = U(null, 28);
            icon.Margin = new Thickness(0, 0, U(null, 12), 0);
            icon.VerticalAlignment = VerticalAlignment.Center;
            if (req.Type == 1) { icon.Text = "!"; icon.Foreground = new SolidColorBrush(Color.FromRgb(240, 160, 30)); }
            else if (req.Type == 2) { icon.Text = "×"; icon.Foreground = new SolidColorBrush(Color.FromRgb(220, 60, 60)); }
            else if (req.Type == 3) { icon.Text = "?"; icon.Foreground = new SolidColorBrush(Color.FromRgb(30, 111, 184)); }
            else { icon.Text = "i"; icon.Foreground = new SolidColorBrush(Color.FromRgb(30, 111, 184)); }

            TextBlock msg = new TextBlock();
            msg.Text = string.IsNullOrEmpty(text) ? " " : text;
            msg.TextWrapping = TextWrapping.Wrap;
            msg.MaxWidth = U(null, 520);
            msg.FontSize = U(null, 14);
            msg.VerticalAlignment = VerticalAlignment.Center;

            row.Children.Add(icon);
            row.Children.Add(msg);
            root.Children.Add(row);

            StackPanel buttons = new StackPanel();
            buttons.Orientation = Orientation.Horizontal;
            buttons.HorizontalAlignment = HorizontalAlignment.Right;
            buttons.Margin = new Thickness(0, U(null, 18), 0, 0);

            Action<int> finish = delegate(int result)
            {
                req.Result = result;
                try { w.Close(); }
                catch { }
            };

            Action<string, int> addButton = delegate(string label, int result)
            {
                Button b = new Button();
                b.Content = label;
                b.MinWidth = U(null, 80);
                b.Padding = new Thickness(U(null, 12), U(null, 3), U(null, 12), U(null, 3));
                b.Margin = new Thickness(U(null, 8), 0, 0, 0);
                b.FontFamily = UiFont;
                b.FontSize = U(null, 13);
                b.Click += delegate { finish(result); };
                buttons.Children.Add(b);
            };

            if (req.Type == 3 && req.Buttons == 1)
            {
                addButton("是", 6);
                addButton("否", 7);
            }
            else if (req.Type == 3 && req.Buttons == 2)
            {
                addButton("是", 6);
                addButton("否", 7);
                addButton("取消", 2);
            }
            else
            {
                addButton("确定", 1);
            }
            root.Children.Add(buttons);
            w.Content = root;

            req.Result = 2;
            DispatcherTimer timer = null;
            if (req.Timeout > 0)
            {
                timer = new DispatcherTimer();
                timer.Interval = TimeSpan.FromMilliseconds(req.Timeout);
                timer.Tick += delegate
                {
                    timer.Stop();
                    finish(2);   // 超时按“取消”返回
                };
                timer.Start();
            }
            w.Closed += delegate
            {
                if (timer != null)
                    timer.Stop();
                if (req.Result == 0)
                    req.Result = 2;
            };

            try
            {
                Window owner = null;
                if (Application.Current != null)
                {
                    for (int i = Application.Current.Windows.Count - 1; i >= 0; i--)
                    {
                        Window candidate = Application.Current.Windows[i];
                        if (candidate != null && candidate.IsVisible && candidate != w)
                        {
                            owner = candidate;
                            break;
                        }
                    }
                }
                if (owner != null)
                {
                    w.Owner = owner;
                    w.WindowStartupLocation = WindowStartupLocation.CenterOwner;
                }
                else
                {
                    w.WindowStartupLocation = WindowStartupLocation.CenterScreen;
                }
                w.ShowDialog();
            }
            catch (Exception ex)
            {
                Bridge.Log("timed dialog: " + ex.Message);
                req.Result = 2;
            }
            return req.Result;
        }

        // D06/D07/D08：原生同步请求的 WPF 消息框/文件对话框。
        internal static void ShowDialog(ref DialogRequest req)
        {
            string title = Utf8String(req.Title);
            string text = Utf8String(req.Text);
            string filter = Utf8String(req.Filter);
            string initial = Utf8String(req.Initial);

            if (req.Type <= 3)
            {
                if (req.Timeout > 0)
                {
                    req.Result = ShowTimedMessage(req, title, text);
                    Bridge.Log("dialog type=" + req.Type + " timeout=" + req.Timeout + " result=" + req.Result);
                    return;
                }

                MessageBoxButton button = MessageBoxButton.OK;
                if (req.Type == 3 && req.Buttons == 1)
                    button = MessageBoxButton.YesNo;
                else if (req.Type == 3 && req.Buttons == 2)
                    button = MessageBoxButton.YesNoCancel;

                MessageBoxImage image = MessageBoxImage.Information;
                if (req.Type == 1) image = MessageBoxImage.Warning;
                else if (req.Type == 2) image = MessageBoxImage.Error;
                else if (req.Type == 3) image = MessageBoxImage.Question;

                MessageBoxResult r = System.Windows.MessageBox.Show(
                    string.IsNullOrEmpty(text) ? " " : text,
                    string.IsNullOrEmpty(title) ? "提示" : title,
                    button, image);
                // 直接点标题栏关闭时 WPF 返回 None；按“取消”处理更符合预期。
                if (r == MessageBoxResult.None)
                    r = MessageBoxResult.Cancel;
                req.Result = (int)r;
                Bridge.Log("dialog type=" + req.Type + " result=" + req.Result);
                return;
            }

            if (req.Type == 4)
            {
                Microsoft.Win32.OpenFileDialog dlg = new Microsoft.Win32.OpenFileDialog();
                dlg.Title = string.IsNullOrEmpty(title) ? "打开文件" : title;
                dlg.Filter = string.IsNullOrEmpty(filter)
                    ? "所有文件 (*.*)|*.*" : filter;
                dlg.CheckFileExists = true;
                if (!string.IsNullOrEmpty(initial) && Directory.Exists(initial))
                    dlg.InitialDirectory = initial;
                if (dlg.ShowDialog() == true)
                    SetUtf8String(req.ResultText, dlg.FileName);
                return;
            }

            if (req.Type == 5)
            {
                Microsoft.Win32.SaveFileDialog dlg = new Microsoft.Win32.SaveFileDialog();
                dlg.Title = string.IsNullOrEmpty(title) ? "保存文件" : title;
                dlg.Filter = string.IsNullOrEmpty(filter)
                    ? "所有文件 (*.*)|*.*" : filter;
                dlg.OverwritePrompt = true;
                if (!string.IsNullOrEmpty(initial))
                {
                    if (Directory.Exists(initial))
                        dlg.InitialDirectory = initial;
                    else
                        dlg.FileName = initial;
                }
                if (dlg.ShowDialog() == true)
                    SetUtf8String(req.ResultText, dlg.FileName);
                return;
            }

            if (req.Type == 6)
            {
                using (System.Windows.Forms.FolderBrowserDialog dlg =
                       new System.Windows.Forms.FolderBrowserDialog())
                {
                    dlg.Description = string.IsNullOrEmpty(title) ? "选择文件夹" : title;
                    if (!string.IsNullOrEmpty(initial) && Directory.Exists(initial))
                        dlg.SelectedPath = initial;
                    if (dlg.ShowDialog() == System.Windows.Forms.DialogResult.OK)
                        SetUtf8String(req.ResultText, dlg.SelectedPath);
                }
            }
        }

        internal static string GetRtf(int id)
        {
            Comp c;
            if (!s_comps.TryGetValue(id, out c) || c.Kind != Const.K_RICHTEXT)
                return string.Empty;
            if (c.RichBox != null)
            {
                string current = CaptureRichRtf(c.RichBox);
                if (current != null)
                    c.RichRtf = current;
            }
            return c.RichRtf ?? string.Empty;
        }

        private static void RebuildChild(Comp c)
        {
            CloseColorPalette(c);
            Panel parent = c.Element != null ? c.Element.Parent as Panel : null;
            if (parent != null)
                parent.Children.Remove(c.Element);

            c.Element = BuildChildElement(c);
            c.Element.Visibility = c.Visible ? Visibility.Visible : Visibility.Collapsed;
            ApplyChildGeometry(c);
            PlaceChild(c);
        }

        private static void PlaceChild(Comp c)
        {
            Comp owner;
            if (c.Element == null || !s_comps.TryGetValue(c.OwnerId, out owner) ||
                owner.Kind != Const.K_WINDOW)
                return;

            bool inTitle = c.Kind == Const.K_MENU && (c.Prop.MenuOrient & 2) != 0 &&
                           owner.TitleMenuHost != null;
            c.InTitle = inTitle;
            Panel target = inTitle ? (Panel)owner.TitleMenuHost : owner.Canvas;
            if (target == null)
                return;

            Panel old = c.Element.Parent as Panel;
            if (old != null && old != target)
                old.Children.Remove(c.Element);
            if (c.Element.Parent != target)
                target.Children.Add(c.Element);

            if (c.Kind == Const.K_SCROLL && !inTitle && owner.Canvas != null)
                EnsureScrollBars(c, owner.Canvas);

            if (inTitle)
            {
                c.Element.Width = double.NaN;
                c.Element.Height = U(c, 30);
                c.Element.HorizontalAlignment = HorizontalAlignment.Stretch;
                c.Element.VerticalAlignment = VerticalAlignment.Center;
            }
            else
            {
                UpdateChildPosition(c);
            }
        }

        private static void RebuildTitleBar(Comp c)
        {
            if (c.TitleBar == null)
                return;
            Panel parent = c.TitleBar.Parent as Panel;
            if (parent != null)
                parent.Children.Remove(c.TitleBar);
            BuildTitleBar(c);
            if (parent != null)
                parent.Children.Add(c.TitleBar);
            c.Win.ResizeMode = c.Prop.BtnMax != 0 ? ResizeMode.CanResize : ResizeMode.NoResize;
        }

        private static void RecomputeScale(Comp c)
        {
            if (c == null)
                return;
            c.Scale = c.Prop.DpiScale != 0 ? GetScale(c.Hwnd) : 1.0;
            foreach (Comp child in s_comps.Values)
            {
                if (child.OwnerId == c.Id)
                {
                    child.Scale = child.Prop.DpiScale != 0 ? c.Scale : 1.0;
                    ApplyChildGeometry(child);
                    UpdateChildPosition(child);
                }
            }
            RelayoutWindow(c.Id);
        }

        // ------------------------------------------------------------------
        // 布局排版（A04 网格 / A05 堆叠 / A06 停靠 / A07 换行 / A08 画布）
        //
        // 布局容器不改变 WPF 父子关系：子组件仍然挂在窗口 Canvas 上。
        // 这里按容器矩形算出每个子组件的屏幕矩形（原生像素），再换算成 Canvas 坐标，
        // 所以嵌套、DPI、窗口移动都与原来的绝对坐标模型兼容。

        private sealed class Len
        {
            public bool Auto;
            public double Fixed;
            public double Star;
        }

        private static bool IsLayoutKind(int kind)
        {
            return kind >= Const.K_GRID && kind <= Const.K_CANVAS;
        }

        private static bool IsScrollKind(int kind)
        {
            return kind == Const.K_SCROLL;
        }

        private static void RelayoutOwner(Comp c)
        {
            if (c != null && c.OwnerId != 0)
                RelayoutWindow(c.OwnerId);
        }

        private static void RelayoutWindow(int windowId)
        {
            Comp win;
            if (!s_comps.TryGetValue(windowId, out win) || win.Kind != Const.K_WINDOW)
                return;

            // 1. 归属：中心点落在哪个布局容器里就归谁（取最小的那个），否则归窗口。
            foreach (Comp c in s_comps.Values)
            {
                if (c.Kind == Const.K_WINDOW || c.OwnerId != windowId || c.Element == null)
                    continue;
                c.LayoutParent = c.InTitle ? 0 : FindLayoutParent(c, windowId);
                c.ScrollParent = (!c.InTitle && c.LayoutParent == 0)
                                 ? FindScrollParent(c, windowId) : 0;
                c.ExpandParent = (!c.InTitle && c.LayoutParent == 0 && c.ScrollParent == 0)
                                 ? FindContainerParent(c, windowId, Const.K_EXPAND) : 0;
                c.PopupParent = (!c.InTitle && c.LayoutParent == 0 && c.ScrollParent == 0)
                                ? FindContainerParent(c, windowId, Const.K_POPUP) : 0;
                c.TabParent = (!c.InTitle && c.LayoutParent == 0 && c.ScrollParent == 0)
                              ? FindContainerParent(c, windowId, Const.K_TABS) : 0;
                if (c.TabParent != 0)
                {
                    Comp tp;
                    if (s_comps.TryGetValue(c.TabParent, out tp) &&
                        (long)(c.Rect.Right - c.Rect.Left) * (c.Rect.Bottom - c.Rect.Top) >=
                        (long)(tp.Rect.Right - tp.Rect.Left) * (tp.Rect.Bottom - tp.Rect.Top))
                        c.TabParent = 0;   // 祖先容器不归标签页管
                }

                c.ParentId = FindParentContainer(c, windowId);
                if (c.LayoutParent == 0 && c.ScrollParent == 0 && !c.InTitle)
                {
                    SetArranged(c, c.Rect.Left, c.Rect.Top,
                                c.Rect.Right - c.Rect.Left, c.Rect.Bottom - c.Rect.Top);
                }
            }

            // 2. 从窗口直属的布局容器开始递归排版。
            foreach (Comp c in s_comps.Values)
            {
                if (c.Kind == Const.K_WINDOW || c.OwnerId != windowId ||
                    !IsLayoutKind(c.Kind) || c.InTitle || c.Element == null)
                    continue;
                if (c.LayoutParent == 0)
                    ArrangeLayout(c);
            }

            // 2.1 滚动容器：对直属子组件做纵向偏移与裁剪。
            foreach (Comp c in s_comps.Values)
            {
                if (c.Kind != Const.K_SCROLL || c.OwnerId != windowId ||
                    c.InTitle || c.Element == null || c.ScrollParent != 0)
                    continue;
                ArrangeScroll(c);
            }

            // 3. 应用结果。
            foreach (Comp c in s_comps.Values)
            {
                if (c.Kind == Const.K_WINDOW || c.OwnerId != windowId || c.Element == null)
                    continue;
                ApplyChildGeometry(c);
                UpdateChildPosition(c);
                ApplyClip(c);
                ApplyVisibility(c);
            }
        }

        private static bool IsTabsKind(int kind) { return kind == Const.K_TABS; }
        private static bool IsExpandKind(int kind) { return kind == Const.K_EXPAND; }
        private static bool IsSplitKind(int kind) { return kind == Const.K_SPLIT; }
        private static int ContainerDepth(Comp c, int windowId)
        {
            int depth = 0;
            long area = (long)(c.Rect.Right - c.Rect.Left) * (c.Rect.Bottom - c.Rect.Top);
            int cx = (c.Rect.Left + c.Rect.Right) / 2;
            int cy = (c.Rect.Top + c.Rect.Bottom) / 2;
            foreach (Comp p in s_comps.Values)
            {
                if (p.Id == c.Id || p.OwnerId != windowId || !IsContainerKind(p.Kind))
                    continue;
                if (p.Kind == Const.K_POPUP)
                    continue;
                if (cx < p.Rect.Left || cx >= p.Rect.Right || cy < p.Rect.Top || cy >= p.Rect.Bottom)
                    continue;
                long pa = (long)(p.Rect.Right - p.Rect.Left) * (p.Rect.Bottom - p.Rect.Top);
                if (pa > area)
                    depth++;
            }
            return depth;
        }

        private static bool IsContainerKind(int kind)
        {
            return kind == Const.K_PANEL || kind == Const.K_GRID || kind == Const.K_STACK ||
                   kind == Const.K_DOCK || kind == Const.K_WRAP || kind == Const.K_CANVAS ||
                   kind == Const.K_BORDER || kind == Const.K_SCROLL || kind == Const.K_GROUP ||
                   kind == Const.K_TABS || kind == Const.K_EXPAND || kind == Const.K_SPLIT ||
                   kind == Const.K_POPUP;
        }

        private static bool IsPopupKind(int kind) { return kind == Const.K_POPUP; }

        private static int FindContainerParent(Comp child, int windowId, int kind)
        {
            int cx = (child.Rect.Left + child.Rect.Right) / 2;
            int cy = (child.Rect.Top + child.Rect.Bottom) / 2;
            int best = 0;
            long bestArea = 0;
            foreach (Comp p in s_comps.Values)
            {
                if (p.Id == child.Id || p.Kind != kind || p.OwnerId != windowId)
                    continue;
                if (cx < p.Rect.Left || cx >= p.Rect.Right ||
                    cy < p.Rect.Top || cy >= p.Rect.Bottom)
                    continue;
                long area = (long)(p.Rect.Right - p.Rect.Left) * (p.Rect.Bottom - p.Rect.Top);
                if (best == 0 || area < bestArea)
                {
                    best = p.Id;
                    bestArea = area;
                }
            }
            return best;   // 取最近的（面积最小）容器
        }

        private static int FindParentContainer(Comp c, int windowId)
        {
            int best = 0;
            long bestArea = 0;
            long area = (long)(c.Rect.Right - c.Rect.Left) * (c.Rect.Bottom - c.Rect.Top);
            int cx = (c.Rect.Left + c.Rect.Right) / 2;
            int cy = (c.Rect.Top + c.Rect.Bottom) / 2;
            foreach (Comp p in s_comps.Values)
            {
                if (p.Id == c.Id || p.OwnerId != windowId || !IsContainerKind(p.Kind) || p.Kind == Const.K_POPUP)
                    continue;
                if (cx < p.Rect.Left || cx >= p.Rect.Right || cy < p.Rect.Top || cy >= p.Rect.Bottom)
                    continue;
                long pa = (long)(p.Rect.Right - p.Rect.Left) * (p.Rect.Bottom - p.Rect.Top);
                if (pa <= area) continue;
                if (best == 0 || pa < bestArea) { best = p.Id; bestArea = pa; }
            }
            return best;
        }

        private static bool EffectiveVisible(Comp c, int depth)
        {
            if (depth > 32 || !c.Visible)
                return false;
            Comp p;
            if (c.TabParent != 0 && s_comps.TryGetValue(c.TabParent, out p))
            {
                int childPage = c.Prop.PageIndex > 0 ? c.Prop.PageIndex : 1;
                if (childPage != p.Prop.TabIndex + 1)
                    return false;
            }
            if (c.ExpandParent != 0 && s_comps.TryGetValue(c.ExpandParent, out p) && p.Prop.Expanded == 0)
                return false;
            if (c.PopupParent != 0 && s_comps.TryGetValue(c.PopupParent, out p) && !p.Visible)
                return false;
            if (c.ParentId != 0 && s_comps.TryGetValue(c.ParentId, out p) && !EffectiveVisible(p, depth + 1))
                return false;
            return true;
        }

        private static void ApplyVisibility(Comp c)
        {
            if (c.Element == null)
                return;

            bool visible = EffectiveVisible(c, 0);

            int z = 10 + ContainerDepth(c, c.OwnerId);
            if (c.PopupParent != 0)
                z = 401;
            else if (IsPopupKind(c.Kind))
                z = 400;
            Panel.SetZIndex(c.Element, z);
            c.Element.Visibility = visible ? Visibility.Visible : Visibility.Collapsed;

            if (c.PopupParent != 0)
                Panel.SetZIndex(c.Element, 401);
            else if (IsPopupKind(c.Kind))
                Panel.SetZIndex(c.Element, 400);
            else if (Panel.GetZIndex(c.Element) == 401)
                Panel.SetZIndex(c.Element, 0);
        }

        private static int FindLayoutParent(Comp child, int windowId)
        {
            int cx = (child.Rect.Left + child.Rect.Right) / 2;
            int cy = (child.Rect.Top + child.Rect.Bottom) / 2;
            long bestArea = long.MaxValue;
            int best = 0;

            foreach (Comp p in s_comps.Values)
            {
                if (p.Id == child.Id || p.Kind == Const.K_WINDOW ||
                    p.OwnerId != windowId || !IsLayoutKind(p.Kind))
                    continue;
                if (cx < p.Rect.Left || cx >= p.Rect.Right ||
                    cy < p.Rect.Top || cy >= p.Rect.Bottom)
                    continue;
                long area = (long)(p.Rect.Right - p.Rect.Left) * (p.Rect.Bottom - p.Rect.Top);
                if (area < bestArea)
                {
                    bestArea = area;
                    best = p.Id;
                }
            }
            return best;
        }

        private static void ArrangeLayout(Comp box)
        {
            List<Comp> kids = new List<Comp>();
            foreach (Comp c in s_comps.Values)
            {
                if (c.LayoutParent == box.Id && c.Element != null && !c.InTitle)
                    kids.Add(c);
            }
            if (kids.Count == 0)
                return;

            kids.Sort(CompareByDesign);

            double pad = Math.Max(0, box.Prop.Padding);
            double x = box.AX + pad;
            double y = box.AY + pad;
            double w = Math.Max(0, box.AW - 2 * pad);
            double h = Math.Max(0, box.AH - 2 * pad);

            switch (box.Kind)
            {
                case Const.K_GRID:  ArrangeGrid(box, kids, x, y, w, h); break;
                case Const.K_STACK: ArrangeStack(box, kids, x, y, w, h); break;
                case Const.K_DOCK:  ArrangeDock(box, kids, x, y, w, h); break;
                case Const.K_WRAP:  ArrangeWrap(box, kids, x, y, w, h); break;
                default:
                    foreach (Comp k in kids)
                        SetArranged(k, k.Rect.Left, k.Rect.Top,
                                    k.Rect.Right - k.Rect.Left, k.Rect.Bottom - k.Rect.Top);
                    break;
            }

            // 嵌套：子布局容器已经拿到自己的矩形，再排它内部的组件。
            foreach (Comp k in kids)
                if (IsLayoutKind(k.Kind))
                    ArrangeLayout(k);
        }

        private static int CompareByDesign(Comp a, Comp b)
        {
            if (a.Rect.Top != b.Rect.Top) return a.Rect.Top.CompareTo(b.Rect.Top);
            if (a.Rect.Left != b.Rect.Left) return a.Rect.Left.CompareTo(b.Rect.Left);
            return a.Seq.CompareTo(b.Seq);
        }

        private static int FindScrollParent(Comp child, int windowId)
        {
            int cx = (child.Rect.Left + child.Rect.Right) / 2;
            int top = child.Rect.Top;
            int best = 0;
            int bestTop = int.MinValue;
            foreach (Comp p in s_comps.Values)
            {
                if (p.Id == child.Id || p.Kind == Const.K_WINDOW ||
                    p.OwnerId != windowId || !IsScrollKind(p.Kind))
                    continue;
                // 横向中心要在容器内；纵向从容器顶部起的一段范围都算内容
                // （滚动内容通常写在可视区下方，不能用中心点判断）。
                if (cx < p.Rect.Left || cx >= p.Rect.Right)
                    continue;
                if (top < p.Rect.Top - 40 || top > p.Rect.Top + 4000)
                    continue;
                if (p.Rect.Top >= bestTop)
                {
                    bestTop = p.Rect.Top;
                    best = p.Id;
                }
            }
            return best;
        }

        private static void ArrangeScroll(Comp box)
        {
            List<Comp> kids = new List<Comp>();
            foreach (Comp c in s_comps.Values)
            {
                if (c.ScrollParent == box.Id && c.Element != null && !c.InTitle)
                    kids.Add(c);
            }

            double pad = Math.Max(0, box.Prop.Padding);
            box.ScrollViewX = box.AX + pad;
            box.ScrollViewY = box.AY + pad;
            box.ScrollViewW = Math.Max(0, box.AW - 2 * pad);
            box.ScrollViewH = Math.Max(0, box.AH - 2 * pad);

            double contentBottom = box.ScrollViewY;
            foreach (Comp k in kids)
                if (k.Rect.Bottom > contentBottom) contentBottom = k.Rect.Bottom;

            box.ScrollMax = Math.Max(0, (contentBottom - box.ScrollViewY) - box.ScrollViewH);
            if (box.ScrollOffset < 0) box.ScrollOffset = 0;
            if (box.ScrollOffset > box.ScrollMax) box.ScrollOffset = box.ScrollMax;

            foreach (Comp k in kids)
            {
                SetArranged(k, k.Rect.Left, k.Rect.Top - box.ScrollOffset,
                            k.Rect.Right - k.Rect.Left, k.Rect.Bottom - k.Rect.Top);
            }

            UpdateScrollBars(box);
        }

        private static void ApplyClip(Comp c)
        {
            if (c.Element == null)
                return;
            if (c.ScrollParent == 0)
            {
                if (c.Element.Clip != null)
                    c.Element.Clip = null;
                return;
            }
            Comp box;
            if (!s_comps.TryGetValue(c.ScrollParent, out box))
            {
                if (c.Element.Clip != null)
                    c.Element.Clip = null;
                return;
            }
            double s = c.Scale <= 0 ? 1.0 : c.Scale;
            Rect r = new Rect((box.ScrollViewX - c.AX) / s, (box.ScrollViewY - c.AY) / s,
                              box.ScrollViewW / s, box.ScrollViewH / s);
            c.Element.Clip = new RectangleGeometry(r);
        }

        private static void EnsureScrollBars(Comp box, Panel canvas)
        {
            if (box == null || canvas == null)
                return;

            if (box.ScrollTrack == null)
            {
                Border track = new Border();
                track.Background = new SolidColorBrush(Color.FromArgb(36, 0, 0, 0));
                track.CornerRadius = new CornerRadius(4);
                track.Visibility = Visibility.Collapsed;
                track.IsHitTestVisible = true;
                Panel.SetZIndex(track, 900);
                box.ScrollTrack = track;

                Border thumb = new Border();
                thumb.Background = new SolidColorBrush(Color.FromArgb(150, 0, 0, 0));
                thumb.CornerRadius = new CornerRadius(4);
                thumb.Visibility = Visibility.Collapsed;
                Panel.SetZIndex(thumb, 901);
                box.ScrollThumb = thumb;

                thumb.MouseLeftButtonDown += delegate(object s, MouseButtonEventArgs e)
                {
                    Comp owner;
                    if (!s_comps.TryGetValue(box.OwnerId, out owner) || owner.Win == null)
                        return;
                    box.ScrollDragging = true;
                    box.ScrollDragStartY = e.GetPosition(owner.Win).Y;
                    box.ScrollDragStartOffset = box.ScrollOffset;
                    thumb.CaptureMouse();
                    e.Handled = true;
                };
                thumb.MouseMove += delegate(object s, MouseEventArgs e)
                {
                    if (!box.ScrollDragging)
                        return;
                    Comp owner;
                    if (!s_comps.TryGetValue(box.OwnerId, out owner) || owner.Win == null)
                        return;
                    double scale = owner.Scale <= 0 ? 1.0 : owner.Scale;
                    double dy = (e.GetPosition(owner.Win).Y - box.ScrollDragStartY) * scale;
                    box.ScrollOffset = box.ScrollDragStartOffset + dy;
                    RelayoutWindow(box.OwnerId);
                };
                thumb.MouseLeftButtonUp += delegate
                {
                    if (!box.ScrollDragging)
                        return;
                    box.ScrollDragging = false;
                    thumb.ReleaseMouseCapture();
                };
            }

            if (box.ScrollTrack.Parent != canvas)
                canvas.Children.Add(box.ScrollTrack);
            if (box.ScrollThumb.Parent != canvas)
                canvas.Children.Add(box.ScrollThumb);
        }

        private static void UpdateScrollBars(Comp box)
        {
            if (box.ScrollTrack == null || box.ScrollThumb == null)
                return;
            Comp owner;
            if (!s_comps.TryGetValue(box.OwnerId, out owner) || owner.Canvas == null)
                return;

            bool show = box.Visible && box.ScrollMax > 0.5;
            if (!show)
            {
                box.ScrollTrack.Visibility = Visibility.Collapsed;
                box.ScrollThumb.Visibility = Visibility.Collapsed;
                return;
            }

            double s = owner.Scale <= 0 ? 1.0 : owner.Scale;
            double barW = 8;
            double trackX = box.ScrollViewX + box.ScrollViewW - barW;
            double trackY = box.ScrollViewY;
            double trackH = box.ScrollViewH;
            double thumbH = Math.Max(20, trackH * (trackH / (trackH + box.ScrollMax)));
            double thumbY = trackY + (box.ScrollOffset / box.ScrollMax) * (trackH - thumbH);

            box.ScrollTrack.Visibility = Visibility.Visible;
            box.ScrollThumb.Visibility = Visibility.Visible;
            box.ScrollTrack.Width = Math.Max(1, barW / s);
            box.ScrollTrack.Height = Math.Max(1, trackH / s);
            Canvas.SetLeft(box.ScrollTrack, (trackX - owner.OriginX) / s);
            Canvas.SetTop(box.ScrollTrack, (trackY - owner.OriginY) / s);
            box.ScrollThumb.Width = Math.Max(1, barW / s);
            box.ScrollThumb.Height = Math.Max(1, thumbH / s);
            Canvas.SetLeft(box.ScrollThumb, (trackX - owner.OriginX) / s);
            Canvas.SetTop(box.ScrollThumb, (thumbY - owner.OriginY) / s);
        }

        private static void HandleWindowWheel(Comp win, MouseWheelEventArgs e)
        {
            if (win.Win == null)
                return;
            Point p = e.GetPosition(win.Win);
            double s = win.Scale <= 0 ? 1.0 : win.Scale;
            double sx = win.OriginX + (p.X - win.Margin) * s;
            double sy = win.OriginY + (p.Y - win.Margin) * s;

            foreach (Comp box in s_comps.Values)
            {
                if (!IsScrollKind(box.Kind) || box.OwnerId != win.Id || !box.Visible)
                    continue;
                if (sx < box.Rect.Left || sx >= box.Rect.Right ||
                    sy < box.Rect.Top || sy >= box.Rect.Bottom)
                    continue;
                if (box.ScrollMax <= 0.5)
                    return;
                box.ScrollOffset -= Math.Sign(e.Delta) * 60.0;
                RelayoutWindow(win.Id);
                e.Handled = true;
                return;
            }
        }

        private static void SetArranged(Comp c, double x, double y, double w, double h)
        {
            c.HasArranged = true;
            c.AX = x;
            c.AY = y;
            c.AW = Math.Max(1, w);
            c.AH = Math.Max(1, h);
        }

        private static void ArrangeGrid(Comp box, List<Comp> kids, double x, double y,
                                        double w, double h)
        {
            List<Len> colLens = ParseLengths(Text.FromBytes(box.Prop.GridCols), 2);
            List<Len> rowLens = ParseLengths(Text.FromBytes(box.Prop.GridRows), 0);

            int cols = Math.Max(1, Math.Min(64, colLens.Count));
            foreach (Comp k in kids)
                cols = Math.Max(cols, Math.Min(64, k.Prop.GridCol + Math.Min(64, k.Prop.GridColSpan)));
            while (colLens.Count < cols)
                colLens.Add(Star(1));

            int rows = rowLens.Count;
            int autoRows = (int)Math.Ceiling(kids.Count / (double)cols);
            if (rows < autoRows) rows = autoRows;
            foreach (Comp k in kids)
            {
                if (k.Prop.GridRow >= 0)
                    rows = Math.Max(rows, Math.Min(256, k.Prop.GridRow + Math.Min(64, k.Prop.GridRowSpan)));
            }
            if (rows < 1) rows = 1;
            rows = Math.Min(rows, 256);
            while (rowLens.Count < rows)
                rowLens.Add(Star(1));
            if (rowLens.Count > rows)
                rows = rowLens.Count;

            bool[,] used = new bool[rows, cols];
            int[] krow = new int[kids.Count];
            int[] kcol = new int[kids.Count];
            int[] krs = new int[kids.Count];
            int[] kcs = new int[kids.Count];

            // 先放显式指定行/列的子组件。
            for (int i = 0; i < kids.Count; i++)
            {
                Comp k = kids[i];
                int r = k.Prop.GridRow;
                int c = k.Prop.GridCol;
                int rs = Math.Max(1, Math.Min(64, k.Prop.GridRowSpan));
                int cs = Math.Max(1, Math.Min(64, k.Prop.GridColSpan));
                krow[i] = -1;
                kcol[i] = -1;
                krs[i] = rs;
                kcs[i] = cs;
                if (r < 0 || c < 0)
                    continue;
                if (r >= rows) r = rows - 1;
                if (c >= cols) c = cols - 1;
                if (rs > rows - r) rs = rows - r;
                if (cs > cols - c) cs = cols - c;
                krow[i] = r;
                kcol[i] = c;
                krs[i] = rs;
                kcs[i] = cs;
                for (int rr = r; rr < r + rs; rr++)
                    for (int cc = c; cc < c + cs; cc++)
                        used[rr, cc] = true;
            }

            // 其余按行优先填第一个空单元格。
            for (int i = 0; i < kids.Count; i++)
            {
                if (krow[i] >= 0)
                    continue;
                int fr = -1, fc = -1;
                for (int rr = 0; rr < rows && fr < 0; rr++)
                {
                    for (int cc = 0; cc < cols; cc++)
                    {
                        if (!used[rr, cc])
                        {
                            fr = rr;
                            fc = cc;
                            break;
                        }
                    }
                }
                if (fr < 0)
                {
                    fr = rows - 1;
                    fc = cols - 1;
                }
                used[fr, fc] = true;
                krow[i] = fr;
                kcol[i] = fc;
                krs[i] = 1;
                kcs[i] = 1;
            }

            // auto 尺寸取该行/列里子组件的设计尺寸。
            double[] colDesired = new double[cols];
            double[] rowDesired = new double[rows];
            for (int i = 0; i < kids.Count; i++)
            {
                int c = kcol[i];
                int r = krow[i];
                if (colLens[c].Auto)
                {
                    double dw = kids[i].Rect.Right - kids[i].Rect.Left;
                    if (dw > colDesired[c]) colDesired[c] = dw;
                }
                if (rowLens[r].Auto)
                {
                    double dh = kids[i].Rect.Bottom - kids[i].Rect.Top;
                    if (dh > rowDesired[r]) rowDesired[r] = dh;
                }
            }

            double[] colSizes = ResolveSizes(colLens, w, Math.Max(0, box.Prop.GridGapX), colDesired);
            double[] rowSizes = ResolveSizes(rowLens, h, Math.Max(0, box.Prop.GridGapY), rowDesired);
            double[] colOff = Offsets(colSizes, Math.Max(0, box.Prop.GridGapX));
            double[] rowOff = Offsets(rowSizes, Math.Max(0, box.Prop.GridGapY));

            for (int i = 0; i < kids.Count; i++)
            {
                int r = krow[i];
                int c = kcol[i];
                double cw = SpanSize(colSizes, c, kcs[i], Math.Max(0, box.Prop.GridGapX));
                double ch = SpanSize(rowSizes, r, krs[i], Math.Max(0, box.Prop.GridGapY));
                SetArranged(kids[i], x + colOff[c], y + rowOff[r], cw, ch);
            }
        }

        private static List<Len> ParseLengths(string text, int defCount)
        {
            List<Len> list = new List<Len>();
            if (!string.IsNullOrEmpty(text))
            {
                string[] parts = text.Split(new char[] { ',', '，' }, StringSplitOptions.RemoveEmptyEntries);
                foreach (string raw in parts)
                {
                    string s = raw.Trim();
                    if (s.Length == 0)
                        continue;
                    Len len = new Len();
                    if (s.Equals("auto", StringComparison.OrdinalIgnoreCase) || s == "自动")
                    {
                        len.Auto = true;
                    }
                    else if (s.EndsWith("*"))
                    {
                        double weight;
                        if (!double.TryParse(s.Substring(0, s.Length - 1), out weight) || weight <= 0)
                            weight = 1;
                        len.Star = weight;
                    }
                    else
                    {
                        double px;
                        if (!double.TryParse(s, out px) || px < 0)
                            len.Star = 1;   // 无法识别时按比例处理，保证不崩
                        else
                            len.Fixed = px;
                    }
                    list.Add(len);
                }
            }
            for (int i = 0; i < defCount && list.Count == 0; i++)
                list.Add(Star(1));
            return list;
        }

        private static Len Star(double weight)
        {
            Len len = new Len();
            len.Star = weight;
            return len;
        }

        private static double[] ResolveSizes(List<Len> lens, double available, double gap,
                                             double[] desired)
        {
            int n = lens.Count;
            double[] sizes = new double[n];
            double avail = Math.Max(0, available - gap * (n - 1));
            double fixedSum = 0, starSum = 0, autoSum = 0;
            for (int i = 0; i < n; i++)
            {
                if (lens[i].Auto) autoSum += (desired != null && i < desired.Length) ? desired[i] : 0;
                else if (lens[i].Star > 0) starSum += lens[i].Star;
                else fixedSum += Math.Max(0, lens[i].Fixed);
            }
            double free = Math.Max(0, avail - fixedSum - autoSum);
            for (int i = 0; i < n; i++)
            {
                if (lens[i].Auto)
                    sizes[i] = (desired != null && i < desired.Length) ? Math.Max(0, desired[i]) : 0;
                else if (lens[i].Star > 0)
                    sizes[i] = starSum > 0 ? free * lens[i].Star / starSum : 0;
                else
                    sizes[i] = Math.Max(0, lens[i].Fixed);
            }
            return sizes;
        }

        private static double[] Offsets(double[] sizes, double gap)
        {
            double[] off = new double[sizes.Length];
            double cursor = 0;
            for (int i = 0; i < sizes.Length; i++)
            {
                off[i] = cursor;
                cursor += sizes[i] + gap;
            }
            return off;
        }

        private static double SpanSize(double[] sizes, int start, int span, double gap)
        {
            double total = 0;
            for (int i = start; i < start + span && i < sizes.Length; i++)
                total += sizes[i];
            int n = Math.Min(span, sizes.Length - start);
            if (n > 1)
                total += gap * (n - 1);
            return Math.Max(0, total);
        }

        private static void ArrangeStack(Comp box, List<Comp> kids, double x, double y,
                                         double w, double h)
        {
            bool horizontal = box.Prop.StackOrient != 0;
            double spacing = Math.Max(0, box.Prop.StackSpacing);
            double cursor = horizontal ? x : y;

            foreach (Comp k in kids)
            {
                double kw = k.Rect.Right - k.Rect.Left;
                double kh = k.Rect.Bottom - k.Rect.Top;
                if (box.Prop.StackStretch != 0)
                {
                    if (horizontal) kh = h;
                    else kw = w;
                }
                if (horizontal)
                {
                    SetArranged(k, cursor, y, kw, kh);
                    cursor += kw + spacing;
                }
                else
                {
                    SetArranged(k, x, cursor, kw, kh);
                    cursor += kh + spacing;
                }
            }
        }

        private static void ArrangeDock(Comp box, List<Comp> kids, double x, double y,
                                        double w, double h)
        {
            double l = x, t = y, r = x + w, b = y + h;
            List<Comp> fills = new List<Comp>();

            foreach (Comp k in kids)
            {
                double kw = k.Rect.Right - k.Rect.Left;
                double kh = k.Rect.Bottom - k.Rect.Top;
                switch (k.Prop.DockEdge)
                {
                    case 1: // 左
                        kw = Math.Min(kw, Math.Max(0, r - l));
                        SetArranged(k, l, t, kw, Math.Max(0, b - t));
                        l += kw;
                        break;
                    case 3: // 右
                        kw = Math.Min(kw, Math.Max(0, r - l));
                        SetArranged(k, r - kw, t, kw, Math.Max(0, b - t));
                        r -= kw;
                        break;
                    case 2: // 上
                        kh = Math.Min(kh, Math.Max(0, b - t));
                        SetArranged(k, l, t, Math.Max(0, r - l), kh);
                        t += kh;
                        break;
                    case 4: // 下
                        kh = Math.Min(kh, Math.Max(0, b - t));
                        SetArranged(k, l, b - kh, Math.Max(0, r - l), kh);
                        b -= kh;
                        break;
                    default: // 填充
                        fills.Add(k);
                        break;
                }
            }

            if (fills.Count > 0)
            {
                double each = Math.Max(0, (b - t) / fills.Count);
                double cursor = t;
                foreach (Comp k in fills)
                {
                    SetArranged(k, l, cursor, Math.Max(0, r - l), each);
                    cursor += each;
                }
            }
        }

        private static void ArrangeWrap(Comp box, List<Comp> kids, double x, double y,
                                        double w, double h)
        {
            bool horizontal = box.Prop.WrapOrient != 0;
            double gapX = Math.Max(0, box.Prop.WrapGapX);
            double gapY = Math.Max(0, box.Prop.WrapGapY);
            double right = x + w;
            double bottom = y + h;

            if (horizontal)
            {
                double cursorX = x, cursorY = y, lineH = 0;
                foreach (Comp k in kids)
                {
                    double kw = k.Rect.Right - k.Rect.Left;
                    double kh = k.Rect.Bottom - k.Rect.Top;
                    if (cursorX > x && cursorX + kw > right)
                    {
                        cursorX = x;
                        cursorY += lineH + gapY;
                        lineH = 0;
                    }
                    SetArranged(k, cursorX, cursorY, kw, kh);
                    cursorX += kw + gapX;
                    if (kh > lineH) lineH = kh;
                }
            }
            else
            {
                double cursorX = x, cursorY = y, lineW = 0;
                foreach (Comp k in kids)
                {
                    double kw = k.Rect.Right - k.Rect.Left;
                    double kh = k.Rect.Bottom - k.Rect.Top;
                    if (cursorY > y && cursorY + kh > bottom)
                    {
                        cursorY = y;
                        cursorX += lineW + gapX;
                        lineW = 0;
                    }
                    SetArranged(k, cursorX, cursorY, kw, kh);
                    cursorY += kh + gapY;
                    if (kw > lineW) lineW = kw;
                }
            }
        }

        // 计算窗口磨砂几何（全部是 DIP）。实体区域/仅边框模式的内层圆角
        // 由 SolidRadius 决定：默认 -1 跟随窗口「圆角」。
        private static void FrostLayout(Comp c, double w, double h,
                                        out double m, out double bw, out double topBand,
                                        out Rect outer, out Rect inner, out double innerRadius)
        {
            m = c.Margin;
            bw = Math.Max(1, U(c, Math.Max(1, c.Prop.Padding)));
            // 标题栏：高度 36 DIP + 顶部 1 DIP 边距，磨砂带要完整盖住它。
            topBand = c.Prop.Borderless == 0 ? Math.Max(bw, U(c, 37)) : bw;
            outer = new Rect(m, m, Math.Max(1, w - 2 * m), Math.Max(1, h - 2 * m));
            inner = new Rect(m + bw, m + topBand,
                             Math.Max(1, outer.Width - 2 * bw),
                             Math.Max(1, outer.Height - topBand - bw));
            innerRadius = SolidRadius(c, U(c, Math.Max(0, c.Prop.Radius)), inner);
        }

        private static double SolidRadius(Comp c, double windowRadius, Rect inner)
        {
            double r = c.Prop.SolidRadius < 0 ? windowRadius : U(c, Math.Max(0, c.Prop.SolidRadius));
            double max = Math.Max(0, Math.Min(inner.Width, inner.Height) / 2);
            return Math.Max(0, Math.Min(r, max));
        }

        private static void ApplyFrostGeometry(Comp c)
        {
            if (c == null || c.FrostRing == null || c.FrostTint == null || c.Win == null)
                return;

            double w = c.Win.ActualWidth;
            double h = c.Win.ActualHeight;
            if (w <= 1 || h <= 1)
                return;

            double m, bw, topBand, innerRadius;
            Rect outer, inner;
            FrostLayout(c, w, h, out m, out bw, out topBand, out outer, out inner, out innerRadius);
            double radius = U(c, Math.Max(0, c.Prop.Radius));

            // 外轮廓用窗口圆角；内轮廓用「实体区域圆角」，所以实体区/边框内侧也是圆角。
            Geometry outerGeo = new RectangleGeometry(outer, radius, radius);
            Geometry innerGeo = new RectangleGeometry(inner, innerRadius, innerRadius);
            Geometry ring = new CombinedGeometry(GeometryCombineMode.Exclude, outerGeo, innerGeo);
            c.FrostRing.Data = ring;
            c.FrostTint.Data = ring;

            bool borderFrost = IsBorderFrost(c);

            // 实体区域模式：标题栏的分隔线不再画（否则会横穿磨砂标题栏），
            // 改由内容区最上方的「实体区域顶线」承担，只出现在实体区域内。
            if (c.SolidTopLine != null)
            {
                c.SolidTopLine.Height = Math.Max(1, U(c, 1));
                c.SolidTopLine.Margin = new Thickness(innerRadius, topBand, innerRadius, 0);
                c.SolidTopLine.Visibility = (borderFrost && c.Prop.SolidTopLine != 0)
                    ? Visibility.Visible : Visibility.Collapsed;
            }

            // 旧的四条边 Grid 不再参与绘制，但保留尺寸同步（隐藏状态），
            // 方便回退或后续复用到其它模式。
            if (c.FrostFrame != null && c.FrostTintFrame != null)
            {
                Thickness fm = new Thickness(m);
                c.FrostFrame.Margin = fm;
                c.FrostTintFrame.Margin = fm;
                foreach (Grid frame in new Grid[] { c.FrostFrame, c.FrostTintFrame })
                {
                    frame.ColumnDefinitions[0].Width = new GridLength(bw);
                    frame.ColumnDefinitions[1].Width = new GridLength(1, GridUnitType.Star);
                    frame.ColumnDefinitions[2].Width = new GridLength(bw);
                    frame.RowDefinitions[0].Height = new GridLength(topBand);
                    frame.RowDefinitions[1].Height = new GridLength(1, GridUnitType.Star);
                    frame.RowDefinitions[2].Height = new GridLength(bw);
                }
                CornerRadius topCorner = new CornerRadius(radius, radius, 0, 0);
                CornerRadius bottomCorner = new CornerRadius(0, 0, radius, radius);
                c.FrostEdges[0].CornerRadius = topCorner;
                c.FrostEdges[3].CornerRadius = bottomCorner;
                c.FrostTintEdges[0].CornerRadius = topCorner;
                c.FrostTintEdges[3].CornerRadius = bottomCorner;
            }

            ApplyCanvasClip(c);
        }

        // 把窗口内容 Canvas 裁到标题栏（实体区域模式则裁到实体区域顶部）以下，
        // 防止组件边框/阴影从透明标题栏里透出来，形成白色横线。
        private static void ApplyCanvasClip(Comp c)
        {
            if (c == null || c.Canvas == null)
                return;

            double top = 0;
            if (c.Prop.Borderless == 0)
            {
                if (IsBorderFrost(c) && c.Win != null)
                {
                    double m, bw, topBand, sr;
                    Rect outer, inner;
                    FrostLayout(c, c.Win.ActualWidth, c.Win.ActualHeight,
                                out m, out bw, out topBand, out outer, out inner, out sr);
                    top = topBand;
                }
                else
                {
                    top = U(c, 37);
                }
            }

            double w = c.Canvas.ActualWidth;
            double h = c.Canvas.ActualHeight;
            if (top <= 0.1 || w <= 1 || h <= 1 || top >= h)
            {
                c.Canvas.Clip = null;
                return;
            }
            c.Canvas.Clip = new RectangleGeometry(new Rect(0, top, w, h - top));
        }

        private static void ApplyBackground(Border bg, Comp c, Brush brush, Color border,
                                            bool drawBorder, double radius)
        {
            bool frost = c.Kind == Const.K_WINDOW && c.Prop.MenuBlur != 0;
            bool borderOnly = frost && IsBorderFrost(c);
            double opacity = Math.Max(0, Math.Min(100, c.Prop.MenuOpacity)) / 100.0;

            if (borderOnly)
            {
                bg.Background = new SolidColorBrush(ColorOf(c.Prop.Bg));
                bg.Opacity = 1.0;
                if (c.Tint != null)
                    c.Tint.Visibility = Visibility.Collapsed;
                // 环形磨砂改用 Path：内边界跟随「实体区域圆角」，
                // 四块小图拼成整块环面后一次填入，角部也能正确磨砂。
                if (c.FrostRing != null)
                {
                    // 已有模糊图时保留，改圆角/边宽后旧图会按新几何重新拉伸，
                    // 避免等待下一次抓屏期间退回纯色直角。
                    if (c.FrostRing.Visibility != Visibility.Visible ||
                        !(c.FrostRing.Fill is ImageBrush))
                        c.FrostRing.Fill = new SolidColorBrush(ColorOf(c.Prop.Bg));
                    c.FrostRing.Visibility = Visibility.Visible;
                }
                if (c.FrostTint != null)
                {
                    c.FrostTint.Fill = new SolidColorBrush(ColorOf(c.Prop.Bg));
                    c.FrostTint.Opacity = Math.Max(0, 1.0 - opacity) * 0.65;
                    c.FrostTint.Visibility = Visibility.Visible;
                }
                if (c.FrostFrame != null)
                    c.FrostFrame.Visibility = Visibility.Collapsed;
                if (c.FrostTintFrame != null)
                    c.FrostTintFrame.Visibility = Visibility.Collapsed;
            }
            else
            {
                bg.Background = brush;
                bg.Opacity = frost ? 1.0 : opacity;
                if (c.FrostRing != null)
                    c.FrostRing.Visibility = Visibility.Collapsed;
                if (c.FrostTint != null)
                    c.FrostTint.Visibility = Visibility.Collapsed;
                if (c.FrostFrame != null)
                    c.FrostFrame.Visibility = Visibility.Collapsed;
                if (c.FrostTintFrame != null)
                    c.FrostTintFrame.Visibility = Visibility.Collapsed;
                if (frost && c.Tint != null)
                {
                    c.Tint.CornerRadius = new CornerRadius(radius);
                    c.Tint.Background = new SolidColorBrush(ColorOf(c.Prop.Bg));
                    c.Tint.Opacity = Math.Max(0, 1.0 - opacity) * 0.75;
                    c.Tint.Visibility = Visibility.Visible;
                }
                else if (c.Tint != null)
                {
                    c.Tint.Visibility = Visibility.Collapsed;
                }
            }

            bg.BorderBrush = new SolidColorBrush(border);
            bg.BorderThickness = new Thickness(drawBorder ? U(c, 1) : 0);
            bg.CornerRadius = new CornerRadius(radius);
            bg.Effect = null;
            ApplyFrostGeometry(c);
        }

        private static void ApplyWindowStyle(Comp c)
        {
            ImageBrush image = LoadImageBrush(c);
            ApplyBackground(c.Backdrop, c,
                            image != null ? (Brush)image : new SolidColorBrush(ColorOf(c.Prop.Bg)),
                            ColorOf(c.Prop.Border), true,
                            U(c, Math.Max(0, c.Prop.Radius)));
            c.Skin.Background = Brushes.Transparent;
            c.Skin.BorderThickness = new Thickness(0);
            c.Skin.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));

            c.TitleBar.Visibility = c.Prop.Borderless != 0 ? Visibility.Collapsed : Visibility.Visible;
            if (c.TitleBarBg != null)
                c.TitleBarBg.Background = new SolidColorBrush(Color.FromArgb(72, 255, 255, 255));
            if (c.TitleText != null)
            {
                c.TitleText.Text = Text.FromBytes(c.Prop.Title);
                c.TitleText.Foreground = new SolidColorBrush(ColorOf(c.Prop.Fg));
            }
            ApplyChromeState(c);
            ApplyTitleClip(c);
            ApplyOpaqueWindowRegion(c);
        }

        private static void ApplyEffect(Comp c)
        {
            c.Margin = 0;
            c.Skin.Effect = null;
            if (c.Backdrop != null)
                c.Backdrop.Effect = null;
            c.Glow.Effect = null;
            c.Glow.Visibility = Visibility.Collapsed;
            c.Glow.Margin = new Thickness(0);
            c.Glow.Background = null;

            // 有 PNG 底图时不叠加任何窗口效果
            if (!string.IsNullOrEmpty(Text.FromBytes(c.Prop.ImageFile)))
            {
                c.Skin.Margin = new Thickness(0);
                c.Glow.Margin = new Thickness(0);
                if (c.Backdrop != null)
                    c.Backdrop.Margin = new Thickness(0);
                if (c.Tint != null)
                    c.Tint.Margin = new Thickness(0);
                if (c.Kind == Const.K_WINDOW && c.Prop.MenuBlur != 0)
                    RestartBackdropTimer(c);
                return;
            }

            // 磨砂/Acrylic 只作用于窗口客户区；窗口投影/发光在 effect margin 里，
            // 不能把 margin 一起算进磨砂区域，否则磨砂会在窗口外形成白边。

            int blur = Math.Max(0, c.Prop.EffectBlur);
            int depth = Math.Max(0, c.Prop.EffectDepth);

            switch (c.Prop.Effect)
            {
                case Const.EF_SHADOW:
                {
                    // 投影/外发光统一由 RefreshWindowEffectImage 生成“只画在窗口外”的图，
                    // 不用 WPF Effect 作用在窗口内部元素上（那样会往里阴影/往里发光）。
                    // margin 留足 blur + depth，阴影渐变完整落在窗口外。
                    c.Margin = U(c, Math.Max(10, Math.Min(64, blur + depth)));
                    c.Glow.Visibility = Visibility.Visible;
                    break;
                }
                case Const.EF_GLOW:
                {
                    c.Margin = U(c, Math.Max(10, Math.Min(64, (int)Math.Round(blur * 1.5))));
                    c.Glow.Visibility = Visibility.Visible;
                    break;
                }
                case Const.EF_BLUR:
                {
                    c.Margin = U(c, 8);
                    BlurEffect blurEffect = new BlurEffect();
                    blurEffect.Radius = U(c, Math.Max(1, blur / 2.0));
                    c.Skin.Effect = blurEffect;
                    break;
                }
            }

            Thickness margin = new Thickness(c.Margin);
            c.Skin.Margin = margin;
            if (c.Backdrop != null)
                c.Backdrop.Margin = margin;
            if (c.Tint != null)
                c.Tint.Margin = margin;

            // 磨砂与窗口效果独立：即使 窗口效果=无，也要重新抓背景。
            if (c.Kind == Const.K_WINDOW && c.Prop.MenuBlur != 0)
                RestartBackdropTimer(c);
        }

        // 合并短时间内的多次几何/属性变化，只生成一次特效图。
        private static void ScheduleWindowEffect(Comp c)
        {
            if (c == null || c.Win == null)
                return;
            // 普通窗口（无投影/外发光）不排特效任务，避免每次几何变化都起定时器。
            if (c.Prop.Effect != Const.EF_SHADOW && c.Prop.Effect != Const.EF_GLOW)
                return;
            if (c.EffectTimer == null)
            {
                c.EffectTimer = new DispatcherTimer();
                c.EffectTimer.Interval = TimeSpan.FromMilliseconds(50);
                c.EffectTimer.Tick += delegate
                {
                    c.EffectTimer.Stop();
                    RefreshWindowEffectImage(c);
                };
            }
            c.EffectTimer.Stop();
            c.EffectTimer.Start();
        }

        // 生成“只画在窗口外”的投影/发光图：
        // 1) 1/6 分辨率画圆角剪影（投影按方向/深度偏移，发光不偏移）；
        // 2) box blur；
        // 3) 用 Region 把窗口自身的圆角区域裁掉，只留外侧。
        // 图像坐标按“图像→窗口”的实际缩放换算，贴回窗口时不会错位。
        private static void RefreshWindowEffectImage(Comp c)
        {
            if (c == null || c.Win == null || c.Glow == null || !c.Win.IsVisible)
                return;

            int effect = c.Prop.Effect;
            if (effect != Const.EF_SHADOW && effect != Const.EF_GLOW)
            {
                c.EffectBrush = null;
                c.EffectKey = null;
                c.Glow.Background = null;
                c.Glow.Visibility = Visibility.Collapsed;
                return;
            }

            double dpi = 1.0;
            try { dpi = VisualTreeHelper.GetDpi(c.Win).DpiScaleX; } catch { }
            if (dpi <= 0.1)
                dpi = 1.0;

            double w = c.Win.ActualWidth;
            double h = c.Win.ActualHeight;
            if (w <= 1 || h <= 1)
                return;
            int pw = (int)Math.Round(w * dpi);
            int ph = (int)Math.Round(h * dpi);
            if (pw < 8 || ph < 8)
                return;

            string key = effect + "|" + pw + "x" + ph + "|" + dpi.ToString("0.###") + "|" +
                         c.Prop.EffectBlur + "|" + c.Prop.EffectDepth + "|" + c.Prop.EffectDir + "|" +
                         c.Prop.EffectOpacity + "|" + c.Prop.EffectAlpha + "|" + c.Prop.EffectColor + "|" +
                         c.Prop.Radius + "|" + c.Margin.ToString("0.###");
            if (key == c.EffectKey && c.EffectBrush != null)
            {
                c.Glow.Background = c.EffectBrush;
                c.Glow.Visibility = Visibility.Visible;
                return;
            }

            BitmapSource src = BuildWindowEffectImage(c, pw, ph, dpi);
            if (src == null)
                return;
            ImageBrush brush = new ImageBrush(src);
            brush.Stretch = Stretch.Fill;
            brush.Freeze();
            c.EffectBrush = brush;
            c.EffectKey = key;
            c.Glow.Background = brush;
            c.Glow.CornerRadius = new CornerRadius(0);
            c.Glow.Opacity = 1.0;
            c.Glow.Visibility = Visibility.Visible;
        }

        private static BitmapSource BuildWindowEffectImage(Comp c, int width, int height, double dpi)
        {
            const int div = 6;
            int sw = Math.Max(2, (int)Math.Ceiling(width / (double)div));
            int sh = Math.Max(2, (int)Math.Ceiling(height / (double)div));

            // 图像会被 Stretch=Fill 拉到窗口大小；所有坐标按这个实际缩放换算，
            // 保证圆角、边距和阴影偏移贴回窗口时和 Backdrop 完全对齐。
            double sx = (double)sw / width;
            double sy = (double)sh / height;

            double marginX = c.Margin * dpi * sx;
            double marginY = c.Margin * dpi * sy;
            double fw = Math.Max(1.0, width * sx - 2 * marginX);
            double fh = Math.Max(1.0, height * sy - 2 * marginY);

            double radiusPx = U(c, Math.Max(0, c.Prop.Radius)) * dpi;
            double rx = Math.Max(0, Math.Min(radiusPx * sx, fw / 2));
            double ry = Math.Max(0, Math.Min(radiusPx * sy, fh / 2));

            int alpha = (int)Math.Round(
                Math.Max(0, Math.Min(100, c.Prop.EffectOpacity)) / 100.0 *
                Math.Max(0, Math.Min(255, c.Prop.EffectAlpha)));
            Color color = ColorOf(c.Prop.EffectColor);

            double blurPx = Math.Max(1, c.Prop.EffectBlur) * dpi;
            int blur = Math.Max(1, (int)Math.Round(blurPx * Math.Min(sx, sy) / 1.5));

            double dx = 0;
            double dy = 0;
            if (c.Prop.Effect == Const.EF_SHADOW)
            {
                double ang = c.Prop.EffectDir * Math.PI / 180.0;
                double depth = Math.Max(0, c.Prop.EffectDepth) * dpi;
                dx = Math.Cos(ang) * depth * sx;
                dy = Math.Sin(ang) * depth * sy;
            }

            try
            {
                using (System.Drawing.Bitmap bmp = new System.Drawing.Bitmap(sw, sh,
                           System.Drawing.Imaging.PixelFormat.Format32bppArgb))
                {
                    using (System.Drawing.Graphics g = System.Drawing.Graphics.FromImage(bmp))
                    {
                        g.SmoothingMode = System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
                        using (System.Drawing.Drawing2D.GraphicsPath path =
                               RoundedRectPath(marginX + dx, marginY + dy, fw, fh, rx, ry))
                        using (System.Drawing.SolidBrush brush = new System.Drawing.SolidBrush(
                                   System.Drawing.Color.FromArgb((byte)alpha, color.R, color.G, color.B)))
                        {
                            g.FillPath(brush, path);
                        }
                    }

                    BlurBitmap(bmp, blur, false);

                    using (System.Drawing.Bitmap masked = new System.Drawing.Bitmap(sw, sh,
                               System.Drawing.Imaging.PixelFormat.Format32bppArgb))
                    {
                        using (System.Drawing.Graphics g = System.Drawing.Graphics.FromImage(masked))
                        {
                            g.CompositingMode = System.Drawing.Drawing2D.CompositingMode.SourceCopy;
                            using (System.Drawing.Drawing2D.GraphicsPath frame =
                                   RoundedRectPath(marginX, marginY, fw, fh, rx, ry))
                            using (System.Drawing.Region outside =
                                   new System.Drawing.Region(
                                       new System.Drawing.RectangleF(0, 0, sw, sh)))
                            {
                                using (System.Drawing.Region inside =
                                       new System.Drawing.Region(frame))
                                {
                                    outside.Exclude(inside);
                                }
                                g.SetClip(outside, System.Drawing.Drawing2D.CombineMode.Replace);
                                g.DrawImageUnscaled(bmp, 0, 0);
                            }
                        }

                        System.Drawing.Rectangle rect = new System.Drawing.Rectangle(0, 0, sw, sh);
                        System.Drawing.Imaging.BitmapData data = masked.LockBits(rect,
                            System.Drawing.Imaging.ImageLockMode.ReadOnly,
                            System.Drawing.Imaging.PixelFormat.Format32bppArgb);
                        byte[] pixels = new byte[data.Stride * sh];
                        Marshal.Copy(data.Scan0, pixels, 0, pixels.Length);
                        masked.UnlockBits(data);

                        if (Environment.GetEnvironmentVariable("ELWP_DEBUG_EFFECT_IMAGE") == "1")
                        {
                            try
                            {
                                masked.Save(Path.Combine(Path.GetTempPath(),
                                            "ELWP-effect-debug.png"),
                                            System.Drawing.Imaging.ImageFormat.Png);
                            }
                            catch { }
                        }

                        BitmapSource src = BitmapSource.Create(sw, sh, 96, 96,
                            PixelFormats.Bgra32, null, pixels, data.Stride);
                        src.Freeze();
                        return src;
                    }
                }
            }
            catch (Exception ex)
            {
                Bridge.Log("window effect image: " + ex.Message);
                return null;
            }
        }

        private static System.Drawing.Drawing2D.GraphicsPath RoundedRectPath(
            double x, double y, double w, double h, double rx, double ry)
        {
            System.Drawing.Drawing2D.GraphicsPath path = new System.Drawing.Drawing2D.GraphicsPath();
            if (rx <= 0.5 && ry <= 0.5)
            {
                path.AddRectangle(new System.Drawing.RectangleF(
                    (float)x, (float)y, (float)w, (float)h));
                return path;
            }
            float dX = (float)Math.Min(rx * 2, w);
            float dY = (float)Math.Min(ry * 2, h);
            path.AddArc((float)x, (float)y, dX, dY, 180, 90);
            path.AddArc((float)(x + w - dX), (float)y, dX, dY, 270, 90);
            path.AddArc((float)(x + w - dX), (float)(y + h - dY), dX, dY, 0, 90);
            path.AddArc((float)x, (float)(y + h - dY), dX, dY, 90, 90);
            path.CloseFigure();
            return path;
        }

        private static void ApplyAero(Comp c)
        {
            if (c == null || c.Kind != Const.K_WINDOW || c.Win == null)
                return;

            // Windows 10/11 的 DWM 不再向 layered WPF 窗口提供 Win7 那种 Aero Glass。
            // 强行调用 WCA_ACCENT_POLICY / DWM blur 会整体发暗或出现白色外框。
            // 当前磨砂由 RefreshBackdrop() 实现：抓取窗口后面的桌面，
            // 在窗口内部做两遍 box blur（近似高斯），再叠加半透明 tint。
        }

        private static BitmapSource MakeBlurSource(BlurPatch patch)
        {
            BitmapSource source = BitmapSource.Create(patch.W, patch.H, 96, 96,
                PixelFormats.Bgra32, null, patch.Pixels, patch.Stride);
            source.Freeze();
            return source;
        }

        // 把磨砂快照贴到对应位置：整窗模式贴背景层；
        // 实体区域/仅边框模式贴到圆角环 Path 上（内边界圆角由几何裁剪）。
        private static void SetBlurImage(Comp c, BlurPatch patch)
        {
            if (c == null || patch == null)
                return;
            ImageBrush brush = new ImageBrush(MakeBlurSource(patch));
            brush.Stretch = Stretch.Fill;
            if (IsBorderFrost(c) && c.FrostRing != null)
                c.FrostRing.Fill = brush;
            else if (c.Backdrop != null)
                c.Backdrop.Background = brush;
        }

        private static BlurPatch ClonePatch(BlurPatch p)
        {
            BlurPatch n = new BlurPatch();
            n.W = p.W;
            n.H = p.H;
            n.Stride = p.Stride;
            n.Pixels = (byte[])p.Pixels.Clone();
            return n;
        }

        private static void StartBlurBlend(Comp c, BlurPatch patch)
        {
            if (c == null || patch == null)
                return;
            if (c.BlendTimer != null)
            {
                c.BlendTimer.Stop();
                c.BlendTimer = null;
            }

            if (c.BlurSnapshot == null || !c.BlurSnapshot.SameLayout(patch))
            {
                SetBlurImage(c, patch);
                c.BlurSnapshot = ClonePatch(patch);
                c.LastFadeTick = Environment.TickCount;
                return;
            }

            BlurPatch old = c.BlurSnapshot;
            int start = Environment.TickCount;
            c.LastFadeTick = start;
            DispatcherTimer timer = new DispatcherTimer();
            timer.Interval = TimeSpan.FromMilliseconds(33);
            c.BlendTimer = timer;
            timer.Tick += delegate
            {
                int elapsed = Environment.TickCount - start;
                double t = Math.Max(0.0, Math.Min(1.0, elapsed / 2000.0));
                if (t >= 1.0)
                {
                    SetBlurImage(c, patch);
                    c.BlurSnapshot = ClonePatch(patch);
                    timer.Stop();
                    c.BlendTimer = null;
                    return;
                }
                BlurPatch blend = new BlurPatch();
                blend.W = patch.W;
                blend.H = patch.H;
                blend.Stride = patch.Stride;
                blend.Pixels = new byte[patch.Pixels.Length];
                for (int i = 0; i < patch.Pixels.Length; i++)
                    blend.Pixels[i] = (byte)(old.Pixels[i] + (patch.Pixels[i] - old.Pixels[i]) * t);
                SetBlurImage(c, blend);
            };
            timer.Start();
        }

        private static void FadeIn(UIElement element)
        {
            if (element == null)
                return;
            DoubleAnimation fade = new DoubleAnimation(0.55, 1.0,
                TimeSpan.FromMilliseconds(5000));
            fade.EasingFunction = new CubicEase { EasingMode = EasingMode.EaseInOut };
            element.BeginAnimation(UIElement.OpacityProperty, fade);
        }

        private static bool IsBorderFrost(Comp c)
        {
            // 「实体区域」开 = 内容区不磨砂，只处理标题栏 + 左右/底部边框；
            // 关 = 整个窗口都磨砂。旧的「磨砂范围」已合并到本开关。
            return c != null && c.Kind == Const.K_WINDOW && c.Prop.MenuBlur != 0 &&
                   c.Prop.SolidRegion != 0;
        }

        private static void RestartBackdropTimer(Comp c)
        {
            RestartBackdropTimer(c, 240);
        }

        private static void RestartBackdropTimer(Comp c, int delayMs)
        {
            if (c == null || c.BackdropTimer == null)
                return;
            c.BackdropTimer.Stop();
            c.BackdropTimer.Interval = TimeSpan.FromMilliseconds(Math.Max(30, delayMs));
            c.BackdropTimer.Start();
        }

        // 一块要截取的小区域（Source，窗口客户区物理像素）以及它在 1/4 合成图里的目标位置。
        private sealed class FrostSlice
        {
            public System.Drawing.Rectangle Source;
            public int X;
            public int Y;
            public int W;
            public int H;
        }

        // 计算需要截取/模糊的小块。
        // 整窗磨砂：整个客户区一块；
        // 仅边框/实体区域：上（含左右内圆角）、左、右、下（含内圆角）四块。
        // 上/下块向内多抓一个实体圆角半径，保证圆角拐角处也有模糊数据。
        private static List<FrostSlice> BuildFrostSlices(Comp c, int width, int height,
                                                         double dpiScale, out int compW, out int compH)
        {
            List<FrostSlice> slices = new List<FrostSlice>();
            double wDip = width / dpiScale;
            double hDip = height / dpiScale;
            double mDip, bwDip, topBandDip, srDip;
            Rect outer, inner;
            FrostLayout(c, wDip, hDip, out mDip, out bwDip, out topBandDip, out outer, out inner, out srDip);

            int margin = Math.Max(0, (int)Math.Round(mDip * dpiScale));
            int ow = Math.Max(1, width - margin * 2);
            int oh = Math.Max(1, height - margin * 2);
            compW = Math.Max(1, ow / 4);
            compH = Math.Max(1, oh / 4);

            if (!IsBorderFrost(c))
            {
                FrostSlice all = new FrostSlice();
                all.Source = new System.Drawing.Rectangle(margin, margin, ow, oh);
                all.X = 0;
                all.Y = 0;
                all.W = compW;
                all.H = compH;
                slices.Add(all);
                return slices;
            }

            int bw = Math.Max(1, (int)Math.Round(bwDip * dpiScale));
            int topBand = Math.Max(1, (int)Math.Round(topBandDip * dpiScale));
            int sr = Math.Max(0, (int)Math.Round(srDip * dpiScale));
            bw = Math.Min(bw, Math.Max(1, Math.Min(ow, oh) / 2));
            topBand = Math.Min(topBand, Math.Max(1, oh - bw));
            int midH = Math.Max(1, oh - topBand - bw);
            int maxSr = Math.Max(0, Math.Min(ow - 2 * bw, midH) / 2);
            if (sr > maxSr)
                sr = maxSr;

            int x1 = Math.Max(1, Math.Min(compW - 1, (int)Math.Round(bw / 4.0)));
            int y1 = Math.Max(0, Math.Min(compH - 1, (int)Math.Round(topBand / 4.0)));
            int y2 = Math.Max(y1 + 1, Math.Min(compH, (int)Math.Round((oh - bw) / 4.0)));
            int yTopEnd = Math.Max(y1 + 1, Math.Min(y2, (int)Math.Round((topBand + sr) / 4.0)));
            int yBotStart = Math.Max(0, Math.Min(y2 - 1, (int)Math.Round((oh - bw - sr) / 4.0)));

            // 上：整宽 + 向下多抓 sr（覆盖左右内圆角的拐角）
            FrostSlice top = new FrostSlice();
            top.Source = new System.Drawing.Rectangle(margin, margin, ow,
                                                      Math.Min(oh, topBand + sr));
            top.X = 0;
            top.Y = 0;
            top.W = compW;
            top.H = yTopEnd;
            slices.Add(top);

            // 左/右：中间段
            FrostSlice left = new FrostSlice();
            left.Source = new System.Drawing.Rectangle(margin, margin + topBand, bw, midH);
            left.X = 0;
            left.Y = y1;
            left.W = x1;
            left.H = Math.Max(1, y2 - y1);
            slices.Add(left);

            FrostSlice right = new FrostSlice();
            right.Source = new System.Drawing.Rectangle(margin + ow - bw, margin + topBand, bw, midH);
            right.X = compW - x1;
            right.Y = y1;
            right.W = x1;
            right.H = Math.Max(1, y2 - y1);
            slices.Add(right);

            // 下：整宽 + 向上多抓 sr
            int botH = Math.Min(oh, bw + sr);
            FrostSlice bottom = new FrostSlice();
            bottom.Source = new System.Drawing.Rectangle(margin, margin + oh - botH, ow, botH);
            bottom.X = 0;
            bottom.Y = yBotStart;
            bottom.W = compW;
            bottom.H = Math.Max(1, compH - yBotStart);
            slices.Add(bottom);

            return slices;
        }

        // 抓取所有小块 → 各自降采样 + 模糊 → 拼成一张 1/4 的整面图。
        // 整窗模式就是整块模糊图；实体区域模式中间是透明区，
        // 但会被圆角环路径裁掉，不会显示出来。
        private static BlurPatch CaptureBackdropSnapshot(Comp c, int screenX, int screenY,
                                                         int width, int height, double dpiScale)
        {
            int compW, compH;
            List<FrostSlice> slices = BuildFrostSlices(c, width, height, dpiScale, out compW, out compH);
            if (slices.Count == 0)
                return null;

            int blurRadius = Math.Max(2, (int)Math.Round(18 * dpiScale / 4));
            BlurPatch patch = new BlurPatch();
            using (System.Drawing.Bitmap comp = new System.Drawing.Bitmap(compW, compH,
                       System.Drawing.Imaging.PixelFormat.Format32bppArgb))
            {
                using (System.Drawing.Graphics cg = System.Drawing.Graphics.FromImage(comp))
                {
                    cg.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.HighQualityBilinear;
                    foreach (FrostSlice s in slices)
                    {
                        int rw = Math.Max(1, s.Source.Width);
                        int rh = Math.Max(1, s.Source.Height);
                        int tw = Math.Max(1, s.W);
                        int th = Math.Max(1, s.H);
                        using (System.Drawing.Bitmap raw = new System.Drawing.Bitmap(rw, rh,
                                   System.Drawing.Imaging.PixelFormat.Format32bppArgb))
                        {
                            using (System.Drawing.Graphics g = System.Drawing.Graphics.FromImage(raw))
                            {
                                g.CopyFromScreen(screenX + s.Source.X, screenY + s.Source.Y, 0, 0,
                                    new System.Drawing.Size(rw, rh),
                                    System.Drawing.CopyPixelOperation.SourceCopy);
                            }
                            using (System.Drawing.Bitmap small = new System.Drawing.Bitmap(tw, th,
                                       System.Drawing.Imaging.PixelFormat.Format32bppArgb))
                            {
                                using (System.Drawing.Graphics sg = System.Drawing.Graphics.FromImage(small))
                                {
                                    sg.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.HighQualityBilinear;
                                    sg.DrawImage(raw, 0, 0, tw, th);
                                }
                                BlurBitmap(small, blurRadius);
                                cg.DrawImage(small, s.X, s.Y, tw, th);
                            }
                        }
                    }
                }

                System.Drawing.Rectangle cr = new System.Drawing.Rectangle(0, 0, compW, compH);
                System.Drawing.Imaging.BitmapData data = comp.LockBits(cr,
                    System.Drawing.Imaging.ImageLockMode.ReadOnly,
                    System.Drawing.Imaging.PixelFormat.Format32bppArgb);
                patch.W = compW;
                patch.H = compH;
                patch.Stride = data.Stride;
                patch.Pixels = new byte[data.Stride * compH];
                Marshal.Copy(data.Scan0, patch.Pixels, 0, patch.Pixels.Length);
                comp.UnlockBits(data);
            }
            return patch;
        }

        private static void RefreshBackdrop(Comp c)
        {
            if (c == null || c.Kind != Const.K_WINDOW || c.Prop.MenuBlur == 0 ||
                c.Win == null || !c.Win.IsVisible || c.Backdrop == null)
                return;

            // 一秒淡入期间不要再换图，否则会重新从 0.55 开始，视觉上闪烁。
            int sinceFade = Environment.TickCount - c.LastFadeTick;
            if (c.LastFadeTick != 0 && sinceFade >= 0 && sinceFade < 2000)
            {
                RestartBackdropTimer(c, 2000 - sinceFade + 30);
                return;
            }

            // 拖动/改属性会连续触发；限制抓屏+模糊频率，避免 UI 线程卡顿。
            int nowTick = Environment.TickCount;
            if (unchecked(nowTick - s_lastBackdropTick) < 120)
            {
                // 不要静默丢弃：安排一次延后刷新，否则连续改属性后
                // 背景可能一直停留在旧的纯色层。
                RestartBackdropTimer(c);
                return;
            }
            s_lastBackdropTick = nowTick;

            try
            {
                double dpiScale = 1.0;
                IntPtr hwnd = new WindowInteropHelper(c.Win).Handle;
                try { dpiScale = VisualTreeHelper.GetDpi(c.Win).DpiScaleX; } catch { }
                try
                {
                    uint d = NativeMethods.GetDpiForWindow(c.Hwnd);
                    if (d > 0) dpiScale = Math.Max(dpiScale, d / 96.0);
                }
                catch { }
                if (dpiScale <= 0.1)
                    dpiScale = 1.0;
                Point p = c.Win.PointToScreen(new Point(0, 0));
                int x = (int)Math.Round(p.X);
                int y = (int)Math.Round(p.Y);
                int width = (int)Math.Round(c.Win.ActualWidth * dpiScale);
                int height = (int)Math.Round(c.Win.ActualHeight * dpiScale);
                if (width <= 0 || height <= 0)
                    return;

                bool demo = Environment.GetEnvironmentVariable("ELWP_DEMO_CAPTURE") == "1";
                bool excluded = false;
                if (!demo)
                {
                    // 让窗口不参与屏幕捕获，抓到的是窗口后面的桌面。
                    excluded = NativeMethods.SetWindowDisplayAffinity(hwnd, 0x11);
                }
                bool hideForCapture = demo || !excluded;

                BlurPatch snapshot = null;
                try
                {
                    if (demo || hideForCapture)
                    {
                        // 窗口隐藏后再抓：拿到的是窗口后面的桌面/下层窗口。
                        c.Win.Opacity = 0;
                        c.Win.UpdateLayout();
                        Thread.Sleep(demo ? 40 : 20);
                    }
                    snapshot = CaptureBackdropSnapshot(c, x, y, width, height, dpiScale);
                }
                finally
                {
                    if (demo || hideForCapture)
                    {
                        c.Win.Opacity = 1;
                        c.Win.UpdateLayout();
                    }
                    if (excluded)
                        NativeMethods.SetWindowDisplayAffinity(hwnd, 0);
                }

                if (snapshot != null)
                    StartBlurBlend(c, snapshot);
            }
            catch (Exception ex)
            {
                Bridge.Log("backdrop capture: " + ex.Message);
            }
        }

        private static void BlurBitmap(System.Drawing.Bitmap bmp, int radius)
        {
            BlurBitmap(bmp, radius, true);
        }

        private static void BlurBitmap(System.Drawing.Bitmap bmp, int radius, bool opaque)
        {
            int w = bmp.Width;
            int h = bmp.Height;
            System.Drawing.Rectangle rect = new System.Drawing.Rectangle(0, 0, w, h);
            System.Drawing.Imaging.BitmapData data = bmp.LockBits(rect,
                System.Drawing.Imaging.ImageLockMode.ReadWrite,
                System.Drawing.Imaging.PixelFormat.Format32bppArgb);
            int stride = data.Stride;
            byte[] src = new byte[stride * h];
            Marshal.Copy(data.Scan0, src, 0, src.Length);
            byte[] dst = new byte[src.Length];

            // 水平 + 垂直两次 box blur，视觉上接近 Aero 的高斯磨砂。
            for (int pass = 0; pass < 2; pass++)
            {
                for (int y = 0; y < h; y++)
                {
                    int row = y * stride;
                    for (int x = 0; x < w; x++)
                    {
                        int r = 0, g = 0, b = 0, a = 0, n = 0;
                        int x0 = Math.Max(0, x - radius);
                        int x1 = Math.Min(w - 1, x + radius);
                        for (int xx = x0; xx <= x1; xx++)
                        {
                            int o = row + xx * 4;
                            b += src[o]; g += src[o + 1]; r += src[o + 2]; a += src[o + 3]; n++;
                        }
                        int p = row + x * 4;
                        dst[p] = (byte)(b / n);
                        dst[p + 1] = (byte)(g / n);
                        dst[p + 2] = (byte)(r / n);
                        dst[p + 3] = opaque ? (byte)255 : (byte)(a / n);
                    }
                }
                Buffer.BlockCopy(dst, 0, src, 0, src.Length);

                for (int x = 0; x < w; x++)
                {
                    for (int y = 0; y < h; y++)
                    {
                        int r = 0, g = 0, b = 0, a = 0, n = 0;
                        int y0 = Math.Max(0, y - radius);
                        int y1 = Math.Min(h - 1, y + radius);
                        for (int yy = y0; yy <= y1; yy++)
                        {
                            int o = yy * stride + x * 4;
                            b += src[o]; g += src[o + 1]; r += src[o + 2]; a += src[o + 3]; n++;
                        }
                        int p = y * stride + x * 4;
                        dst[p] = (byte)(b / n);
                        dst[p + 1] = (byte)(g / n);
                        dst[p + 2] = (byte)(r / n);
                        dst[p + 3] = opaque ? (byte)255 : (byte)(a / n);
                    }
                }
                Buffer.BlockCopy(dst, 0, src, 0, src.Length);
            }

            Marshal.Copy(src, 0, data.Scan0, src.Length);
            bmp.UnlockBits(data);
        }

        // 不透明窗口没有逐像素透明，WPF 的圆角只能把内容画圆，窗口四角仍是底色。
        // 用窗口区域把四个角真正裁掉，否则会留下四个白角。
        private static void ApplyOpaqueWindowRegion(Comp c)
        {
            if (c == null || c.Win == null) return;
            try
            {
                WindowInteropHelper helper = new WindowInteropHelper(c.Win);
                IntPtr hwnd = helper.Handle;
                if (hwnd == IntPtr.Zero) return;

                if (c.Prop.WinTransparent != 0)
                {
                    NativeMethods.SetWindowRgn(hwnd, IntPtr.Zero, true);
                    return;
                }

                RECT rc;
                bool gotRect = NativeMethods.GetWindowRect(hwnd, out rc);
                int w = rc.Right - rc.Left;
                int h = rc.Bottom - rc.Top;
                if (!gotRect || w <= 0 || h <= 0) return;

                // WPF 的 Backdrop.CornerRadius 是 U(c, radius)=radius/DPI DIP，
                // 换算回窗口物理像素正好是 radius；这里不能再乘一次 DPI，
                // 否则窗口区域比内容圆角更大，中间会露出四个白角。
                int radius = (int)Math.Round((double)Math.Max(0, c.Prop.Radius));
                if (radius <= 0)
                {
                    NativeMethods.SetWindowRgn(hwnd, IntPtr.Zero, true);
                    return;
                }
                int limit = Math.Min(w, h) / 2;
                if (radius > limit) radius = limit;

                IntPtr rgn = NativeMethods.CreateRoundRectRgn(0, 0, w + 1, h + 1, radius * 2, radius * 2);
                if (rgn == IntPtr.Zero) return;
                int ret = NativeMethods.SetWindowRgn(hwnd, rgn, true);
                if (ret == 0)
                    NativeMethods.DeleteObject(rgn);   // 失败时系统没接管
                // Win11 额外告诉 DWM 走圆角，避免 WindowChrome 又把窗口拉成直角。
                int pref = radius > 0 ? 2 : 1;          // DWMWCP_ROUND / DWMWCP_DONOTROUND
                try { NativeMethods.DwmSetWindowAttribute(hwnd, 33, ref pref, sizeof(int)); } catch { }
            }
            catch { }
        }

        private static void ApplyWindowGeometry(Comp c)
        {
            if (c.Win == null)
                return;

            // WPF 窗口就是设计期 WPF窗口 组件的矩形；
            // 宿主窗体已经被 SW_HIDE（隐藏宿主=真），不需要再把 WPF 窗口撑满宿主客户区，
            // 否则组件外围会出现一圈宿主/背景色大白框。
            int x = c.Rect.Left;
            int y = c.Rect.Top;
            int w = c.Rect.Right - c.Rect.Left;
            int h = c.Rect.Bottom - c.Rect.Top;
            c.OriginX = x;
            c.OriginY = y;

            double s = c.Scale <= 0 ? 1.0 : c.Scale;
            c.Win.Left = x / s - c.Margin;
            c.Win.Top = y / s - c.Margin;
            c.Win.Width = Math.Max(1, w / s + 2 * c.Margin);
            c.Win.Height = Math.Max(1, h / s + 2 * c.Margin);
            ApplyFrostGeometry(c);
            ApplyOpaqueWindowRegion(c);
            ScheduleWindowEffect(c);

            foreach (Comp child in s_comps.Values)
            {
                if (child.OwnerId == c.Id)
                    UpdateChildPosition(child);
            }
        }

        private static void ApplyChildGeometry(Comp c)
        {
            if (c.Element == null || c.InTitle)
                return;
            double s = c.Scale <= 0 ? 1.0 : c.Scale;
            double w = c.HasArranged ? c.AW : (c.Rect.Right - c.Rect.Left);
            double h = c.HasArranged ? c.AH : (c.Rect.Bottom - c.Rect.Top);
            c.Element.Width = Math.Max(1, w / s);
            c.Element.Height = Math.Max(1, h / s);
        }

        private static void UpdateChildPosition(Comp c)
        {
            if (c.Element == null || c.InTitle)
                return;
            Comp owner;
            if (!s_comps.TryGetValue(c.OwnerId, out owner) || owner.Canvas == null || c.Element == null)
                return;
            double s = owner.Scale <= 0 ? 1.0 : owner.Scale;
            double x = c.HasArranged ? c.AX : c.Rect.Left;
            double y = c.HasArranged ? c.AY : c.Rect.Top;
            Canvas.SetLeft(c.Element, (x - owner.OriginX) / s);
            Canvas.SetTop(c.Element, (y - owner.OriginY) / s);
        }

        // ------------------------------------------------------------------
        // 几何 / 显隐 / 附加 / 销毁

        private static void Geom(BridgeCommand cmd)
        {
            Comp c;
            if (!s_comps.TryGetValue(cmd.BridgeId, out c))
                return;

            c.Rect = cmd.Rect;
            if (c.Kind == Const.K_WINDOW)
            {
                ApplyWindowGeometry(c);
                RelayoutWindow(c.Id);
                RefreshBackdrop(c);
                return;
            }

            ApplyChildGeometry(c);
            UpdateChildPosition(c);
            RelayoutOwner(c);
        }

        private static void Vis(BridgeCommand cmd)
        {
            Comp c;
            if (!s_comps.TryGetValue(cmd.BridgeId, out c))
                return;

            c.Visible = cmd.IntValue != 0;
            if (c.Kind == Const.K_WINDOW)
            {
                if (c.Visible)
                {
                    c.Win.Show();
                    ScheduleWindowEffect(c);
                }
                else
                    c.Win.Hide();
            }
            else if (c.Element != null)
            {
                c.Element.Visibility = c.Visible ? Visibility.Visible : Visibility.Collapsed;
                if (c.ScrollTrack != null)
                {
                    c.ScrollTrack.Visibility = c.Visible ? c.ScrollTrack.Visibility : Visibility.Collapsed;
                    c.ScrollThumb.Visibility = c.Visible ? c.ScrollThumb.Visibility : Visibility.Collapsed;
                }
                RelayoutOwner(c);
            }
        }

        private static void Attach(int childId, int ownerId)
        {
            Comp child;
            Comp owner;
            if (!s_comps.TryGetValue(childId, out child) || !s_comps.TryGetValue(ownerId, out owner))
                return;
            if (owner.Kind != Const.K_WINDOW || owner.Canvas == null || child.Element == null)
                return;

            child.OwnerId = ownerId;
            // 子组件跟随窗口的 DPI 缩放；可单独关闭。
            child.Scale = child.Prop.DpiScale != 0 ? owner.Scale : 1.0;
            s_orphans.Remove(child);
            PlaceChild(child);
            ApplyChildGeometry(child);
            RelayoutWindow(ownerId);
        }

        private static void AdoptOrphans(Comp win)
        {
            List<Comp> copy = new List<Comp>(s_orphans);
            foreach (Comp child in copy)
            {
                if (child.Element == null)
                    continue;
                int cx = (child.Rect.Left + child.Rect.Right) / 2;
                int cy = (child.Rect.Top + child.Rect.Bottom) / 2;
                if (cx < win.Rect.Left || cx >= win.Rect.Right ||
                    cy < win.Rect.Top || cy >= win.Rect.Bottom)
                    continue;
                Attach(child.Id, win.Id);
            }
        }

        private static void Destroy(int bridgeId)
        {
            Comp c;
            if (!s_comps.TryGetValue(bridgeId, out c))
                return;
            CloseColorPalette(c);
            if (c.Kind == Const.K_MENU)
                DetachContextMenu(c);
            foreach (Comp other in s_comps.Values)
                if (other != c && other.Kind == Const.K_MENU && other.ContextTarget == c)
                    DetachContextMenu(other);

            if (c.Kind == Const.K_MEDIA)
                Media.Destroy(c);
            if (c.Kind == Const.K_WEB)
                Web.Destroy(c);
            if (c.Kind == Const.K_FLASH || c.Kind == Const.K_FLASH_PLAYER)
                Flash.Destroy(c);
            s_comps.Remove(bridgeId);
            s_orphans.Remove(c);
            Bridge.Log("destroy id=" + bridgeId + " kind=" + c.Kind);
            int ownerId = c.OwnerId;

            if (c.Kind == Const.K_WINDOW)
            {
                if (c.EffectTimer != null)
                {
                    c.EffectTimer.Stop();
                    c.EffectTimer = null;
                }
                if (c.PaletteSnapshotTimer != null)
                {
                    c.PaletteSnapshotTimer.Stop();
                    c.PaletteSnapshotTimer = null;
                }
                if (c.Win != null)
                {
                    c.CloseRequested = true;
                    c.Win.Close();
                }
            }
            else if (c.Element != null)
            {
                Panel parent = c.Element.Parent as Panel;
                if (parent != null)
                    parent.Children.Remove(c.Element);
            }

            if (c.ScrollTrack != null)
            {
                Panel p = c.ScrollTrack.Parent as Panel;
                if (p != null) p.Children.Remove(c.ScrollTrack);
            }
            if (c.ScrollThumb != null)
            {
                Panel p = c.ScrollThumb.Parent as Panel;
                if (p != null) p.Children.Remove(c.ScrollThumb);
            }

            if (ownerId != 0)
                RelayoutWindow(ownerId);
        }

        private static void Activate(int bridgeId)
        {
            Comp c;
            if (s_comps.TryGetValue(bridgeId, out c) && c.Win != null)
                c.Win.Activate();
        }

        // ------------------------------------------------------------------
        // 工具

        private static void Raise(int id, int ev, int arg, string text)
        {
            Action<int, int, int, string> r = s_raise;
            if (r == null)
                return;
            try { r(id, ev, arg, text); }
            catch (Exception ex) { Bridge.Log("Raise: " + ex); }
        }

        private static double GetScale(IntPtr hwnd)
        {
            // 宿主不感知 DPI 时，原生坐标是逻辑像素；WPF 线程用 PMv2 渲染，
            // 直接按 1 DIP = 1 逻辑像素，文字/边框才会清晰且大小一致。
            if (Bridge.HostAwareness == 0 || Bridge.HostAwareness == -1)
                return 1.0;

            try
            {
                uint dpi = NativeMethods.GetDpiForWindow(hwnd);
                if (dpi > 0)
                    return dpi / 96.0;
            }
            catch { }
            return 1.0;
        }

        private static void ApplyTextFont(Comp c, TextBlock text, double size)
        {
            if (text == null)
                return;
            try
            {
                string name = Text.FromBytes(c.Prop.FontName);
                if (string.IsNullOrEmpty(name))
                    name = "Microsoft YaHei";
                text.FontFamily = new FontFamily(name);
            }
            catch
            {
                text.FontFamily = UiFont;
            }
            text.FontSize = size;
            text.FontWeight = c.Prop.FontBold != 0 ? FontWeights.Bold : FontWeights.Normal;
            text.FontStyle = c.Prop.FontItalic != 0 ? FontStyles.Italic : FontStyles.Normal;
            text.TextDecorations = c.Prop.FontUnderline != 0 ? TextDecorations.Underline : null;
        }

        private static double U(Comp c, double px)
        {
            double s = (c == null || c.Scale <= 0) ? 1.0 : c.Scale;
            return px / s;
        }

        private static Color ColorOf(uint color)
        {
            return Color.FromRgb((byte)(color & 0xFF),
                                 (byte)((color >> 8) & 0xFF),
                                 (byte)((color >> 16) & 0xFF));
        }

        private static Color Mix(Color a, Color b, double t)
        {
            return Color.FromRgb(
                (byte)(a.R + (b.R - a.R) * t),
                (byte)(a.G + (b.G - a.G) * t),
                (byte)(a.B + (b.B - a.B) * t));
        }

        private static void AnimateScale(ScaleTransform scale, double value, int ms)
        {
            DoubleAnimation ax = new DoubleAnimation(value, TimeSpan.FromMilliseconds(ms));
            DoubleAnimation ay = new DoubleAnimation(value, TimeSpan.FromMilliseconds(ms));
            ax.EasingFunction = new CubicEase { EasingMode = EasingMode.EaseOut };
            ay.EasingFunction = new CubicEase { EasingMode = EasingMode.EaseOut };
            scale.BeginAnimation(ScaleTransform.ScaleXProperty, ax);
            scale.BeginAnimation(ScaleTransform.ScaleYProperty, ay);
        }

        // 菜单项格式：
        //   文件
        //     新建
        //     打开
        //   编辑
        //     复制
        // 行首两个空格/Tab 表示子项；字面 "\n" 也当作换行。
        private static List<MenuEntry> ParseMenuTree(string text)
        {
            List<MenuEntry> roots = new List<MenuEntry>();
            if (string.IsNullOrEmpty(text))
            {
                MenuEntry file = new MenuEntry();
                file.Text = "文件";
                roots.Add(file);
                return roots;
            }

            text = text.Replace("\\n", "\n");
            string[] lines = text.Split(new char[] { '\n' });
            List<MenuEntry> stack = new List<MenuEntry>();

            foreach (string rawLine in lines)
            {
                string line = rawLine.Replace("\r", string.Empty);
                if (line.Trim().Length == 0)
                    continue;

                int indent = 0;
                while (indent < line.Length && (line[indent] == ' ' || line[indent] == '\t'))
                    indent += (line[indent] == '\t') ? 2 : 1;

                string item = line.Trim();
                MenuEntry entry = new MenuEntry();
                entry.Indent = indent;

                if (item == "-" || item == "--")
                {
                    entry.IsSeparator = true;
                    entry.Text = string.Empty;
                }
                else
                {
                    // 前缀：* = 勾选， # = 禁用；可组合，如 "*#打开"。
                    while (item.Length > 0 && (item[0] == '*' || item[0] == '#'))
                    {
                        if (item[0] == '*') entry.Checked = true;
                        if (item[0] == '#') entry.Enabled = false;
                        item = item.Substring(1).TrimStart();
                    }
                    // @图标路径|文本
                    if (item.StartsWith("@"))
                    {
                        int bar = item.IndexOf('|');
                        if (bar > 1)
                        {
                            entry.IconPath = item.Substring(1, bar - 1).Trim();
                            item = item.Substring(bar + 1).Trim();
                        }
                    }
                    entry.Text = item;
                }

                while (stack.Count > 0 && stack[stack.Count - 1].Indent >= indent)
                    stack.RemoveAt(stack.Count - 1);

                if (stack.Count == 0)
                    roots.Add(entry);
                else
                    stack[stack.Count - 1].Children.Add(entry);

                if (!entry.IsSeparator)
                    stack.Add(entry);
            }

            if (roots.Count == 0)
            {
                MenuEntry file = new MenuEntry();
                file.Text = "文件";
                roots.Add(file);
            }
            return roots;
        }

        private static void CopyString(ref byte[] field, string text)
        {
            byte[] b = (Text.Utf8Mode ? new UTF8Encoding(false) : System.Text.Encoding.GetEncoding(936))
                       .GetBytes(text ?? string.Empty);
            int n = Math.Min(b.Length, field.Length - 1);
            Array.Clear(field, 0, field.Length);
            Array.Copy(b, 0, field, 0, n);
        }
    }
}
