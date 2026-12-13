using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Diagnostics;
using System.Globalization;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows;
using Microsoft.Win32;
using System.Windows.Controls;
using System.Windows.Forms.Integration;
using System.Windows.Media;
using System.Windows.Threading;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.Wpf;

namespace ELanguageWPF
{
    // E08 独立的 Flash 浏览器：不改 WPF网页。
    // 默认 Ruffle（WebView2，自绘播放器/网页 polyfill）；可切 IE/Flash ActiveX。
    // 直接承载 Flash Player ActiveX，绕过 IE 对 Flash 的禁用/点击激活。
    internal sealed class FlashAx : System.Windows.Forms.AxHost
    {
        internal FlashAx() : base("D27CDB6E-AE6D-11CF-96B8-444553540000") { }

        internal void LoadMovie(string url, string vars, bool loop, int bgColor,
                                bool autoplay, int scale, bool muted, bool allowFullscreen, bool allowMenu)
        {
            try
            {
                CreateControl();
                object ocx = GetOcx();
                if (ocx == null) return;
                Set(ocx, "Movie", url);
                if (!string.IsNullOrEmpty(vars)) Set(ocx, "FlashVars", vars);
                Set(ocx, "Loop", loop);
                Set(ocx, "BGColor", bgColor);
                Set(ocx, "Quality", 1);
                Set(ocx, "WMode", "opaque");
                Set(ocx, "Menu", allowMenu);
                Set(ocx, "Scale", ScaleName(scale));
                Set(ocx, "Muted", muted);
                Set(ocx, "AllowFullScreen", allowFullscreen);
                if (autoplay) Invoke(ocx, "Play");
                else { Invoke(ocx, "StopPlay"); Invoke(ocx, "Rewind"); }
            }
            catch (Exception ex)
            {
                Bridge.Log("flash ax load: " + ex.Message);
            }
        }

        private static string ScaleName(int scale)
        {
            switch (scale)
            {
                case 1: return "NoBorder";
                case 2: return "ExactFit";
                case 3: return "NoScale";
                default: return "ShowAll";
            }
        }

        internal void Play()
        {
            object ocx = GetOcx();
            if (ocx != null) Invoke(ocx, "Play");
        }

        internal void Pause()
        {
            object ocx = GetOcx();
            if (ocx != null) Invoke(ocx, "StopPlay");
        }

        internal void Stop()
        {
            object ocx = GetOcx();
            if (ocx == null) return;
            Invoke(ocx, "StopPlay");
            Invoke(ocx, "Rewind");
        }

        internal void Fullscreen()
        {
            object ocx = GetOcx();
            if (ocx != null) Set(ocx, "FullScreen", true);
        }

        internal void SetPlaying(bool play)
        {
            object ocx = GetOcx();
            if (ocx == null) return;
            Set(ocx, "Playing", play);
            if (play) Invoke(ocx, "Play");
            else Invoke(ocx, "StopPlay");
        }

        internal void GotoFrame(int frame)
        {
            object ocx = GetOcx();
            if (ocx == null || frame < 0) return;
            Invoke(ocx, "GotoFrame", frame);
        }

        internal void SetProp(string name, object value)
        {
            object ocx = GetOcx();
            if (ocx != null) Set(ocx, name, value);
        }

        private static void Set(object ocx, string name, object value)
        {
            try
            {
                ocx.GetType().InvokeMember(name, BindingFlags.SetProperty, null, ocx, new object[] { value });
            }
            catch (Exception ex)
            {
                Bridge.Log("flash ax set " + name + ": " + ex.Message);
            }
        }

        private static void Invoke(object ocx, string name, params object[] args)
        {
            try
            {
                ocx.GetType().InvokeMember(name, BindingFlags.InvokeMethod, null, ocx, args);
            }
            catch (Exception ex)
            {
                Bridge.Log("flash ax invoke " + name + ": " + ex.Message);
            }
        }
    }

    internal static class Flash
    {
        [DllImport("user32.dll")]
        private static extern uint GetDpiForSystem();

        private sealed class Store
        {
            internal readonly object Sync = new object();
            internal readonly Dictionary<string, byte[]> Read = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
            internal readonly Dictionary<string, byte[]> Replace = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
        }

        private static readonly Dictionary<string, string> s_dirs = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        private static readonly ConcurrentDictionary<int, Store> s_stores = new ConcurrentDictionary<int, Store>();

        private static Store GetStore(int id)
        {
            return s_stores.GetOrAdd(id, delegate { return new Store(); });
        }

        internal static FrameworkElement Build(Ui.Comp c)
        {
            Border root = new Border();
            root.ClipToBounds = true;
            root.Background = new SolidColorBrush(ColorOf((uint)c.Prop.Bg));
            c.FlashRoot = root;

            c.FlashReplace = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
            c.FlashReadCache = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
            s_stores[c.Id] = new Store();
            c.FlashRedirectRules = new List<KeyValuePair<string, string>>();
            SetRedirect(c, Text.FromBytes(c.Prop.FlashRedirect));
            Init(c, root);
            return root;
        }

        // 只重建播放器本身，保留组件 Element 和资源缓存；供 创建/销毁 命令复用。
        internal static void Init(Ui.Comp c, Border root)
        {
            if (root == null) return;
            root.Child = null;
            c.FlashLoadRaised = false;
            c.FlashPendingUrl = null;
            c.FlashInitStarted = false;
            c.FlashInitSeen = false;
            c.FlashIsIe = false;

            string ruffleDir = ResolveRuffleDir(c);
            bool hasRuffle = ruffleDir != null;
            int engine = c.Prop.FlashEngine;
            // WPF_Flash 是纯 ActiveX 组件，不使用 Ruffle/WebView2。
            bool pure = c.Kind == Const.K_FLASH_PLAYER;
            bool useIe = pure || engine == 2 || (engine == 0 && !hasRuffle);
            if (!pure && engine == 1 && !hasRuffle)
            {
                ShowError(root, "未找到 Ruffle 运行时，请把 ruffle 目录放到 Core.dll 同目录（ruffle.js + wasm）。");
                return;
            }

            c.FlashIsIe = useIe;
            if (useIe)
                BuildIe(c, root);
            else
                BuildRuffle(c, root, ruffleDir);

            ApplySkin(c);
            string url = Text.FromBytes(c.Prop.FlashUrl);
            if (!string.IsNullOrEmpty(url))
                c.FlashPendingUrl = url;
        }

