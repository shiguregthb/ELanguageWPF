using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Threading;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.Wpf;

namespace ELanguageWPF
{
    // E04 WebView2：F12、Network 抓包、Fetch 拦截/改包/重定向、圆角裁剪。
    internal static class Web
    {
        [StructLayout(LayoutKind.Sequential)]
        private struct WRECT { public int Left, Top, Right, Bottom; }

        [DllImport("gdi32.dll")]
        private static extern IntPtr CreateRoundRectRgn(int left, int top, int right, int bottom, int w, int h);
        [DllImport("user32.dll")]
        private static extern bool SetWindowRgn(IntPtr hwnd, IntPtr region, bool redraw);
        [DllImport("user32.dll")]
        private static extern bool GetClientRect(IntPtr hwnd, out WRECT rect);
        [DllImport("user32.dll")]
        private static extern uint GetDpiForWindow(IntPtr hwnd);
        [DllImport("gdi32.dll")]
        private static extern bool DeleteObject(IntPtr obj);

        internal static FrameworkElement Build(Ui.Comp c)
        {
            Border root = new Border();
            root.Background = new SolidColorBrush(Color.FromRgb(255, 255, 255));
            root.ClipToBounds = true;

            WebView2 view = new WebView2();
            root.Child = view;
            c.WebView = view;
            c.WebLog = new List<string>();
            c.WebReceivers = new List<object>();
            c.WebFilter = Text.FromBytes(c.Prop.WebFilter);
            c.WebRedirect = Text.FromBytes(c.Prop.WebRedirect);
            c.WebIntercept = c.Prop.WebIntercept != 0;
            c.WebInitStarted = false;
            c.WebInitSeen = false;
            c.WebUrlPending = null;
            c.WebRgnW = c.WebRgnH = c.WebRgnR = -1;

            // 创建参数必须在控件加载前给定，否则 WPF 控件内部会用自己的默认值。
            CoreWebView2CreationProperties props = new CoreWebView2CreationProperties();
            string userData = Text.FromBytes(c.Prop.WebUserData);
            if (!string.IsNullOrEmpty(userData))
                props.UserDataFolder = userData;
            view.CreationProperties = props;

            view.CoreWebView2InitializationCompleted += delegate(object s, CoreWebView2InitializationCompletedEventArgs e)
            {
                c.WebInitSeen = true;
                if (!e.IsSuccess)
                {
                    string detail = Describe(e.InitializationException);
                    Bridge.Log("web init failed: " + detail);
                    Raise(c, Const.EV_WEB_ERROR, detail);
                    ShowError(root, detail);
                    return;
                }
                Bridge.Log("web ready id=" + c.Id);
                Init(c);
            };

            // 控件在设置 Source 时会自己初始化；只有「没有网址、控件又没人触发」时才
            // 主动 Ensure 一次。重复 Ensure（尤其失败的场景）会抛 NullReferenceException。
            Action startEnsure = delegate
            {
                if (c.WebInitStarted)
                    return;
                c.WebInitStarted = true;
                view.Dispatcher.BeginInvoke(new Action(delegate
                {
                    if (c.WebInitSeen || c.WebView == null)
                        return;
                    try
                    {
                        Bridge.Log("web ensure id=" + c.Id);
                        view.EnsureCoreWebView2Async(null);
                    }
                    catch (Exception ex)
                    {
                        string detail = Describe(ex);
                        Bridge.Log("web ensure: " + ex);
                        Raise(c, Const.EV_WEB_ERROR, detail);
                        ShowError(root, detail);
                    }
                }), DispatcherPriority.Background);
            };
            view.Loaded += delegate
            {
                ApplyRadius(c);
                Window win = Window.GetWindow(view);
                if (win == null)
                {
                    startEnsure();
                    return;
                }
                if (win.IsLoaded && win.IsVisible)
                    startEnsure();
                else
                    win.ContentRendered += delegate { startEnsure(); };
            };
            root.LayoutUpdated += delegate { ApplyRadius(c); };
            return root;
        }

        // WebView2 是原生子窗口（HwndHost），WPF 的 Clip/圆角管不到它；
        // 只能给它的宿主 HWND 设置窗口区域来裁出圆角。
        internal static void ApplyRadius(Ui.Comp c)
        {
            if (c == null || c.WebView == null)
                return;
            try
            {
                ApplyRadiusCore(c);
            }
            catch { }
        }

