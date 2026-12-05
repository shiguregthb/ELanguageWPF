using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Threading;

namespace ELanguageWPF
{
    /// <summary>
    /// 原生支持库的托管入口。协议见 docs/architecture.md 第 5 节。
    /// </summary>
    public static class Bridge
    {
        [UnmanagedFunctionPointer(CallingConvention.StdCall)]
        public delegate void EventCallback(int kind, int handle, int eventId, int arg, IntPtr utf8Text);

        private const int WS_CHILD = 0x40000000;
        private const int WS_VISIBLE = 0x10000000;
        private const int WS_POPUP = unchecked((int)0x80000000);
        private const uint SWP_NOZORDER = 0x0004;
        private const uint SWP_NOACTIVATE = 0x0010;

        private static readonly Dictionary<int, Unit> s_units = new Dictionary<int, Unit>();
        private static EventCallback s_cb;
        private static Dispatcher s_ui;
        private static int s_awareness = 0;
        private static readonly ManualResetEventSlim s_ready = new ManualResetEventSlim(false);

        [DllImport("user32.dll")]
        private static extern bool SetWindowPos(IntPtr hWnd, IntPtr after, int x, int y, int cx, int cy, uint flags);

        [DllImport("user32.dll")]
        private static extern IntPtr SetThreadDpiAwarenessContext(IntPtr ctx);

        // ------------------------------------------------------------------
        // 入口

        public static int Entry(string command)
        {
            try
            {
                string[] p = (command ?? string.Empty).Split('|');
                if (p.Length == 0) return 0;

                switch (p[0])
                {
                    case "init":    return CmdInit(p);
                    case "create":  return CmdCreate(p);
                    case "set":     return CmdSet(p);
                    case "resize":  return CmdResize(p);
                    case "destroy": return CmdDestroy(p);
                    case "bgp":     return CmdParentBg(p);
                    case "ping":    return 1;
                }
                return 0;
            }
            catch (Exception ex)
            {
                Log(ex.ToString());
                return 0;
            }
        }

        private static void Log(string message)
        {
            try
            {
                System.IO.File.AppendAllText(
                    System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "ELanguageWPF.log"),
                    DateTime.Now.ToString("HH:mm:ss.fff") + " " + message + Environment.NewLine);
            }
            catch { }
        }

        private static int CmdInit(string[] p)
        {
            if (s_cb != null) return 1;

            long ptr = long.Parse(p[1]);
            if (p.Length > 2) int.TryParse(p[2], out s_awareness);
            s_cb = (EventCallback)Marshal.GetDelegateForFunctionPointer(
                new IntPtr(ptr), typeof(EventCallback));

            var t = new Thread(UiThread) { IsBackground = true, Name = "ELWP.UI" };
            t.SetApartmentState(ApartmentState.STA);
            t.Start();

            s_ready.Wait(5000);
            return s_ui != null ? 1 : 0;
        }

        private static void UiThread()
        {
            try
            {
                IntPtr ctx = s_awareness >= 2 ? new IntPtr(-4) : (s_awareness == 1 ? new IntPtr(-2) : new IntPtr(-1));
                SetThreadDpiAwarenessContext(ctx);
            }
            catch { }
            try
            {
                s_ui = Dispatcher.CurrentDispatcher;
                s_ready.Set();
                Dispatcher.Run();
            }
            catch (Exception ex)
            {
                Log("ui-thread: " + ex);
            }
        }

        // ------------------------------------------------------------------
        // 创建