        internal static void ApplySkin(Ui.Comp c)
        {
            if (c.FlashRoot == null) return;
            c.FlashRoot.Background = new SolidColorBrush(ColorOf((uint)c.Prop.Bg));
            c.FlashRoot.BorderBrush = new SolidColorBrush(ColorOf((uint)c.Prop.Border));
            c.FlashRoot.BorderThickness = new Thickness(1);
            c.FlashRoot.CornerRadius = new CornerRadius(Math.Max(0, c.Prop.Radius / (c.Prop.DpiScale != 0 ? Math.Max(1, c.Scale) : 1)));
            if (c.FlashIsIe) ApplyIeZoom(c);
        }

        // IE/WebBrowser 内部按 96 DPI 排版；高 DPI 下要用 CSS zoom 补偿，
        // 否则 200% 缩放的桌面上网页只有一半大小。
        private static void ApplyIeZoom(Ui.Comp c)
        {
            if (c.FlashIe == null) return;

            // IE 控件自身永远按 96 DPI 排版，和 WPF 是否跟随 DPI 无关；
            // 所以这里始终用有效 DPI 补偿，否则 200% 桌面上网页只有一半大。
            double zoom = c.Scale > 0 ? c.Scale : 1.0;
            if (zoom <= 1.01)
            {
                try
                {
                    uint dpi = GetDpiForSystem();
                    if (dpi > 0) zoom = dpi / 96.0;
                }
                catch { }
            }
            if (zoom < 0.5) zoom = 1.0;
            if (zoom > 4.0) zoom = 4.0;
            string z = zoom.ToString("0.###", CultureInfo.InvariantCulture);
            string js = "try{document.documentElement.style.zoom='" + z + "';" +
                        "document.body.style.zoom='" + z + "';}catch(e){}";
            try { c.FlashIe.InvokeScript("eval", new object[] { js }); } catch { }
        }

        internal static void Command(Ui.Comp c, int id, string text)
        {
            switch (id)
            {
                case 1500:
                    c.Prop.FlashUrl = ToBytes(text, 1024);
                    Load(c, text);
                    break;
                case 1501: Eval(c, "play"); break;
                case 1502: Eval(c, "pause"); break;
                case 1503: Eval(c, "stop"); break;
                case 1504: Reload(c); break;
                case 1505: Eval(c, "fullscreen"); break;
                case 1506: AddReplace(c, text); break;
                case 1507:
                    if (c.FlashReplace != null) c.FlashReplace.Clear();
                    if (c.FlashReadCache != null) c.FlashReadCache.Clear();
                    Store st = GetStore(c.Id);
                    lock (st.Sync) { st.Replace.Clear(); st.Read.Clear(); }
                    break;
                case 1508: LoadMemorySwf(c, text); break;
                case 1509: Shutdown(c); break;
                case 1510: if (c.FlashRoot != null) Init(c, c.FlashRoot); break;
            }
        }

        internal static void SetRedirect(Ui.Comp c, string rules)
        {
            c.FlashRedirectRules = new List<KeyValuePair<string, string>>();
            if (string.IsNullOrEmpty(rules)) return;
            foreach (string raw in rules.Replace("\r", "").Split('\n'))
            {
                string line = raw.Trim();
                if (line.Length == 0) continue;
                int sep = line.IndexOf('|');
                if (sep <= 0) continue;
                string from = line.Substring(0, sep).Trim();
                string to = line.Substring(sep + 1).Trim();
                if (from.Length == 0 || to.Length == 0) continue;
                c.FlashRedirectRules.Add(new KeyValuePair<string, string>(from, to));
            }
        }

        private static void LoadMemorySwf(Ui.Comp c, string payload)
        {
            string spec = (payload ?? "").Trim();
            if (spec.StartsWith("@")) spec = spec.Substring(1);

            // WPF_Flash：ActiveX 只能按路径加载，保留原生传入的临时文件，
            // 销毁时由 Flash.Destroy 删除；功能上仍是 E 字节集直接播放。
            if (c.FlashIsIe)
            {
                if (!EnsureAx(c)) return;
                try
                {
                    c.FlashAx.LoadMovie(spec, Text.FromBytes(c.Prop.FlashVars),
                                        c.Prop.FlashLoop != 0, (int)c.Prop.Bg,
                                        c.Prop.FlashAutoplay != 0, c.Prop.FlashScale,
                                        c.Prop.FlashMute != 0, c.Prop.FlashFullscreen != 0, c.Prop.FlashMenu != 0);
                    ApplyAxSettings(c);
                    c.FlashIeHtmlPath = spec;
                    RaiseLoad(c, spec);
                }
                catch (Exception ex) { RaiseError(c, "加载内存 SWF 失败：" + ex.Message); }
                return;
            }

            try
            {
                byte[] data = File.ReadAllBytes(spec);
                try { File.Delete(spec); } catch { }
                if (c.FlashReplace == null)
                    c.FlashReplace = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
                string url = "https://" + Host(c, "swf") + "/memory.swf";
                c.FlashReplace[url] = data;
                if (c.FlashReadCache != null) c.FlashReadCache[url] = data;
                Store st = GetStore(c.Id);
                lock (st.Sync) { st.Replace[url] = data; st.Read[url] = data; }
                Load(c, url);
            }
            catch (Exception ex)
            {
                RaiseError(c, "读取内存 SWF 失败：" + ex.Message);
            }
        }

        // 供 BinWork 读取当前组件缓存/替换规则里的内存字节。
        // 注意：BinWork 在桥接线程执行，而 E 正在 UI 线程等 BridgeWork，
        // 这里不能 Dispatcher.Invoke，否则死锁；Store 自带锁。
        internal static byte[] ReadResourceBytes(int compId, string url)
        {
            Store st;
            if (!s_stores.TryGetValue(compId, out st) || st == null) return null;
            lock (st.Sync)
            {
                byte[] data;
                if (st.Read.TryGetValue(url, out data)) return data;
                if (st.Replace.TryGetValue(url, out data)) return data;
                foreach (KeyValuePair<string, byte[]> r in st.Replace)
                {
                    if (Wildcard(r.Key, url)) return r.Value;
                }
            }
            try
            {
                if (File.Exists(url)) return File.ReadAllBytes(url);
                if (url.StartsWith("file:", StringComparison.OrdinalIgnoreCase))
                {
                    string local = new Uri(url).LocalPath;
                    if (File.Exists(local)) return File.ReadAllBytes(local);
                }
            }
            catch { }
            return null;
        }