        private static void ApplyRadiusCore(Ui.Comp c)
        {
            IntPtr host = HostHandle(c.WebView);
            if (host == IntPtr.Zero)
                return;

            WRECT rc;
            if (!GetClientRect(host, out rc))
                return;
            int w = rc.Right - rc.Left;
            int h = rc.Bottom - rc.Top;
            if (w <= 0 || h <= 0)
                return;

            uint dpi = 96;
            try { dpi = GetDpiForWindow(host); } catch { }
            double scale = dpi > 0 ? dpi / 96.0 : 1.0;
            int radius = (int)Math.Round(Math.Max(0, c.Prop.WebRadius) * scale);
            int limit = Math.Min(w, h) / 2;
            if (radius > limit)
                radius = limit;

            if (c.WebRgnW == w && c.WebRgnH == h && c.WebRgnR == radius)
                return;
            c.WebRgnW = w;
            c.WebRgnH = h;
            c.WebRgnR = radius;

            if (radius <= 0)
            {
                SetWindowRgn(host, IntPtr.Zero, true);
                return;
            }
            IntPtr rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, radius * 2, radius * 2);
            if (rgn == IntPtr.Zero)
                return;
            if (!SetWindowRgn(host, rgn, true))
                DeleteObject(rgn);   // 失败时系统没接管这个区域，必须自己释放
        }

        // HwndHost 的句柄：WPF 的 IWin32Window 显式实现最稳，取不到再反射 protected Handle。
        private static IntPtr HostHandle(WebView2 view)
        {
            try { return ((IWin32Window)view).Handle; }
            catch { }
            try
            {
                System.Reflection.PropertyInfo pi = typeof(HwndHost).GetProperty("Handle",
                    System.Reflection.BindingFlags.Instance | System.Reflection.BindingFlags.NonPublic);
                if (pi != null)
                    return (IntPtr)pi.GetValue(view, null);
            }
            catch { }
            return IntPtr.Zero;
        }

        private static void ShowError(Border root, string detail)
        {
            try
            {
                if (root == null)
                    return;
                Border box = new Border();
                box.Background = new SolidColorBrush(Color.FromRgb(255, 255, 255));
                box.Padding = new Thickness(12);
                TextBlock text = new TextBlock();
                text.TextWrapping = TextWrapping.Wrap;
                text.FontSize = 12;
                text.Foreground = new SolidColorBrush(Color.FromRgb(140, 30, 30));
                text.Text = "网页初始化失败：" + detail;
                box.Child = text;
                root.Child = box;
            }
            catch { }
        }

        private static string Describe(Exception ex)
        {
            if (ex == null)
                return "WebView2 初始化失败";
            string text = ex.Message;
            try
            {
                int hr = Marshal.GetHRForException(ex);
                if (hr != 0)
                    text += " (0x" + ((uint)hr).ToString("X8") + ")";
            }
            catch { }
            return text;
        }

        internal static void Command(Ui.Comp c, int id, int value, string text)
        {
            CoreWebView2 core = Core(c);
            switch (id)
            {
                case 1000: Navigate(c, text); break;
                case 1001: if (core != null && core.CanGoBack) core.GoBack(); break;
                case 1002: if (core != null && core.CanGoForward) core.GoForward(); break;
                case 1003: if (core != null) core.Reload(); break;
                case 1004: if (core != null) core.Stop(); break;
                case 1005: if (core != null) core.OpenDevToolsWindow(); break;
                case 1006: Execute(c, text); break;
                case 1010: Continue(c, text); break;
                case 1011: Redirect(c, text); break;
                case 1012: Fulfill(c, text); break;
                case 1013: Export(c, text); break;
                case 1014: if (c.WebLog != null) c.WebLog.Clear(); break;
                case 1015: c.WebFilter = text; c.Prop.WebFilter = ToBytes(text); Apply(c); break;
                case 1017: SetRedirect(c, text); break;
            }
        }