        private static int CmdCreate(string[] p)
        {
            if (s_ui == null) return 0;

            int kind = int.Parse(p[1]);
            int parent = int.Parse(p[2]);
            int x = int.Parse(p[3]), y = int.Parse(p[4]);
            int w = int.Parse(p[5]), h = int.Parse(p[6]);
            string title = DecodeText(p[7]);
            string text = DecodeText(p[8]);
            int bg = int.Parse(p[9]);
            int fg = int.Parse(p[10]);
            int border = int.Parse(p[11]);
            int radius = int.Parse(p[12]);
            bool enabled = int.Parse(p[13]) != 0;
            bool borderless = int.Parse(p[14]) != 0;
            int padding = int.Parse(p[15]);
            int fontSize = int.Parse(p[16]);
            int parentBg = p.Length > 17 ? int.Parse(p[17]) : 0x00F0F0F0;

            int handle = 0;
            s_ui.Invoke(new Action(delegate
            {
                handle = CreateCore(kind, new IntPtr(parent), x, y, w, h,
                    title, text, bg, fg, border, radius, enabled, borderless, padding, fontSize, parentBg);
            }));
            return handle;
        }

        private static int CreateCore(int kind, IntPtr parent, int x, int y, int w, int h,
            string title, string text, int bg, int fg, int borderColor, int radius,
            bool enabled, bool borderless, int padding, int fontSize, int parentBg)
        {
            var source = new HwndSource(new HwndSourceParameters("ELanguageWPF")
            {
                WindowStyle = WS_POPUP,
                PositionX = x,
                PositionY = y,
                Width = w,
                Height = h
            });

            var unit = new Unit { Kind = kind, Source = source };

            Brush bgBrush = ToBrush(bg);
            Brush fgBrush = ToBrush(fg);
            Brush borderBrush = ToBrush(borderColor);

            if (kind == 0)
            {
                var grid = new Grid();
                grid.RowDefinitions.Add(new RowDefinition { Height = new GridLength(36) });
                grid.RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });

                var titleBar = new Border
                {
                    Background = Shade(bg, 0.04),
                    CornerRadius = new CornerRadius(radius, radius, 0, 0),
                    Visibility = borderless ? Visibility.Collapsed : Visibility.Visible
                };
                var titleText = new TextBlock
                {
                    Text = title,
                    Foreground = fgBrush,
                    FontSize = 14,
                    VerticalAlignment = VerticalAlignment.Center,
                    Margin = new Thickness(12, 0, 0, 0),
                    TextTrimming = TextTrimming.CharacterEllipsis
                };
                titleBar.Child = titleText;
                Grid.SetRow(titleBar, 0);
                grid.Children.Add(titleBar);

                var content = new Border { Background = Brushes.Transparent };
                Grid.SetRow(content, 1);
                grid.Children.Add(content);