        private static void AddReplace(Ui.Comp c, string payload)
        {
            if (c.FlashReplace == null) c.FlashReplace = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
            int nl = (payload ?? "").IndexOf('\n');
            if (nl <= 0) return;
            string url = payload.Substring(0, nl).Trim();
            string spec = payload.Substring(nl + 1).Trim();
            if (spec.StartsWith("@")) spec = spec.Substring(1);
            try
            {
                byte[] data = File.ReadAllBytes(spec);
                try { File.Delete(spec); } catch { }
                if (url.Length > 0)
                {
                    c.FlashReplace[url] = data;
                    if (c.FlashReadCache != null) c.FlashReadCache[url] = data;
                    Store st = GetStore(c.Id);
                    lock (st.Sync) { st.Replace[url] = data; st.Read[url] = data; }
                }
            }
            catch (Exception ex)
            {
                RaiseError(c, "读取替换内容失败：" + ex.Message);
            }
        }

        private static string MatchRedirect(Ui.Comp c, string url)
        {
            if (c.FlashRedirectRules == null) return null;
            foreach (KeyValuePair<string, string> r in c.FlashRedirectRules)
            {
                if (Wildcard(r.Key, url)) return r.Value;
            }
            return null;
        }

        private static byte[] MatchReplace(Ui.Comp c, string url)
        {
            if (c.FlashReplace == null) return null;
            byte[] exact;
            if (c.FlashReplace.TryGetValue(url, out exact)) return exact;
            foreach (KeyValuePair<string, byte[]> r in c.FlashReplace)
            {
                if (Wildcard(r.Key, url)) return r.Value;
            }
            return null;
        }

        private static bool Wildcard(string pattern, string text)
        {
            if (string.IsNullOrEmpty(pattern) || text == null) return false;
            string re = "^" + Regex.Escape(pattern).Replace("\\*", ".*").Replace("\\?", ".") + "$";
            try { return Regex.IsMatch(text, re, RegexOptions.IgnoreCase); }
            catch { return false; }
        }

        internal static void Reload(Ui.Comp c)
        {
            string url = Text.FromBytes(c.Prop.FlashUrl);
            if (!string.IsNullOrEmpty(url)) Load(c, url);
        }

        internal static void Load(Ui.Comp c, string url)
        {
            if (string.IsNullOrEmpty(url)) return;
            if (c.Kind == Const.K_FLASH_PLAYER && !LooksLikeSwf(url))
            {
                RaiseError(c, "纯 Flash 组件只接受 .swf 地址；网页请使用 WPF_Flash浏览器。");
                return;
            }
            c.FlashLoadRaised = false;
            if (c.FlashIsIe)
            {
                LoadIe(c, url);
                return;
            }
            CoreWebView2 core = Core(c);
            if (core == null)
            {
                c.FlashPendingUrl = url;
                return;
            }
            LoadRuffle(c, url);
        }

        // ---------------- WebView2 + Ruffle ----------------

        private static void BuildRuffle(Ui.Comp c, Border root, string ruffleDir)
        {
            WebView2 view = new WebView2();
            root.Child = view;
            c.FlashWeb = view;

            CoreWebView2CreationProperties props = new CoreWebView2CreationProperties();
            try
            {
                props.UserDataFolder = Path.Combine(
                    Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                    "ELanguageWPF", "FlashWebView2");
            }
            catch { }
            view.CreationProperties = props;

            view.CoreWebView2InitializationCompleted += delegate(object s, CoreWebView2InitializationCompletedEventArgs e)
            {
                c.FlashInitSeen = true;
                if (!e.IsSuccess)
                {
                    string detail = e.InitializationException != null ? e.InitializationException.Message : "WebView2 初始化失败";
                    RaiseError(c, detail);
                    ShowError(root, "Flash 浏览器初始化失败：" + detail);
                    return;
                }
                Hook(c, ruffleDir);
                string pending = c.FlashPendingUrl;
                c.FlashPendingUrl = null;
                if (!string.IsNullOrEmpty(pending))
                    LoadRuffle(c, pending);
                else
                {
                    string url = Text.FromBytes(c.Prop.FlashUrl);
                    if (!string.IsNullOrEmpty(url)) LoadRuffle(c, url);
                }
            };

            Action ensure = delegate
            {
                if (c.FlashInitStarted) return;
                c.FlashInitStarted = true;
                view.Dispatcher.BeginInvoke(new Action(delegate
                {
                    if (c.FlashInitSeen || c.FlashWeb == null) return;
                    try { view.EnsureCoreWebView2Async(null); }
                    catch (Exception ex) { RaiseError(c, ex.Message); }
                }), DispatcherPriority.Background);
            };
            view.Loaded += delegate
            {
                Window win = Window.GetWindow(view);
                if (win == null) { ensure(); return; }
                if (win.IsLoaded && win.IsVisible) ensure();
                else win.ContentRendered += delegate { ensure(); };
            };
        }

        private static CoreWebView2 Core(Ui.Comp c)
        {
            try { return c.FlashWeb != null ? c.FlashWeb.CoreWebView2 : null; }
            catch { return null; }
        }

        private static string Host(Ui.Comp c, string key)
        {
            return "elwp-" + key + "-" + c.Id + ".local";
        }

        private static void Hook(Ui.Comp c, string ruffleDir)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return;
            c.FlashRuffleDirResolved = ruffleDir;

            string rh = Host(c, "ruffle");
            string sh = Host(c, "swf");
            string th = Host(c, "site");
            s_dirs[rh] = ruffleDir;
            core.AddWebResourceRequestedFilter("https://" + rh + "/*", CoreWebView2WebResourceContext.All);
            core.AddWebResourceRequestedFilter("https://" + sh + "/*", CoreWebView2WebResourceContext.All);
            core.AddWebResourceRequestedFilter("https://" + th + "/*", CoreWebView2WebResourceContext.All);
            core.AddWebResourceRequestedFilter("http://*/*", CoreWebView2WebResourceContext.All);
            core.AddWebResourceRequestedFilter("https://*/*", CoreWebView2WebResourceContext.All);

            core.WebResourceRequested += delegate(object s, CoreWebView2WebResourceRequestedEventArgs e)
            {
                Serve(c, e);
            };
            core.WebResourceResponseReceived += delegate(object s, CoreWebView2WebResourceResponseReceivedEventArgs e)
            {
                try
                {
                    Capture(c, e.Request.Uri, e.Response);
                }
                catch { }
            };
            core.WebMessageReceived += delegate(object s, CoreWebView2WebMessageReceivedEventArgs e)
            {
                string msg = "";
                try { msg = e.TryGetWebMessageAsString(); } catch { }
                if (msg == null) return;
                if (msg.Contains("\"loaded\"")) RaiseLoad(c, Text.FromBytes(c.Prop.FlashUrl));
                else if (msg.Contains("\"error\"")) RaiseError(c, msg);
            };
            core.NavigationCompleted += delegate(object s, CoreWebView2NavigationCompletedEventArgs e)
            {
                if (!e.IsSuccess && !c.FlashLoadRaised)
                    RaiseError(c, "页面加载失败：" + e.WebErrorStatus);
            };
        }