        // 运行期增删改重定向规则：原生侧把整段规则文本发过来，这里保存并立即生效。
        internal static void SetRedirect(Ui.Comp c, string rules)
        {
            c.WebRedirect = rules ?? "";
            c.Prop.WebRedirect = ToBytes(c.WebRedirect, 2048);
            FetchMode(c);
        }

        internal static void Navigate(Ui.Comp c, string url)
        {
            if (string.IsNullOrEmpty(url)) return;
            try
            {
                CoreWebView2 core = Core(c);
                if (core != null) core.Navigate(url);
                else if (c.WebView != null)
                {
                    // 设置 Source 会触发 WPF 控件自己的初始化，不要再额外 Ensure。
                    c.WebUrlPending = url;
                    c.WebInitStarted = true;
                    c.WebView.Source = new Uri(url);
                }
            }
            catch (Exception ex) { Raise(c, Const.EV_WEB_ERROR, ex.Message); }
        }

        internal static void Apply(Ui.Comp c)
        {
            c.WebFilter = Text.FromBytes(c.Prop.WebFilter);
            c.WebRedirect = Text.FromBytes(c.Prop.WebRedirect);
            c.WebIntercept = c.Prop.WebIntercept != 0;
            CoreWebView2 core = Core(c);
            if (core == null) return;
            try
            {
                core.Settings.AreDevToolsEnabled = c.Prop.WebDevTools != 0;
                core.Settings.AreDefaultContextMenusEnabled = true;
                core.Settings.IsStatusBarEnabled = false;
            }
            catch { }
            FetchMode(c);
        }

        internal static void Inject(Ui.Comp c, string script)
        {
            CoreWebView2 core = Core(c);
            if (core == null || string.IsNullOrEmpty(script)) return;
            string text = ScriptText(script);
            if (string.IsNullOrEmpty(text)) return;
            try { core.AddScriptToExecuteOnDocumentCreatedAsync(text); } catch { }
        }

        internal static void Destroy(Ui.Comp c)
        {
            try { if (c.WebView != null) c.WebView.Dispose(); } catch { }
            c.WebView = null;
            c.WebReady = false;
            c.WebInitStarted = false;
            c.WebInitSeen = false;
            c.WebUrlPending = null;
            c.WebRgnW = c.WebRgnH = c.WebRgnR = -1;
        }

        private static void Init(Ui.Comp c)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return;
            c.WebReady = true;
            Apply(c);
            ApplyRadius(c);

            core.NavigationCompleted += delegate(object s, CoreWebView2NavigationCompletedEventArgs e)
            {
                string uri = "";
                try { uri = core.Source; } catch { }
                if (e.IsSuccess) Raise(c, Const.EV_WEB_NAV, uri);
                else Raise(c, Const.EV_WEB_ERROR, "导航失败: " + e.WebErrorStatus);
            };
            core.ProcessFailed += delegate(object s, CoreWebView2ProcessFailedEventArgs e)
            {
                Raise(c, Const.EV_WEB_ERROR, "WebView2 进程失败: " + e.ProcessFailedKind);
            };

            Call(c, "Network.enable", "{}");
            Subscribe(c, "Network.requestWillBeSent", OnRequest);
            Subscribe(c, "Network.responseReceived", OnResponse);
            Subscribe(c, "Fetch.requestPaused", OnPaused);
            FetchMode(c);

            string inject = Text.FromBytes(c.Prop.WebInject);
            if (!string.IsNullOrEmpty(inject))
                Inject(c, inject);