                unit.Root = new Border
                {
                    Background = bgBrush,
                    BorderBrush = borderBrush,
                    BorderThickness = new Thickness(1),
                    CornerRadius = new CornerRadius(radius),
                    UseLayoutRounding = true,
                    SnapsToDevicePixels = true,
                    Child = grid
                };
                unit.TitleBar = titleBar;
                unit.TitleText = titleText;
            }
            else if (kind == 1)
            {
                var panel = new Border
                {
                    Background = bgBrush,
                    BorderBrush = borderBrush,
                    BorderThickness = new Thickness(1),
                    CornerRadius = new CornerRadius(radius),
                    Padding = new Thickness(padding)
                };
                panel.MouseLeftButtonDown += delegate
                {
                    RaiseEvent(unit, 0, 0);
                };
                unit.Root = panel;
            }
            else
            {
                var label = new TextBlock
                {
                    Text = text,
                    Foreground = fgBrush,
                    FontSize = fontSize,
                    FontFamily = new FontFamily("Microsoft YaHei"),
                    HorizontalAlignment = HorizontalAlignment.Center,
                    VerticalAlignment = VerticalAlignment.Center,
                    IsHitTestVisible = false
                };
                var btn = new Border
                {
                    Background = bgBrush,
                    CornerRadius = new CornerRadius(radius),
                    UseLayoutRounding = true,
                    SnapsToDevicePixels = true,
                    Cursor = Cursors.Hand,
                    Child = label,
                    IsEnabled = enabled,
                    Focusable = true,
                    Opacity = enabled ? 1.0 : 0.55
                };
                btn.MouseEnter += delegate { unit.Hover = true; UpdateButtonBg(unit); };
                btn.MouseLeave += delegate { unit.Hover = false; unit.Pressed = false; UpdateButtonBg(unit); };
                btn.MouseLeftButtonDown += delegate
                {
                    if (!btn.IsEnabled) return;
                    unit.Pressed = true;
                    UpdateButtonBg(unit);
                    btn.CaptureMouse();
                    btn.Focus();
                };
                btn.MouseLeftButtonUp += delegate
                {
                    if (!unit.Pressed) return;
                    unit.Pressed = false;
                    btn.ReleaseMouseCapture();
                    UpdateButtonBg(unit);
                    RaiseEvent(unit, 0, 0);
                };
                btn.GotFocus += delegate { unit.Focused = true; UpdateButtonBg(unit); };
                btn.LostFocus += delegate { unit.Focused = false; UpdateButtonBg(unit); };
                btn.KeyDown += delegate(object s, System.Windows.Input.KeyEventArgs e)
                {
                    if (e.Key == Key.Enter || e.Key == Key.Space)
                    {
                        RaiseEvent(unit, 0, 0);
                        e.Handled = true;
                    }
                };
                unit.Root = btn;
                unit.BgColor = bg;
                unit.Label = label;
            }

            var host = new Grid { Background = ToBrush(parentBg) };
            host.Children.Add(unit.Root);
            source.RootVisual = host;
            unit.Host = host;

            int handle = source.Handle.ToInt32();
            unit.Handle = handle;
            s_units[handle] = unit;
            return handle;
        }

        // ------------------------------------------------------------------
        // 属性

        private static int CmdSet(string[] p)
        {
            if (s_ui == null) return 0;

            int handle = int.Parse(p[1]);
            int prop = int.Parse(p[2]);
            int value = int.Parse(p[3]);
            string text = p.Length > 4 ? DecodeText(p[4]) : string.Empty;

            s_ui.Invoke(new Action(delegate
            {
                Unit unit;
                if (!s_units.TryGetValue(handle, out unit)) return;
                Apply(unit, prop, value, text);
            }));
            return 1;
        }

        private static void Apply(Unit unit, int prop, int value, string text)
        {
            switch (prop)
            {
                case 1: // 标题
                    if (unit.TitleText != null) unit.TitleText.Text = text;
                    break;
                case 2: // 背景色
                    unit.BgColor = value;
                    if (unit.Label != null) UpdateButtonBg(unit);
                    else if (unit.Root != null) unit.Root.Background = ToBrush(value);
                    break;
                case 3: // 前景色
                    if (unit.TitleText != null) unit.TitleText.Foreground = ToBrush(value);
                    if (unit.Label != null) unit.Label.Foreground = ToBrush(value);
                    break;
                case 4: // 圆角
                    if (unit.Root != null) unit.Root.CornerRadius = new CornerRadius(value);
                    if (unit.TitleBar != null)
                        unit.TitleBar.CornerRadius = new CornerRadius(value, value, 0, 0);
                    break;
                case 5: // 文本
                    if (unit.Label != null) unit.Label.Text = text;
                    break;
                case 6: // 启用
                    if (unit.Root != null) { unit.Root.IsEnabled = value != 0; unit.Root.Opacity = value != 0 ? 1.0 : 0.55; }
                    break;
                case 7: // 无边框
                    if (unit.TitleBar != null)
                        unit.TitleBar.Visibility = value != 0 ? Visibility.Collapsed : Visibility.Visible;
                    break;
                case 8: // 边框色
                    if (unit.Root != null) unit.Root.BorderBrush = ToBrush(value);
                    break;
                case 9: // 内边距
                    if (unit.Root != null) unit.Root.Padding = new Thickness(value);
                    break;
                case 10: // 字号
                    if (unit.Label != null) unit.Label.FontSize = value;
                    if (unit.TitleText != null) unit.TitleText.FontSize = value;
                    break;
            }
        }

        // ------------------------------------------------------------------
        // 尺寸与销毁

        private static int CmdResize(string[] p)
        {
            if (s_ui == null) return 0;

            int handle = int.Parse(p[1]);
            int w = int.Parse(p[2]);
            int h = int.Parse(p[3]);

            s_ui.Invoke(new Action(delegate
            {
                Unit unit;
                if (!s_units.TryGetValue(handle, out unit)) return;
                SetWindowPos(unit.Source.Handle, IntPtr.Zero, 0, 0, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
            }));
            return 1;
        }

        private static int CmdParentBg(string[] p)
        {
            if (s_ui == null) return 0;
            int handle = int.Parse(p[1]);
            int color = int.Parse(p[2]);
            s_ui.Invoke(new Action(delegate
            {
                Unit unit;
                if (!s_units.TryGetValue(handle, out unit)) return;
                if (unit.Host != null) unit.Host.Background = ToBrush(color);
            }));
            return 1;
        }

        private static int CmdDestroy(string[] p)
        {
            if (s_ui == null) return 0;

            int handle = int.Parse(p[1]);

            // 不能用 Invoke：此时父窗口正在销毁，WPF 线程可能在等原生线程，
            // 同步等待会死锁。异步清理，立即返回。
            s_ui.BeginInvoke(new Action(delegate
            {
                Unit unit;
                if (!s_units.TryGetValue(handle, out unit)) return;
                s_units.Remove(handle);
                try { unit.Source.Dispose(); } catch { }
            }));
            return 1;
        }

        // ------------------------------------------------------------------
        // 事件与工具

        private static void RaiseEvent(Unit unit, int eventId, int arg)
        {
            EventCallback cb = s_cb;
            if (cb == null) return;
            try { cb(unit.Kind, unit.Handle, eventId, arg, IntPtr.Zero); }
            catch { }
        }

        private static void UpdateButtonBg(Unit unit)
        {
            if (unit.Root == null || unit.Label == null) return;
            Color c = ToColor(unit.BgColor);
            double f = unit.Pressed ? 0.80 : (unit.Hover ? 0.92 : 1.0);
            if (unit.Focused && !unit.Pressed) f = Math.Min(1.0, f + 0.07);
            unit.Root.Background = new SolidColorBrush(Color.FromRgb(
                (byte)(c.R * f), (byte)(c.G * f), (byte)(c.B * f)));
        }

        private sealed class Unit
        {
            public int Kind;
            public int BgColor;
            public bool Hover;
            public bool Pressed;
            public bool Focused;
            public int Handle;
            public HwndSource Source;
            public Border Root;
            public Grid Host;
            public Border TitleBar;
            public TextBlock TitleText;
            public TextBlock Label;
        }

        private static string DecodeText(string b64)
        {
            if (string.IsNullOrEmpty(b64) || b64 == "-") return string.Empty;
            try { return Encoding.UTF8.GetString(Convert.FromBase64String(b64)); }
            catch { return string.Empty; }
        }

        private static Color ToColor(int colorref)
        {
            return Color.FromRgb(
                (byte)(colorref & 0xFF),
                (byte)((colorref >> 8) & 0xFF),
                (byte)((colorref >> 16) & 0xFF));
        }

        private static Brush ToBrush(int colorref)
        {
            return new SolidColorBrush(ToColor(colorref));
        }

        private static Brush Shade(int colorref, double amount)
        {
            Color c = ToColor(colorref);
            byte r = (byte)Math.Max(0, c.R - 255 * amount);
            byte g = (byte)Math.Max(0, c.G - 255 * amount);
            byte b = (byte)Math.Max(0, c.B - 255 * amount);
            return new SolidColorBrush(Color.FromRgb(r, g, b));
        }
    }
}