        private static async void Capture(Ui.Comp c, string url, CoreWebView2WebResourceResponseView resp)
        {
            if (string.IsNullOrEmpty(url) || resp == null || c.FlashReadCache == null) return;
            try
            {
                using (Stream s = await resp.GetContentAsync())
                {
                    if (s == null) return;
                    using (MemoryStream ms = new MemoryStream())
                    {
                        await s.CopyToAsync(ms);
                        if (ms.Length <= 0 || ms.Length > 8 * 1024 * 1024) return;
                        Cache(c, url, ms.ToArray());
                    }
                }
            }
            catch { }
        }

        private static void Cache(Ui.Comp c, string url, byte[] data)
        {
            if (c.FlashReadCache == null || string.IsNullOrEmpty(url) || data == null) return;
            long total = 0;
            foreach (byte[] b in c.FlashReadCache.Values) total += b.Length;
            if (total + data.Length > 64 * 1024 * 1024) return;
            c.FlashReadCache[url] = data;
            Store st = GetStore(c.Id);
            lock (st.Sync) st.Read[url] = data;
        }

        private static void Serve(Ui.Comp c, CoreWebView2WebResourceRequestedEventArgs e)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return;
            string host = "";
            string path = "";
            string reqUrl = e.Request.Uri ?? "";
            try
            {
                Uri u = new Uri(reqUrl);
                host = u.Host;
                path = Uri.UnescapeDataString(u.AbsolutePath.TrimStart('/'));
                path = path.Replace('/', '\\');
            }
            catch { }

            // 内存替换优先：直接返回字节，不落盘。
            byte[] replaced = MatchReplace(c, reqUrl);
            if (replaced != null)
            {
                Cache(c, reqUrl, replaced);
                e.Response = core.Environment.CreateWebResourceResponse(
                    new MemoryStream(replaced), 200, "OK",
                    "Content-Type: " + Mime(path) + "\r\n" +
                    "Access-Control-Allow-Origin: *\r\n" +
                    "Cache-Control: no-store");
                return;
            }

            string redirect = MatchRedirect(c, reqUrl);
            if (redirect != null)
            {
                e.Response = core.Environment.CreateWebResourceResponse(
                    new MemoryStream(new byte[0]), 302, "Found",
                    "Location: " + redirect + "\r\n" +
                    "Access-Control-Allow-Origin: *\r\n" +
                    "Cache-Control: no-store");
                return;
            }

            string dir;
            if (!s_dirs.TryGetValue(host, out dir) || string.IsNullOrEmpty(dir))
                return; // 不是 Ruffle/SWF 虚拟资源，也没有替换/重定向规则，交给浏览器

