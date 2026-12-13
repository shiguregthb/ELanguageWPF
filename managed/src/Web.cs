using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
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
            c.WebView = view;
            c.WebLog = new List<string>();
            c.WebReceivers = new List<object>();
            c.WebFilter = Text.FromBytes(c.Prop.WebFilter);
            c.WebRedirect = Text.FromBytes(c.Prop.WebRedirect);
            c.WebWsRules = Text.FromBytes(c.Prop.WebWsRules);
            c.WebIntercept = c.Prop.WebIntercept != 0;
            c.WebInitStarted = false;
            c.WebInitSeen = false;
            c.WebUrlPending = null;
            c.WebRgnW = c.WebRgnH = c.WebRgnR = -1;

            // 创建参数必须在控件加载前给定，否则 WPF 控件内部会用自己的默认值。
            CoreWebView2CreationProperties props = new CoreWebView2CreationProperties();
            string userData = Text.FromBytes(c.Prop.WebUserData);
            if (string.IsNullOrEmpty(userData))
            {
                string baseDir = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
                userData = Path.Combine(baseDir, "ELanguageWPF", "WebView2");
            }
            if (!string.IsNullOrEmpty(userData))
            {
                bool ok = false;
                try
                {
                    Directory.CreateDirectory(userData);
                    ok = Directory.Exists(userData);
                }
                catch { }
                if (!ok)
                {
                    // 受限桌面/低权限账户下 LocalAppData 可能不可写；优先用程序目录，
                    // 再退回临时目录。
                    string fallback = Path.Combine(Environment.CurrentDirectory, "elwp-webview2");
                    try
                    {
                        Directory.CreateDirectory(fallback);
                        if (Directory.Exists(fallback)) userData = fallback;
                    }
                    catch { }
                    if (!Directory.Exists(userData))
                    {
                        try
                        {
                            string cwd = Path.Combine(Environment.CurrentDirectory, "elwp-webview2");
                            Directory.CreateDirectory(cwd);
                            if (Directory.Exists(cwd)) userData = cwd;
                        }
                        catch { }
                    }
                }
                props.UserDataFolder = userData;
            }
            view.CreationProperties = props;
            root.Child = view;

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
                    // WebView2 控制器在部分运行时/窗口样式下需要等窗口真正完成一次呈现；
                    // 太早 Ensure 会返回 E_UNEXPECTED。延迟一拍再初始化，避免和 WPF 窗口
                    // 的首次布局/HwndHost 创建竞争。
                    DispatcherTimer delay = new DispatcherTimer();
                    delay.Interval = TimeSpan.FromMilliseconds(450);
                    delay.Tick += delegate
                    {
                        delay.Stop();
                        if (c.WebInitSeen || c.WebView == null)
                            return;
                        try
                        {
                            Bridge.Log("web ensure id=" + c.Id);
                            // 显式创建环境：某些 E 宿主/受限账户下，控件自带的
                            // EnsureCoreWebView2Async(null) 会拿到不可用的默认环境。
                            CoreWebView2Environment.CreateAsync(null, userData, null)
                                .ContinueWith(delegate(Task<CoreWebView2Environment> t)
                                {
                                    if (t.IsFaulted)
                                    {
                                        string detail = Describe(t.Exception);
                                        view.Dispatcher.BeginInvoke(new Action(delegate
                                        {
                                            Bridge.Log("web env: " + detail);
                                            Raise(c, Const.EV_WEB_ERROR, detail);
                                            ShowError(root, detail);
                                        }));
                                        return;
                                    }
                                    view.Dispatcher.BeginInvoke(new Action(delegate
                                    {
                                        try { view.EnsureCoreWebView2Async(t.Result); }
                                        catch (Exception ex)
                                        {
                                            string detail = Describe(ex);
                                            Bridge.Log("web ensure2: " + ex);
                                            Raise(c, Const.EV_WEB_ERROR, detail);
                                            ShowError(root, detail);
                                        }
                                    }));
                                });
                        }
                        catch (Exception ex)
                        {
                            string detail = Describe(ex);
                            Bridge.Log("web ensure: " + ex);
                            Raise(c, Const.EV_WEB_ERROR, detail);
                            ShowError(root, detail);
                        }
                    };
                    delay.Start();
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
            if (c == null || c.WebView == null || !c.WebReady)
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
                case 1008: Inject(c, text); break;
                case 1010: Continue(c, text); break;
                case 1011: Redirect(c, text); break;
                case 1012: Fulfill(c, text); break;
                case 1013: Export(c, text); break;
                case 1014: if (c.WebLog != null) c.WebLog.Clear(); break;
                case 1015: c.WebFilter = text; c.Prop.WebFilter = ToBytes(text); Apply(c); break;
                case 1017: SetRedirect(c, text); break;
                case 1018: AddWebSocketRule(c, text); break;
                case 1019: ClearWebSocketRules(c); break;
            }
        }

        // 运行期增删改重定向规则：原生侧把整段规则文本发过来，这里保存并立即生效。
        internal static void SetRedirect(Ui.Comp c, string rules)
        {
            c.WebRedirect = rules ?? "";
            c.Prop.WebRedirect = ToBytes(c.WebRedirect, 2048);
            Bridge.Log("web redirect rules=" + c.WebRedirect.Length + " chars");
            FetchMode(c);
        }

        internal static async void Navigate(Ui.Comp c, string url)
        {
            if (string.IsNullOrEmpty(url)) return;
            try
            {
                CoreWebView2 core = Core(c);
                if (core != null)
                {
                    // Fetch.enable 是异步 CDP 调用；不等它完成就 Navigate，主文档
                    // 请求可能根本不会被暂停，重定向规则看起来就“不生效”。
                    if (c.WebFetchTask != null)
                    {
                        try { await c.WebFetchTask; } catch { }
                    }
                    core = Core(c);
                    if (core != null)
                        core.Navigate(url);
                }
                else if (c.WebView != null)
                {
                    // 不能在窗口还没呈现时直接设置 Source：控件会立刻自动初始化
                    // CoreWebView2，部分运行时会在这里返回 E_UNEXPECTED。
                    // 先记下待导航地址，等 Loaded/窗口稳定后由 Ensure 初始化，再 Navigate。
                    c.WebUrlPending = url;
                }
            }
            catch (Exception ex) { Raise(c, Const.EV_WEB_ERROR, ex.Message); }
        }

        internal static void Apply(Ui.Comp c)
        {
            c.WebFilter = Text.FromBytes(c.Prop.WebFilter);
            c.WebRedirect = Text.FromBytes(c.Prop.WebRedirect);
            c.WebWsRules = Text.FromBytes(c.Prop.WebWsRules);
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

        // WebView2 的 WebSocket 帧没有可修改的 CDP API；用页面 JS 包装 WebSocket，
        // 在 send / message 分发前按规则改写文本帧，并把帧内容通过 postMessage 回传。
        internal static void InstallWebSocket(Ui.Comp c)
        {
            CoreWebView2 core = Core(c);
            if (core == null || c.WebWsInstalled) return;
            c.WebWsInstalled = true;
            try
            {
                core.WebMessageReceived += delegate(object s, CoreWebView2WebMessageReceivedEventArgs e)
                {
                    try { OnWebSocketMessage(c, e.WebMessageAsJson); }
                    catch (Exception ex) { Bridge.Log("websocket message: " + ex.Message); }
                };
                string script = BuildWebSocketScript(c.WebWsRules);
                core.AddScriptToExecuteOnDocumentCreatedAsync(script);
                Bridge.Log("websocket capture enabled id=" + c.Id);
            }
            catch (Exception ex)
            {
                Bridge.Log("websocket install: " + ex.Message);
            }
        }

        internal static void UpdateWebSocketRules(Ui.Comp c)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return;
            string json = WebSocketRulesJson(c.WebWsRules);
            try { core.ExecuteScriptAsync("window.__elwpWsSetRules&&window.__elwpWsSetRules(" + json + ")"); }
            catch { }
        }

        private static void AddWebSocketRule(Ui.Comp c, string rule)
        {
            if (string.IsNullOrEmpty(rule)) return;
            c.WebWsRules = string.IsNullOrEmpty(c.WebWsRules) ? rule : c.WebWsRules + "\n" + rule;
            c.Prop.WebWsRules = ToBytes(c.WebWsRules, 2048);
            UpdateWebSocketRules(c);
            if (c.Prop.WebWsCapture == 0) InstallWebSocket(c);
        }

        private static void ClearWebSocketRules(Ui.Comp c)
        {
            c.WebWsRules = "";
            c.Prop.WebWsRules = ToBytes("", 2048);
            UpdateWebSocketRules(c);
        }

        private static void OnWebSocketMessage(Ui.Comp c, string json)
        {
            string type = Json(json, "type");
            if (type != "ws") return;
            string url = Json(json, "url");
            string data = Json(json, "data");
            string dir = JsonNumber(json, "dir");
            bool bin = JsonBool(json, "bin");
            string payload = "{\"url\":\"" + Esc(url) + "\",\"data\":\"" + Esc(data) + "\"" +
                             (bin ? ",\"bin\":true" : "") + "}";
            Raise(c, dir == "0" ? Const.EV_WEB_WS_SEND : Const.EV_WEB_WS_RECV, payload);
        }

        private static string BuildWebSocketScript(string rules)
        {
            return "(function(){" +
                "if(window.__elwpWsInstalled){if(window.__elwpWsSetRules)window.__elwpWsSetRules(" + WebSocketRulesJson(rules) + ");return;}" +
                "window.__elwpWsInstalled=true;var rules=" + WebSocketRulesJson(rules) + ";" +
                "window.__elwpWsSetRules=function(r){rules=r||[];};" +
                "function ap(d,s){if(typeof s!=='string')return s;for(var i=0;i<rules.length;i++){var r=rules[i];if(r.dir===2||r.dir===d){if(r.find)s=s.split(r.find).join(r.replace||'');}}return s;}" +
                "function b64(b){try{var a=(b instanceof ArrayBuffer)?new Uint8Array(b):new Uint8Array(b.buffer,b.byteOffset,b.byteLength);var s='';for(var i=0;i<a.length;i++)s+=String.fromCharCode(a[i]);return btoa(s);}catch(e){return '';}}" +
                "function ib(b){return (b instanceof ArrayBuffer)||(typeof ArrayBuffer!=='undefined'&&ArrayBuffer.isView&&ArrayBuffer.isView(b));}" +
                "function nt(d,u,s,bn){try{if(window.chrome&&window.chrome.webview)window.chrome.webview.postMessage({type:'ws',dir:d,url:u,data:s,bin:!!bn});}catch(e){}}" +
                "function mk(ev,d){try{return new MessageEvent('message',{data:d,origin:ev.origin,lastEventId:ev.lastEventId,source:ev.source,ports:ev.ports});}catch(e){return null;}}" +
                "function wr(ws,u){" +
                "function rv(ev,f){" +
                "var d=ev.data;if(typeof d==='string'){var x=ap(1,d);nt(1,u,x,false);if(x!==d){var ne=mk(ev,x);if(ne){f.call(ws,ne);return;}}}" +
                "else if(ib(d)){nt(1,u,b64(d),true);}" +
                "else if(typeof Blob!=='undefined'&&d instanceof Blob){try{var fr=new FileReader();fr.onload=function(){var s=String(fr.result||'');var p=s.indexOf(',');nt(1,u,p>=0?s.slice(p+1):'',true);};fr.readAsDataURL(d);}catch(e){}}" +
                "f.call(ws,ev);}" +
                "var sd=ws.send;ws.send=function(d){var bn=ib(d);if(bn)nt(0,u,b64(d),true);else{var x=ap(0,d);nt(0,u,x,false);return sd.call(ws,x);}return sd.call(ws,d);};" +
                "var ad=ws.addEventListener;ws.addEventListener=function(t,f,o){if(t!=='message'||typeof f!=='function')return ad.call(ws,t,f,o);return ad.call(ws,t,function(ev){rv(ev,f);},o);};" +
                "var om=null;try{Object.defineProperty(ws,'onmessage',{configurable:true,get:function(){return om;},set:function(h){om=h;if(typeof h==='function'){ad.call(ws,'message',function(ev){rv(ev,h);});}}});}catch(e){}" +
                "}" +
                "var N=window.WebSocket;function W(u,p){var ws=(p===undefined)?new N(u):new N(u,p);wr(ws,u);return ws;}" +
                "W.prototype=N.prototype;['CONNECTING','OPEN','CLOSING','CLOSED'].forEach(function(k){try{W[k]=N[k];}catch(e){}});window.WebSocket=W;" +
                "})();";
        }

        private static string WebSocketRulesJson(string rules)
        {
            StringBuilder sb = new StringBuilder("[");
            if (!string.IsNullOrEmpty(rules))
            {
                string[] lines = rules.Replace("\r", "").Split('\n');
                bool first = true;
                foreach (string raw in lines)
                {
                    string line = raw.Trim();
                    if (line.Length == 0) continue;
                    string[] parts = line.Split(new char[] { '|' }, 3);
                    if (parts.Length < 2) continue;
                    string dirText = parts[0].Trim();
                    int dir = dirText == "接收" || dirText == "1" ? 1 :
                              dirText == "全部" || dirText == "2" ? 2 : 0;
                    string find = parts[1];
                    string repl = parts.Length > 2 ? parts[2] : "";
                    if (!first) sb.Append(',');
                    first = false;
                    sb.Append("{\"dir\":").Append(dir)
                      .Append(",\"find\":\"").Append(Esc(find))
                      .Append("\",\"replace\":\"").Append(Esc(repl)).Append("\"}");
                }
            }
            sb.Append(']');
            return sb.ToString();
        }

        internal static void Destroy(Ui.Comp c)
        {
            try { if (c.WebView != null) c.WebView.Dispose(); } catch { }
            c.WebView = null;
            c.WebReady = false;
            c.WebInitStarted = false;
            c.WebInitSeen = false;
            c.WebWsInstalled = false;
            c.WebUrlPending = null;
            c.WebRgnW = c.WebRgnH = c.WebRgnR = -1;
        }

        private static async void Init(Ui.Comp c)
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

            if (c.Prop.WebWsCapture != 0)
                InstallWebSocket(c);

            // 先让 Fetch.enable 完成，再导航；否则主文档请求可能绕过拦截。
            if (c.WebFetchTask != null)
            {
                try { await c.WebFetchTask; } catch { }
            }
            core = Core(c);
            if (core == null) return;

            string pending = c.WebUrlPending;
            if (!string.IsNullOrEmpty(pending))
            {
                string current = "";
                try { current = core.Source; } catch { }
                // 设置过 Source 时控件已经自己打开了这个地址，不要重复导航。
                if (!string.Equals(current, pending, StringComparison.OrdinalIgnoreCase))
                {
                    try { core.Navigate(pending); }
                    catch (Exception ex) { Raise(c, Const.EV_WEB_ERROR, ex.Message); }
                }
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
            c.WebFetchTask = FetchModeTask(c);
        }

        private static Task FetchModeTask(Ui.Comp c)
        {
            CoreWebView2 core = Core(c);
            if (core == null) return Task.CompletedTask;
            bool need = c.WebIntercept || !string.IsNullOrEmpty(c.WebRedirect);
            Bridge.Log("web fetch " + (need ? "enable" : "disable") +
                       " intercept=" + c.WebIntercept +
                       " rules=" + (c.WebRedirect == null ? 0 : c.WebRedirect.Length));
            try
            {
                if (need)
                    return core.CallDevToolsProtocolMethodAsync(
                        "Fetch.enable",
                        "{\"patterns\":[{\"urlPattern\":\"*\",\"requestStage\":\"Request\"}]}");
                return core.CallDevToolsProtocolMethodAsync("Fetch.disable", "{}");
            }
            catch
            {
                return Task.CompletedTask;
            }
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

        private static bool JsonBool(string json, string key)
        {
            if (string.IsNullOrEmpty(json)) return false;
            Match m = Regex.Match(json, "\"" + Regex.Escape(key) + "\"\\s*:\\s*(true|false)");
            return m.Success && m.Groups[1].Value == "true";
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
            // 属性块里的文本必须跟当前全局编码模式一致，否则 GBK 模式下运行期
            // 改过滤/重定向规则会被 Text.FromBytes 按 GBK 解成乱码。
            Encoding enc = Text.Utf8Mode ? new UTF8Encoding(false) : Encoding.GetEncoding(936);
            byte[] src = enc.GetBytes(s ?? "");
            Array.Copy(src, b, Math.Min(src.Length, b.Length - 1));
            return b;
        }

        private static void Raise(Ui.Comp c, int ev, string text)
        {
            Bridge.Raise(c.Id, ev, 0, text);
        }
    }
}