            string pending = c.WebUrlPending;
            if (!string.IsNullOrEmpty(pending))
            {
                string current = "";
                try { current = core.Source; } catch { }
                // 设置过 Source 时控件已经自己打开了这个地址，不要重复导航。
                if (!string.Equals(current, pending, StringComparison.OrdinalIgnoreCase))
                    core.Navigate(pending);
                c.WebUrlPending = null;
            }
            else
            {
                string startup = Text.FromBytes(c.Prop.WebUrl);
                if (!string.IsNullOrEmpty(startup))
                    Navigate(c, startup);
            }
        }

        private static void Subscribe(Ui.Comp c, string name, Action<Ui.Comp, string> handler)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return;
            try
            {
                CoreWebView2DevToolsProtocolEventReceiver r = core.GetDevToolsProtocolEventReceiver(name);
                r.DevToolsProtocolEventReceived += delegate(object s, CoreWebView2DevToolsProtocolEventReceivedEventArgs e)
                {
                    handler(c, e.ParameterObjectAsJson);
                };
                c.WebReceivers.Add(r);
            }
            catch { }
        }

        private static void FetchMode(Ui.Comp c)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return;
            bool need = c.WebIntercept || !string.IsNullOrEmpty(c.WebRedirect);
            try
            {
                if (need)
                    Call(c, "Fetch.enable", "{\"patterns\":[{\"urlPattern\":\"*\",\"requestStage\":\"Request\"}]}");
                else
                    Call(c, "Fetch.disable", "{}");
            }
            catch { }
        }

        private static void OnRequest(Ui.Comp c, string json)
        {
            if (c.Prop.WebCapture == 0 && !c.WebIntercept) return;
            string id = Json(json, "requestId");
            string url = Json(json, "url");
            string method = Json(json, "method");
            string line = "{\"type\":\"request\",\"id\":\"" + Esc(id) + "\",\"url\":\"" + Esc(url) +
                          "\",\"method\":\"" + Esc(method) + "\"}";
            AddLog(c, line);
            if (c.Prop.WebCapture != 0 && MatchFilter(c.WebFilter, url))
                Raise(c, Const.EV_WEB_REQ, line);
        }

        private static void OnResponse(Ui.Comp c, string json)
        {
            if (c.Prop.WebCapture == 0) return;
            string id = Json(json, "requestId");
            string url = Json(json, "url");
            string status = JsonNumber(json, "status");
            string line = "{\"type\":\"response\",\"id\":\"" + Esc(id) + "\",\"url\":\"" + Esc(url) +
                          "\",\"status\":" + (string.IsNullOrEmpty(status) ? "0" : status) + "}";
            AddLog(c, line);
            if (MatchFilter(c.WebFilter, url))
                Raise(c, Const.EV_WEB_RESP, line);
        }

        private static void OnPaused(Ui.Comp c, string json)
        {
            string id = Json(json, "requestId");
            string url = Json(json, "url");
            string method = Json(json, "method");
            if (string.IsNullOrEmpty(id)) return;

            string line = "{\"type\":\"intercept\",\"id\":\"" + Esc(id) + "\",\"url\":\"" + Esc(url) +
                          "\",\"method\":\"" + Esc(method) + "\"}";
            AddLog(c, line);

            string target = RedirectFor(c.WebRedirect, url);
            if (!string.IsNullOrEmpty(target))
            {
                // 规则目标写 @本地文件 时直接用文件回包，不走网络。
                if (FilePathOf(target) != null)
                    FulfillFromFile(c, id, target);
                else
                    ContinueWithUrl(c, id, target);
                return;
            }
            if (!c.WebIntercept)
            {
                Continue(c, id);
                return;
            }
            if (MatchFilter(c.WebFilter, url))
                Raise(c, Const.EV_WEB_REQ, line);
        }

        private static void Continue(Ui.Comp c, string id)
        {
            if (string.IsNullOrEmpty(id)) return;
            Call(c, "Fetch.continueRequest", "{\"requestId\":\"" + Esc(id) + "\"}");
        }

        private static void ContinueWithUrl(Ui.Comp c, string id, string url)
        {
            if (string.IsNullOrEmpty(id) || string.IsNullOrEmpty(url)) return;
            Call(c, "Fetch.continueRequest",
                 "{\"requestId\":\"" + Esc(id) + "\",\"url\":\"" + Esc(url) + "\"}");
        }

        private static void Redirect(Ui.Comp c, string payload)
        {
            string[] lines = (payload ?? "").Replace("\r", "").Split('\n');
            if (lines.Length < 2) return;
            ContinueWithUrl(c, lines[0].Trim(), lines[1].Trim());
        }

        // 规则目标为 @文件：200 + 自动 Content-Type；额外带 CORS 头，fetch/XHR 跨域替换也能用。
        private static void FulfillFromFile(Ui.Comp c, string id, string spec)
        {
            Fulfill(c, id + "\n200\nAccess-Control-Allow-Origin: *\n" + spec);
        }

        private static void Fulfill(Ui.Comp c, string payload)
        {
            string[] lines = (payload ?? "").Replace("\r", "").Split(new char[] { '\n' }, 4);
            if (lines.Length < 4) return;
            string id = lines[0].Trim();
            int status = 200;
            int.TryParse(lines[1].Trim(), out status);
            string headerText = lines[2];
            string bodyText = lines[3];
            // 响应体允许 "@本地文件"：整段替换 JS/CSS/图片等资源，二进制安全，
            // 不再受 512 字节命令文本限制。
            byte[] bytes = ReadBody(bodyText);
            string headers = HeadersJson(headerText, bodyText);
            string body = Convert.ToBase64String(bytes);
            string json = "{\"requestId\":\"" + Esc(id) + "\",\"responseCode\":" + status +
                          ",\"responseHeaders\":" + headers + ",\"body\":\"" + body + "\"}";
            Call(c, "Fetch.fulfillRequest", json);
        }

        // "@路径" 形式返回路径，否则返回 null。
        private static string FilePathOf(string text)
        {
            if (string.IsNullOrEmpty(text) || text.Length < 2 || text[0] != '@')
                return null;
            string path = text.Substring(1).Trim();
            return path.Length == 0 ? null : path;
        }

        private static byte[] ReadBody(string text)
        {
            string path = FilePathOf(text);
            if (path != null)
            {
                try { return File.ReadAllBytes(path); }
                catch (Exception ex) { Bridge.Log("web fulfill file: " + ex.Message); }
            }
            return Encoding.UTF8.GetBytes(text ?? "");
        }

        // "@文件" 形式的脚本（执行脚本/注入脚本）按 UTF-8 读取；否则按原样使用。
        private static string ScriptText(string script)
        {
            string path = FilePathOf(script);
            if (path == null)
                return script;
            try { return File.ReadAllText(path, Encoding.UTF8); }
            catch (Exception ex)
            {
                Bridge.Log("web script file: " + ex.Message);
                return null;
            }
        }

        private static string ContentTypeFor(string path)
        {
            string ext = "";
            try { ext = Path.GetExtension(path ?? "").ToLowerInvariant(); } catch { }
            switch (ext)
            {
                case ".js": case ".mjs": return "text/javascript; charset=utf-8";
                case ".css": return "text/css; charset=utf-8";
                case ".html": case ".htm": return "text/html; charset=utf-8";
                case ".json": return "application/json; charset=utf-8";
                case ".xml": return "text/xml; charset=utf-8";
                case ".svg": return "image/svg+xml";
                case ".png": return "image/png";
                case ".jpg": case ".jpeg": return "image/jpeg";
                case ".gif": return "image/gif";
                case ".webp": return "image/webp";
                case ".bmp": return "image/bmp";
                case ".ico": return "image/x-icon";
                case ".woff": return "font/woff";
                case ".woff2": return "font/woff2";
                case ".ttf": return "font/ttf";
                case ".otf": return "font/otf";
                case ".wasm": return "application/wasm";
                case ".mp4": return "video/mp4";
                case ".webm": return "video/webm";
                case ".mp3": return "audio/mpeg";
                case ".ogg": return "audio/ogg";
                case ".wav": return "audio/wav";
                case ".txt": return "text/plain; charset=utf-8";
            }
            return "application/octet-stream";
        }

        private static void Export(Ui.Comp c, string path)
        {
            if (string.IsNullOrEmpty(path) || c.WebLog == null) return;
            try
            {
                string dir = Path.GetDirectoryName(path);
                if (!string.IsNullOrEmpty(dir) && !Directory.Exists(dir))
                    Directory.CreateDirectory(dir);
                File.WriteAllLines(path, c.WebLog, Encoding.UTF8);
            }
            catch (Exception ex) { Raise(c, Const.EV_WEB_ERROR, "导出抓包失败: " + ex.Message); }
        }

        private static void Execute(Ui.Comp c, string script)
        {
            CoreWebView2 core = Core(c);
            if (core == null || string.IsNullOrEmpty(script)) return;
            string text = ScriptText(script);
            if (string.IsNullOrEmpty(text)) return;
            try { core.ExecuteScriptAsync(text); } catch { }
        }

        private static void AddLog(Ui.Comp c, string line)
        {
            if (c.WebLog == null) return;
            c.WebLog.Add(line);
            if (c.WebLog.Count > 2000)
                c.WebLog.RemoveRange(0, 1000);
        }

        private static void Call(Ui.Comp c, string method, string args)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return;
            try { core.CallDevToolsProtocolMethodAsync(method, args); } catch { }
        }

        private static CoreWebView2 Core(Ui.Comp c)
        {
            try { return c.WebView != null ? c.WebView.CoreWebView2 : null; }
            catch { return null; }
        }

        private static string HeadersJson(string text, string bodyText)
        {
            StringBuilder sb = new StringBuilder("[");
            bool first = true;
            bool hasType = false;
            foreach (string raw in (text ?? "").Replace("\r", "").Split('\n'))
            {
                string line = raw.Trim();
                if (line.Length == 0) continue;
                int colon = line.IndexOf(':');
                string name = colon > 0 ? line.Substring(0, colon).Trim() : line;
                string value = colon > 0 ? line.Substring(colon + 1).Trim() : "";
                if (string.Equals(name, "Content-Type", StringComparison.OrdinalIgnoreCase))
                    hasType = true;
                if (!first) sb.Append(',');
                first = false;
                sb.Append("{\"name\":\"").Append(Esc(name)).Append("\",\"value\":\"").Append(Esc(value)).Append("\"}");
            }
            // 用文件替换资源时没写 Content-Type，就按扩展名自动补一个，避免浏览器按文本渲染图片/字体。
            string file = FilePathOf(bodyText);
            if (!hasType && file != null)
            {
                if (!first) sb.Append(',');
                sb.Append("{\"name\":\"Content-Type\",\"value\":\"").Append(Esc(ContentTypeFor(file))).Append("\"}");
            }
            return sb.Append(']').ToString();
        }

        private static bool MatchFilter(string filter, string url)
        {
            if (string.IsNullOrEmpty(filter) || filter.Trim() == "*") return true;
            foreach (string raw in filter.Replace("\r", "").Split(new char[] { ';', '\n' }))
            {
                string p = raw.Trim();
                if (p.Length == 0) continue;
                if (p == "*") return true;
                string rx = "^" + Regex.Escape(p).Replace("\\*", ".*") + "$";
                try { if (Regex.IsMatch(url ?? "", rx, RegexOptions.IgnoreCase)) return true; }
                catch { }
            }
            return false;
        }

        private static string RedirectFor(string rules, string url)
        {
            if (string.IsNullOrEmpty(rules) || string.IsNullOrEmpty(url)) return null;
            foreach (string raw in rules.Replace("\r", "").Split('\n'))
            {
                string line = raw.Trim();
                if (line.Length == 0) continue;
                int bar = line.IndexOf('|');
                if (bar <= 0) continue;
                string from = line.Substring(0, bar).Trim();
                string to = line.Substring(bar + 1).Trim();
                if (MatchFilter(from, url)) return to;
            }
            return null;
        }

        private static string Json(string json, string key)
        {
            if (string.IsNullOrEmpty(json)) return "";
            Match m = Regex.Match(json, "\"" + Regex.Escape(key) + "\"\\s*:\\s*\"((?:\\\\.|[^\"])*)\"");
            return m.Success ? Regex.Unescape(m.Groups[1].Value) : "";
        }

        private static string JsonNumber(string json, string key)
        {
            if (string.IsNullOrEmpty(json)) return "";
            Match m = Regex.Match(json, "\"" + Regex.Escape(key) + "\"\\s*:\\s*([0-9]+)");
            return m.Success ? m.Groups[1].Value : "";
        }

        private static string Esc(string s)
        {
            return (s ?? "").Replace("\\", "\\\\").Replace("\"", "\\\"").Replace("\r", "").Replace("\n", "\\n");
        }

        private static byte[] ToBytes(string s)
        {
            return ToBytes(s, 1024);
        }

        private static byte[] ToBytes(string s, int size)
        {
            byte[] b = new byte[size];
            byte[] src = Encoding.UTF8.GetBytes(s ?? "");
            Array.Copy(src, b, Math.Min(src.Length, b.Length - 1));
            return b;
        }

        private static void Raise(Ui.Comp c, int ev, string text)
        {
            Bridge.Raise(c.Id, ev, 0, text);
        }
    }
}