            try
            {
                string root = Path.GetFullPath(dir);
                string file = Path.GetFullPath(Path.Combine(root, path));
                if (!file.StartsWith(root, StringComparison.OrdinalIgnoreCase) || !File.Exists(file))
                {
                    e.Response = core.Environment.CreateWebResourceResponse(
                        new MemoryStream(new byte[0]), 404, "Not Found",
                        "Access-Control-Allow-Origin: *\r\nCache-Control: no-store");
                    return;
                }
                byte[] data = File.ReadAllBytes(file);
                Cache(c, reqUrl, data);
                string type = Mime(file);
                e.Response = core.Environment.CreateWebResourceResponse(
                    new MemoryStream(data), 200, "OK",
                    "Content-Type: " + type + "\r\n" +
                    "Access-Control-Allow-Origin: *\r\n" +
                    "Cache-Control: no-store");
            }
            catch (Exception ex)
            {
                RaiseError(c, "读取 Ruffle/SWF 资源失败：" + ex.Message);
            }
        }

        private static string Mime(string file)
        {
            string ext = Path.GetExtension(file).ToLowerInvariant();
            switch (ext)
            {
                case ".js": return "text/javascript; charset=utf-8";
                case ".wasm": return "application/wasm";
                case ".swf": return "application/x-shockwave-flash";
                case ".html":
                case ".htm": return "text/html; charset=utf-8";
                case ".css": return "text/css; charset=utf-8";
                case ".png": return "image/png";
                case ".jpg":
                case ".jpeg": return "image/jpeg";
                case ".gif": return "image/gif";
                case ".xml": return "text/xml; charset=utf-8";
                default: return "application/octet-stream";
            }
        }

        private static void LoadRuffle(Ui.Comp c, string url)
        {
            if (c.Kind == Const.K_FLASH_PLAYER && !LooksLikeSwf(url))
            {
                RaiseError(c, "纯 Flash 组件只接受 .swf 地址；网页请使用 WPF_Flash浏览器。");
                return;
            }
            CoreWebView2 core = Core(c);
            if (core == null) { c.FlashPendingUrl = url; return; }

            string local = LocalPath(url);
            if (local != null && File.Exists(local))
            {
                string ext = Path.GetExtension(local).ToLowerInvariant();
                if (ext == ".swf")
                {
                    string sh = Host(c, "swf");
                    s_dirs[sh] = Path.GetDirectoryName(local);
                    string swf = "https://" + sh + "/" + Uri.EscapeDataString(Path.GetFileName(local));
                    swf = WithVars(c, swf);
                    core.NavigateToString(PlayerHtml(c, swf));
                    return;
                }
                if (ext == ".html" || ext == ".htm")
                {
                    string th = Host(c, "site");
                    s_dirs[th] = Path.GetDirectoryName(local);
                    string page = "https://" + th + "/" + Uri.EscapeDataString(Path.GetFileName(local));
                    LoadWebsite(c, page);
                    return;
                }
                RaiseError(c, "不支持的本地文件类型：" + ext);
                return;
            }

            string lower = url.ToLowerInvariant();
            if (lower.Contains(".swf"))
            {
                string swf = WithVars(c, url);
                core.NavigateToString(PlayerHtml(c, swf));
                return;
            }
            LoadWebsite(c, url);
        }

        private static async void LoadWebsite(Ui.Comp c, string url)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return;
            try
            {
                string ruffleDir = c.FlashRuffleDirResolved;
                string jsPath = Path.Combine(ruffleDir, "ruffle.js");
                if (!File.Exists(jsPath))
                {
                    RaiseError(c, "未找到 ruffle.js：" + jsPath);
                    return;
                }
                string js = File.ReadAllText(jsPath, Encoding.UTF8);
                string config = "window.RufflePlayer=window.RufflePlayer||{};" +
                                "window.RufflePlayer.config=" + RuffleConfig(c) + ";";
                await core.AddScriptToExecuteOnDocumentCreatedAsync(config + "\n" + js);
                core = Core(c);
                if (core != null) core.Navigate(url);
            }
            catch (Exception ex)
            {
                RaiseError(c, "Ruffle 注入失败：" + ex.Message);
            }
        }

        private static string RuffleConfig(Ui.Comp c)
        {
            string rh = "https://" + Host(c, "ruffle") + "/";
            string scale = "showAll";
            if (c.Prop.FlashScale == 1) scale = "noBorder";
            else if (c.Prop.FlashScale == 2) scale = "exactFit";
            else if (c.Prop.FlashScale == 3) scale = "noScale";
            string color = Hex((uint)c.Prop.Bg);
            return "{autoplay:" + Bool(c.Prop.FlashAutoplay) +
                   ",unmuteOverlay:\"hidden\",letterbox:\"" + (c.Prop.FlashScale == 1 ? "off" : "on") + "\"" +
                   ",scale:\"" + scale + "\",backgroundColor:\"#" + color + "\"" +
                   ",showControls:" + Bool(c.Prop.FlashControls) + ",contextMenu:" + Bool(c.Prop.FlashMenu) +
                   ",allowFullscreen:" + Bool(c.Prop.FlashFullscreen) +
                   ",publicPath:\"" + rh + "\"}";
        }

        private static string PlayerHtml(Ui.Comp c, string swfUrl)
        {
            string cfg = RuffleConfig(c);
            string rh = "https://" + Host(c, "ruffle") + "/";
            string swf = Uri.EscapeDataString(swfUrl);
            string loop = Bool(c.Prop.FlashLoop);
            string volume = c.Prop.FlashMute != 0 ? "0" : "1";
            return "<!doctype html><html><head><meta charset=\"utf-8\">" +
                "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">" +
                "<style>html,body{margin:0;padding:0;width:100%;height:100%;background:#" + Hex((uint)c.Prop.Bg) +
                ";overflow:hidden}#c{width:100%;height:100%}</style>" +
                "<script>window.RufflePlayer=window.RufflePlayer||{};window.RufflePlayer.config=" + cfg + ";</script>" +
                "<script src=\"" + rh + "ruffle.js\"></script></head><body><div id=\"c\"></div>" +
                "<script>(function(){var u=decodeURIComponent(\"" + swf + "\");" +
                "var r=window.RufflePlayer.newest();var p=r.createPlayer();" +
                "document.getElementById(\"c\").appendChild(p);window.__elwpFlash=p;" +
                "try{p.loop=" + loop + ";p.volume=" + volume + ";}catch(e){}" +
                "p.addEventListener(\"loadedmetadata\",function(){try{window.chrome.webview.postMessage(JSON.stringify({type:\"loaded\",url:u}));}catch(e){}});" +
                "p.addEventListener(\"error\",function(ev){try{window.chrome.webview.postMessage(JSON.stringify({type:\"error\",message:String(ev&&ev.message||\"Flash 加载失败\")}));}catch(e){}});" +
                "p.load({url:u});})();</script></body></html>";
        }

        private static string WithVars(Ui.Comp c, string url)
        {
            string vars = Text.FromBytes(c.Prop.FlashVars);
            if (string.IsNullOrEmpty(vars)) return url;
            return url + (url.Contains("?") ? "&" : "?") + vars;
        }

        private static bool LooksLikeSwf(string url)
        {
            if (string.IsNullOrEmpty(url)) return false;
            string u = url.ToLowerInvariant();
            int q = u.IndexOf('?');
            if (q >= 0) u = u.Substring(0, q);
            return u.EndsWith(".swf");
        }

        private static string LocalPath(string url)
        {
            try
            {
                if (url.StartsWith("file:", StringComparison.OrdinalIgnoreCase))
                    return new Uri(url).LocalPath;
                if (File.Exists(url)) return Path.GetFullPath(url);
                if (url.IndexOf(':') < 0 && (url.EndsWith(".swf", StringComparison.OrdinalIgnoreCase) ||
                    url.EndsWith(".html", StringComparison.OrdinalIgnoreCase) ||
                    url.EndsWith(".htm", StringComparison.OrdinalIgnoreCase)))
                    return Path.GetFullPath(url);
            }
            catch { }
            return null;
        }

        // ---------------- IE / Flash ActiveX ----------------

        private static void BuildIe(Ui.Comp c, Border root)
        {
            SetIeEmulation();
            Type axType = Type.GetTypeFromProgID("ShockwaveFlash.ShockwaveFlash");
            bool hasAx = axType != null;
            Bridge.Log("flash ie activex=" + (hasAx ? "yes" : "no"));

            EnsureWeb(c);
            Action load = delegate
            {
                Window win = Window.GetWindow(root);
                if (win != null && win.AllowsTransparency)
                {
                    string msg = "IE/Flash ActiveX 内核无法在透明 WPF 窗口中显示（会黑屏）。" +
                                 "请把 WPF窗口.透明窗口 设为 假，或把本组件内核改为 Ruffle（内核=1）。";
                    Bridge.Log("flash ie transparent window rejected");
                    RaiseError(c, msg);
                    ShowIeError(c, msg);
                    return;
                }
                string pending = c.FlashPendingUrl;
                c.FlashPendingUrl = null;
                if (string.IsNullOrEmpty(pending))
                    pending = Text.FromBytes(c.Prop.FlashUrl);
                if (!string.IsNullOrEmpty(pending)) LoadIe(c, pending);
            };
            if (root.IsLoaded)
                root.Dispatcher.BeginInvoke(load, DispatcherPriority.Background);
            else
                root.Loaded += delegate { load(); };
        }

        private static bool EnsureWeb(Ui.Comp c)
        {
            if (c.FlashIe != null) return true;
            try
            {
                WebBrowser ie = new WebBrowser();
                ie.HorizontalAlignment = HorizontalAlignment.Stretch;
                ie.VerticalAlignment = VerticalAlignment.Stretch;
                ie.Navigating += delegate(object s, System.Windows.Navigation.NavigatingCancelEventArgs e)
                {
                    string target = "";
                    try { target = e.Uri != null ? e.Uri.ToString() : ""; } catch { }
                    string go = MatchRedirect(c, target);
                    if (!string.IsNullOrEmpty(go))
                    {
                        e.Cancel = true;
                        try { ie.Navigate(go); } catch { }
                    }
                };
                ie.Navigated += delegate(object s, System.Windows.Navigation.NavigationEventArgs e)
                {
                    string u = "";
                    try { u = e.Uri != null ? e.Uri.ToString() : ""; } catch { }
                    ApplyIeZoom(c);
                    RaiseLoad(c, u);
                };
                ie.LoadCompleted += delegate(object s, System.Windows.Navigation.NavigationEventArgs e)
                {
                    string u = "";
                    try { u = e.Uri != null ? e.Uri.ToString() : ""; } catch { }
                    ApplyIeZoom(c);
                    RaiseLoad(c, u);
                };
                if (c.FlashRoot != null) c.FlashRoot.Child = ie;
                c.FlashIe = ie;
                c.FlashAx = null;
                c.FlashAxHost = null;
                return true;
            }
            catch (Exception ex)
            {
                RaiseError(c, "IE 内核创建失败：" + ex.Message);
                ShowIeError(c, "IE 内核创建失败：" + ex.Message);
                return false;
            }
        }

        private static bool EnsureAx(Ui.Comp c)
        {
            if (c.FlashAx != null) return true;
            if (Type.GetTypeFromProgID("ShockwaveFlash.ShockwaveFlash") == null)
            {
                string msg = "未安装 Flash Player ActiveX，IE 内核无法播放 SWF。请改用 Ruffle（内核=1）或安装 Flash ActiveX。";
                RaiseError(c, msg);
                ShowIeError(c, msg);
                return false;
            }
            try
            {
                WindowsFormsHost host = new WindowsFormsHost();
                host.HorizontalAlignment = HorizontalAlignment.Stretch;
                host.VerticalAlignment = VerticalAlignment.Stretch;
                FlashAx ax = new FlashAx();
                ax.Dock = System.Windows.Forms.DockStyle.Fill;
                ax.Width = 320;
                ax.Height = 240;
                host.Child = ax;
                if (c.FlashRoot != null) c.FlashRoot.Child = host;
                c.FlashAxHost = host;
                c.FlashAx = ax;
                c.FlashIe = null;
                host.Dispatcher.BeginInvoke(new Action(delegate
                {
                }), DispatcherPriority.Background);
                return true;
            }
            catch (Exception ex)
            {
                string msg = "Flash ActiveX 创建失败：" + ex.Message;
                RaiseError(c, msg);
                ShowIeError(c, msg);
                return false;
            }
        }

        private static void ApplyAxSettings(Ui.Comp c)
        {
            if (c.FlashAx == null) return;
            FlashAx ax = c.FlashAx;
            ax.SetProp("MovieData", Text.FromBytes(c.Prop.FlashMovieData));
            ax.SetProp("AllowScriptAccess", c.Prop.FlashScriptAccess == 1 ? "always" :
                                           c.Prop.FlashScriptAccess == 2 ? "never" : "sameDomain");
            ax.SetProp("SWRemote", Text.FromBytes(c.Prop.FlashSwRemote));
            ax.SetProp("EmbedMovie", c.Prop.FlashEmbedMovie != 0);
            ax.SetProp("DeviceFont", c.Prop.FlashDeviceFont != 0);
            ax.SetProp("Base", Text.FromBytes(c.Prop.FlashBase));
            ax.SetProp("SAlign", Text.FromBytes(c.Prop.FlashSAlign));
            ax.SetProp("WMode", c.Prop.FlashWMode == 1 ? "Opaque" :
                                c.Prop.FlashWMode == 2 ? "Transparent" : "Window");
            ax.SetProp("AlignMode", c.Prop.FlashAlignMode);
            ax.SetProp("Quality", c.Prop.FlashQuality);
            ax.SetProp("Quality2", c.Prop.FlashQuality);
            ax.SetProp("TabIndex", c.Prop.FlashTabOrder);
            if (c.Prop.FlashBgColor >= 0)
                ax.SetProp("BackgroundColor", c.Prop.FlashBgColor);
            ax.SetProp("Playing", c.Prop.FlashPlaying != 0);
            if (c.Prop.FlashCurrentFrame >= 0)
                ax.GotoFrame(c.Prop.FlashCurrentFrame);
        }

        internal static void SetPlaying(Ui.Comp c, bool play)
        {
            if (c.FlashAx != null) { c.FlashAx.SetPlaying(play); return; }
            CoreWebView2 core = Core(c);
            if (core == null) return;
            string js = play
                ? "window.__elwpFlash&&window.__elwpFlash.play&&window.__elwpFlash.play()"
                : "window.__elwpFlash&&window.__elwpFlash.pause&&window.__elwpFlash.pause()";
            try { core.ExecuteScriptAsync(js); } catch { }
        }

        internal static void GotoFrame(Ui.Comp c, int frame)
        {
            if (c.FlashAx != null) { c.FlashAx.GotoFrame(frame); return; }
            CoreWebView2 core = Core(c);
            if (core == null) return;
            string js = "window.__elwpFlash&&window.__elwpFlash.gotoFrame&&window.__elwpFlash.gotoFrame(" +
                        frame.ToString(CultureInfo.InvariantCulture) + ")";
            try { core.ExecuteScriptAsync(js); } catch { }
        }

        private static void LoadIe(Ui.Comp c, string url)
        {
            if (c.Kind == Const.K_FLASH_PLAYER && !LooksLikeSwf(url))
            {
                RaiseError(c, "纯 Flash 组件只接受 .swf 地址；网页请使用 WPF_Flash浏览器。");
                return;
            }
            try
            {
                string local = LocalPath(url);
                if (local != null && File.Exists(local))
                {
                    string ext = Path.GetExtension(local).ToLowerInvariant();
                    if (ext == ".swf")
                    {
                        if (!EnsureAx(c)) return;
                        byte[] repl = MatchReplace(c, url);
                        string src = local;
                        if (repl != null)
                        {
                            try
                            {
                                string tmp = WriteTempSwf(repl);
                                if (!string.IsNullOrEmpty(c.FlashIeHtmlPath))
                                    try { File.Delete(c.FlashIeHtmlPath); } catch { }
                                c.FlashIeHtmlPath = tmp;
                                src = tmp;
                            }
                            catch { }
                        }
                        c.FlashAx.LoadMovie(src, Text.FromBytes(c.Prop.FlashVars),
                                            c.Prop.FlashLoop != 0, (int)c.Prop.Bg,
                                            c.Prop.FlashAutoplay != 0, c.Prop.FlashScale,
                                        c.Prop.FlashMute != 0, c.Prop.FlashFullscreen != 0, c.Prop.FlashMenu != 0);
                        ApplyAxSettings(c);
                        RaiseLoad(c, url);
                        return;
                    }
                    if (ext == ".html" || ext == ".htm")
                    {
                        if (EnsureWeb(c)) c.FlashIe.Navigate(new Uri(local));
                        return;
                    }
                }
                if (url.EndsWith(".swf", StringComparison.OrdinalIgnoreCase))
                {
                    if (!EnsureAx(c)) return;
                    byte[] repl = MatchReplace(c, url);
                    string src = url;
                    if (repl != null)
                    {
                        try
                        {
                            string tmp = WriteTempSwf(repl);
                            if (!string.IsNullOrEmpty(c.FlashIeHtmlPath))
                                try { File.Delete(c.FlashIeHtmlPath); } catch { }
                            c.FlashIeHtmlPath = tmp;
                            src = tmp;
                        }
                        catch { }
                    }
                    else
                    {
                        Uri u;
                        if (Uri.TryCreate(url, UriKind.Absolute, out u)) src = u.AbsoluteUri;
                    }
                    c.FlashAx.LoadMovie(src, Text.FromBytes(c.Prop.FlashVars),
                                        c.Prop.FlashLoop != 0, (int)c.Prop.Bg,
                                        c.Prop.FlashAutoplay != 0, c.Prop.FlashScale,
                                        c.Prop.FlashMute != 0, c.Prop.FlashFullscreen != 0, c.Prop.FlashMenu != 0);
                    ApplyAxSettings(c);
                    RaiseLoad(c, url);
                    return;
                }
                if (!EnsureWeb(c)) return;
                Bridge.Log("flash ie navigate " + url);
                c.FlashIe.Navigate(url);
            }
            catch (Exception ex)
            {
                RaiseError(c, "IE 内核加载失败：" + ex.Message);
                ShowIeError(c, "IE 内核加载失败：" + ex.Message);
            }
        }

        private static string IeSwfHtml(Ui.Comp c, string file)
        {
            string src;
            Uri u;
            if (Uri.TryCreate(file, UriKind.Absolute, out u)) src = u.AbsoluteUri;
            else src = new Uri(Path.GetFullPath(file)).AbsoluteUri;

            string bg = Hex((uint)c.Prop.Bg);
            string vars = Text.FromBytes(c.Prop.FlashVars);
            string allowFull = c.Prop.FlashFullscreen != 0 ? "true" : "false";
            return "<!doctype html><html><head><meta charset=\"utf-8\">" +
                "<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\">" +
                "<style>html,body{margin:0;width:100%;height:100%;background:#" + bg + ";overflow:hidden}</style></head>" +
                "<body><object id=\"elwpFlash\" classid=\"clsid:D27CDB6E-AE6D-11CF-96B8-444553540000\" " +
                "type=\"application/x-shockwave-flash\" width=\"100%\" height=\"100%\" bgcolor=\"#" + bg + "\">" +
                "<param name=\"movie\" value=\"" + Html(src) + "\">" +
                (string.IsNullOrEmpty(vars) ? "" : "<param name=\"FlashVars\" value=\"" + Html(vars) + "\">") +
                "<param name=\"allowFullScreen\" value=\"" + allowFull + "\">" +
                "<param name=\"allowScriptAccess\" value=\"always\">" +
                "<param name=\"wmode\" value=\"opaque\">" +
                "<param name=\"quality\" value=\"high\">" +
                "<embed type=\"application/x-shockwave-flash\" src=\"" + Html(src) +
                "\" width=\"100%\" height=\"100%\" bgcolor=\"#" + bg + "\" " +
                (string.IsNullOrEmpty(vars) ? "" : "FlashVars=\"" + Html(vars) + "\" ") +
                "allowFullScreen=\"" + allowFull + "\" allowScriptAccess=\"always\" " +
                "wmode=\"opaque\" quality=\"high\"></embed>" +
                "</object></body></html>";
        }

        private static void NavigateIeHtml(Ui.Comp c, string html)
        {
            try
            {
                if (!string.IsNullOrEmpty(c.FlashIeHtmlPath))
                {
                    try { File.Delete(c.FlashIeHtmlPath); } catch { }
                    c.FlashIeHtmlPath = null;
                }
                string path = Path.Combine(Path.GetTempPath(),
                    "elwp-flash-" + c.Id + "-" + Environment.TickCount + ".html");
                File.WriteAllText(path, html, new UTF8Encoding(false));
                c.FlashIeHtmlPath = path;
                    c.FlashIe.Navigate(new Uri(path));
            }
            catch (Exception ex)
            {
                RaiseError(c, "IE Flash 页面创建失败：" + ex.Message);
                ShowIeError(c, "IE Flash 页面创建失败：" + ex.Message);
            }
        }

        private static void ShowIeError(Ui.Comp c, string msg)
        {
            if (c.FlashRoot == null) return;
            Border box = new Border();
            box.Background = new SolidColorBrush(Color.FromRgb(255, 255, 255));
            box.Padding = new Thickness(12);
            TextBlock t = new TextBlock();
            t.TextWrapping = TextWrapping.Wrap;
            t.FontSize = 12;
            t.Foreground = new SolidColorBrush(Color.FromRgb(150, 30, 30));
            t.Text = msg;
            box.Child = t;
            c.FlashRoot.Child = box;
        }

        private static void SetIeEmulation()
        {
            try
            {
                string exe = Process.GetCurrentProcess().ProcessName;
                using (RegistryKey k = Registry.CurrentUser.CreateSubKey(
                    @"Software\Microsoft\Internet Explorer\Main\FeatureControl\FEATURE_BROWSER_EMULATION"))
                {
                    if (k != null) k.SetValue(exe + ".exe", 11001, RegistryValueKind.DWord);
                }
                Bridge.Log("flash ie emulation=" + exe);
            }
            catch (Exception ex)
            {
                Bridge.Log("flash ie emulation failed: " + ex.Message);
            }
        }

        private static void Eval(Ui.Comp c, string action)
        {
            if (c.FlashIsIe)
            {
                if (c.FlashAx != null)
                {
                    if (action == "play") c.FlashAx.Play();
                    else if (action == "pause") c.FlashAx.Pause();
                    else if (action == "stop") c.FlashAx.Stop();
                    else if (action == "fullscreen") c.FlashAx.Fullscreen();
                    return;
                }
                if (c.FlashIe == null) return;
                string js;
                if (action == "play") js = "var f=document.getElementById('elwpFlash');if(f)f.Play();";
                else if (action == "pause") js = "var f=document.getElementById('elwpFlash');if(f)f.StopPlay();";
                else if (action == "stop") js = "var f=document.getElementById('elwpFlash');if(f){f.StopPlay();f.Rewind();}";
                else if (action == "fullscreen") js = "var f=document.getElementById('elwpFlash');if(f)f.FullScreen=true;";
                else return;
                try { c.FlashIe.InvokeScript("eval", new object[] { js }); } catch { }
                return;
            }

            CoreWebView2 core = Core(c);
            if (core == null) return;
            string script;
            if (action == "play") script = "window.__elwpFlash&&window.__elwpFlash.play&&window.__elwpFlash.play()";
            else if (action == "pause") script = "window.__elwpFlash&&window.__elwpFlash.pause&&window.__elwpFlash.pause()";
            else if (action == "stop") script = "window.__elwpFlash&&window.__elwpFlash.stop&&window.__elwpFlash.stop()";
            else if (action == "fullscreen") script = "window.__elwpFlash&&window.__elwpFlash.requestFullscreen&&window.__elwpFlash.requestFullscreen()";
            else return;
            try { core.ExecuteScriptAsync(script); } catch { }
        }

        internal static void Shutdown(Ui.Comp c)
        {
            if (c == null) return;
            try { if (c.FlashWeb != null) c.FlashWeb.Dispose(); } catch { }
            try { if (c.FlashAxHost != null) c.FlashAxHost.Dispose(); } catch { }
            if (!string.IsNullOrEmpty(c.FlashIeHtmlPath))
            {
                try { File.Delete(c.FlashIeHtmlPath); } catch { }
                c.FlashIeHtmlPath = null;
            }
            if (c.FlashRoot != null) c.FlashRoot.Child = null;
            c.FlashWeb = null;
            c.FlashIe = null;
            c.FlashAx = null;
            c.FlashAxHost = null;
            c.FlashIsIe = false;
            c.FlashInitSeen = false;
            c.FlashInitStarted = false;
            c.FlashPendingUrl = null;
            c.FlashLoadRaised = false;
        }

        internal static void Destroy(Ui.Comp c)
        {
            if (c == null) return;
            Shutdown(c);
            s_dirs.Remove(Host(c, "ruffle"));
            s_dirs.Remove(Host(c, "swf"));
            s_dirs.Remove(Host(c, "site"));
            Store st;
            s_stores.TryRemove(c.Id, out st);
            c.FlashRoot = null;
            c.FlashReplace = null;
            c.FlashReadCache = null;
            c.FlashRedirectRules = null;
        }

        // ---------------- helpers ----------------

        private static string ResolveRuffleDir(Ui.Comp c)
        {
            string specified = Text.FromBytes(c.Prop.FlashRuffleDir);
            if (!string.IsNullOrEmpty(specified) && HasRuffle(specified)) return specified;

            List<string> candidates = new List<string>();
            try
            {
                string asm = Path.GetDirectoryName(typeof(Flash).Assembly.Location);
                if (!string.IsNullOrEmpty(asm)) candidates.Add(Path.Combine(asm, "ruffle"));
            }
            catch { }
            try
            {
                string b = AppDomain.CurrentDomain.BaseDirectory;
                if (!string.IsNullOrEmpty(b))
                {
                    candidates.Add(Path.Combine(b, "ruffle"));
                    candidates.Add(Path.Combine(b, "lib", "ruffle"));
                }
            }
            catch { }
            foreach (string d in candidates)
                if (HasRuffle(d)) return d;
            return null;
        }

        private static bool HasRuffle(string dir)
        {
            try
            {
                if (string.IsNullOrEmpty(dir) || !Directory.Exists(dir)) return false;
                if (!File.Exists(Path.Combine(dir, "ruffle.js"))) return false;
                return Directory.GetFiles(dir, "*.wasm").Length > 0;
            }
            catch { return false; }
        }

        private static void RaiseLoad(Ui.Comp c, string url)
        {
            if (c.FlashLoadRaised) return;
            c.FlashLoadRaised = true;
            Bridge.Raise(c.Id, Const.EV_FLASH_LOAD, 0, url ?? "");
        }

        private static void RaiseError(Ui.Comp c, string msg)
        {
            Bridge.Log("flash: " + msg);
            Bridge.Raise(c.Id, Const.EV_FLASH_ERROR, 0, msg ?? "Flash 错误");
        }

        private static void ShowError(Border root, string msg)
        {
            try
            {
                Border box = new Border();
                box.Background = new SolidColorBrush(Color.FromRgb(255, 255, 255));
                box.Padding = new Thickness(12);
                TextBlock t = new TextBlock();
                t.TextWrapping = TextWrapping.Wrap;
                t.FontSize = 12;
                t.Foreground = new SolidColorBrush(Color.FromRgb(150, 30, 30));
                t.Text = msg;
                box.Child = t;
                root.Child = box;
            }
            catch { }
        }

        private static string WriteTempSwf(byte[] data)
        {
            string path = Path.Combine(Path.GetTempPath(),
                "elwp-flash-" + Environment.TickCount + "-" + Guid.NewGuid().ToString("N") + ".swf");
            File.WriteAllBytes(path, data);
            return path;
        }

        private static byte[] ToBytes(string s, int cap)
        {
            Encoding enc = Text.Utf8Mode ? new UTF8Encoding(false) : Encoding.GetEncoding(936);
            byte[] raw = enc.GetBytes(s ?? "");
            int n = Math.Min(raw.Length, Math.Max(1, cap - 1));
            byte[] outb = new byte[cap];
            Array.Copy(raw, 0, outb, 0, n);
            return outb;
        }

        private static string Bool(int v)
        {
            return v != 0 ? "true" : "false";
        }

        private static string Hex(uint c)
        {
            return ((c & 0xFF).ToString("X2") + ((c >> 8) & 0xFF).ToString("X2") + ((c >> 16) & 0xFF).ToString("X2"));
        }

        private static string Html(string s)
        {
            return (s ?? "").Replace("&", "&amp;").Replace("<", "&lt;").Replace(">", "&gt;").Replace("\"", "&quot;");
        }

        private static Color ColorOf(uint c)
        {
            return Color.FromRgb((byte)(c & 0xFF), (byte)((c >> 8) & 0xFF), (byte)((c >> 16) & 0xFF));
        }
    }
}
