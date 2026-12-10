using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows;
using System.Windows.Interop;

namespace ELanguageWPF
{
    [UnmanagedFunctionPointer(CallingConvention.StdCall)]
    internal delegate void EventCallback(int bridgeId, int eventId, int arg, IntPtr utf8Text);

    public static class Bridge
    {
        private static readonly ManualResetEvent Ready = new ManualResetEvent(false);
        private static EventCallback s_callback;
        private static IntPtr s_msgWnd = IntPtr.Zero;
        private static int s_result;
        private static int s_started;
        private static int s_hostAwareness;

        internal static int HostAwareness
        {
            get { return s_hostAwareness; }
        }

        /// <summary>
        /// 由原生 side 通过 ICLRRuntimeHost::ExecuteInDefaultAppDomain 调用。
        /// 参数：&lt;回调函数指针&gt;|&lt;宿主 DPI 感知上下文&gt;
        /// 返回值：消息窗口 HWND；0 表示启动失败。
        /// </summary>
        public static int Start(string arg)
        {
            if (Interlocked.Exchange(ref s_started, 1) != 0)
                return s_result;

            try
            {
                string[] parts = (arg ?? string.Empty).Split('|');
                if (parts.Length < 1)
                    return 0;

                long rawPtr = long.Parse(parts[0]);
                IntPtr callbackPtr = new IntPtr(unchecked((int)rawPtr));
                int dpiCtx = 0;
                if (parts.Length > 1)
                {
                    long ctx;
                    if (long.TryParse(parts[1], out ctx))
                        dpiCtx = unchecked((int)ctx);
                }
                s_hostAwareness = dpiCtx;
                if (parts.Length > 2)
                {
                    int mode;
                    if (int.TryParse(parts[2], out mode))
                        Text.Utf8Mode = mode != 0;
                }

                s_callback = (EventCallback)Marshal.GetDelegateForFunctionPointer(
                    callbackPtr, typeof(EventCallback));

                Thread t = new Thread(() => RunThread(dpiCtx));
                t.SetApartmentState(ApartmentState.STA);
                t.IsBackground = true;
                t.Name = "ELanguageWPF.UI";
                t.Start();

                if (!Ready.WaitOne(10000))
                {
                    Log("WPF thread start timeout");
                    return 0;
                }
                return s_result;
            }
            catch (Exception ex)
            {
                Log("Start: " + ex);
                return 0;
            }
        }

        private static void RunThread(int dpiCtx)
        {
            try
            {
                // WPF 线程固定用 PerMonitorV2 渲染，才能在高 DPI 下清晰；
                // 宿主若是不感知 DPI 的旧程序，几何仍按原生逻辑像素换算。
                try { NativeMethods.SetThreadDpiAwarenessContext(new IntPtr(-4)); }
                catch
                {
                    if (dpiCtx != 0)
                    {
                        try { NativeMethods.SetThreadDpiAwarenessContext(new IntPtr(dpiCtx)); }
                        catch { }
                    }
                }

                Application app = new Application();
                app.ShutdownMode = ShutdownMode.OnExplicitShutdown;

                HwndSourceParameters p = new HwndSourceParameters("ELanguageWPF.MessageWindow");
                p.WindowStyle = 0;
                p.ExtendedWindowStyle = 0;
                p.Width = 0;
                p.Height = 0;
                HwndSource source = new HwndSource(p);
                NativeMethods.SetParent(source.Handle, new IntPtr(-3)); // HWND_MESSAGE
                source.AddHook(WndProc);

                s_msgWnd = source.Handle;
                Ui.Initialize(Raise);

                s_result = source.Handle.ToInt32();
                Log("message window 0x" + s_result.ToString("X8"));
                Ready.Set();

                app.Run();
            }
            catch (Exception ex)
            {
                Log("RunThread: " + ex);
                s_result = 0;
                Ready.Set();
            }
        }

        private static IntPtr WndProc(IntPtr hwnd, int msg, IntPtr wParam, IntPtr lParam, ref bool handled)
        {
            if (msg == Const.MsgGetRtf)
            {
                handled = true;
                try
                {
                    int id = wParam.ToInt32();
                    string path = Marshal.PtrToStringAnsi(lParam);
                    string rtf = Ui.GetRtf(id);
                    if (string.IsNullOrEmpty(path))
                        return new IntPtr(rtf != null ? rtf.Length : 0);
                    File.WriteAllText(path, rtf ?? string.Empty, new UTF8Encoding(false));
                    return new IntPtr((rtf != null ? Encoding.UTF8.GetByteCount(rtf) : 0) + 1);
                }
                catch (Exception ex)
                {
                    Log("WndProc GetRtf: " + ex);
                    return IntPtr.Zero;
                }
            }

            if (msg == Const.MsgDialog)
            {
                handled = true;
                try
                {
                    DialogRequest req = (DialogRequest)Marshal.PtrToStructure(
                        lParam, typeof(DialogRequest));
                    Ui.ShowDialog(ref req);
                    Marshal.StructureToPtr(req, lParam, false);
                    return new IntPtr(1);
                }
                catch (Exception ex)
                {
                    Log("WndProc Dialog: " + ex);
                    return IntPtr.Zero;
                }
            }

            if (msg == Const.MsgWork)
            {
                handled = true;
                return BinWork.Handle(lParam);
            }

            if (msg != Const.MsgCommand)
                return IntPtr.Zero;

            handled = true;
            bool freed = false;
            try
            {
                BridgeCommand cmd = (BridgeCommand)Marshal.PtrToStructure(lParam, typeof(BridgeCommand));
                NativeMethods.GlobalFree(lParam);
                freed = true;
                Text.Utf8Mode = cmd.Utf8Mode != 0;
                Ui.Handle(cmd);
            }
            catch (Exception ex)
            {
                Log("WndProc: " + ex);
                if (!freed)
                {
                    try { NativeMethods.GlobalFree(lParam); }
                    catch { }
                }
            }
            return IntPtr.Zero;
        }

        internal static void Raise(int bridgeId, int eventId, int arg, string text)
        {
            EventCallback cb = s_callback;
            if (cb == null)
                return;

            IntPtr p = IntPtr.Zero;
            try
            {
                if (!string.IsNullOrEmpty(text))
                {
                    byte[] b = Encoding.UTF8.GetBytes(text);
                    p = Marshal.AllocHGlobal(b.Length + 1);
                    Marshal.Copy(b, 0, p, b.Length);
                    Marshal.WriteByte(p, b.Length, 0);
                }
                cb(bridgeId, eventId, arg, p);
            }
            catch (Exception ex)
            {
                Log("Raise: " + ex);
            }
            finally
            {
                if (p != IntPtr.Zero)
                    Marshal.FreeHGlobal(p);
            }
        }

        internal static void Log(string message)
        {
            try
            {
                string path = Path.Combine(Path.GetTempPath(), "ELanguageWPF-managed.log");
                File.AppendAllText(path,
                    DateTime.Now.ToString("HH:mm:ss.fff") + " " + message + Environment.NewLine,
                    Encoding.UTF8);
            }
            catch { }
        }
    }
}
