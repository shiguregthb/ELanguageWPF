using System;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

namespace ELanguageWPF
{
    // zlib 压缩/解压 + 正则替换。数据通过指针直传，不经过 4KB 桥接文本，
    // 10-20MB 文本也能直接处理；计算放在后台线程，WPF UI 不会被卡住。
    internal static class BinWork
    {
        [StructLayout(LayoutKind.Sequential, Pack = 1)]
        internal struct WorkRequest
        {
            public uint Size;
            public int Op;          // 1=zlib 压缩 2=zlib 解压 3=正则替换
            public int Result;      // 0=成功
            public int Count;       // 替换次数
            public int Utf8;
            public IntPtr InPtr;
            public int InSize;
            public IntPtr PatPtr;
            public int PatSize;
            public IntPtr RepPtr;
            public int RepSize;
            public IntPtr OutPtr;
            public int OutSize;
            public IntPtr Done;
            public int TimeoutMs;
            public int RegexFlags;
            public IntPtr MethodPtr;
            public int MethodSize;
            public IntPtr CookiePtr;
            public int CookieSize;
            public IntPtr UaPtr;
            public int UaSize;
            [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
            public byte[] Error;
        }

        [DllImport("kernel32.dll")]
        private static extern IntPtr LocalAlloc(uint flags, UIntPtr bytes);
        [DllImport("kernel32.dll")]
        private static extern bool SetEvent(IntPtr handle);

        private const uint LMEM_FIXED = 0x0000;

        private static void LogLine(string msg)
        {
            try
            {
                string path = Path.Combine(Path.GetTempPath(), "elwp-binwork.log");
                File.AppendAllText(path, DateTime.Now.ToString("HH:mm:ss.fff ") + msg + Environment.NewLine);
            }
            catch { }
        }

        internal static IntPtr Handle(IntPtr lParam)
        {
            try
            {
                int nativeSize = Marshal.ReadInt32(lParam, 0);
                int managedSize = Marshal.SizeOf(typeof(WorkRequest));
                if (nativeSize != managedSize)
                {
                    // .fne 与 Core.dll 版本不一致：直接回错误，避免阻塞/乱读内存。
                    string msg = "Core.dll 与 .fne 版本不一致（native=" + nativeSize +
                                 ", managed=" + managedSize + "），请两个文件一起更新并重启易语言";
                    Bridge.Log("binwork: " + msg);
                    int done = Marshal.ReadInt32(lParam, 52);
                    Marshal.WriteInt32(lParam, 8, 1);
                    byte[] b = Encoding.UTF8.GetBytes(msg);
                    int n = Math.Min(b.Length, 200);
                    for (int i = 0; i < n; i++)
                        Marshal.WriteByte(lParam, 64 + i, b[i]);
                    Marshal.WriteByte(lParam, 64 + n, 0);
                    if (done != 0)
                    {
                        try { SetEvent(new IntPtr(done)); } catch { }
                    }
                    return new IntPtr(1);
                }

                Bridge.Log("binwork: msg op=" + Marshal.ReadInt32(lParam, 4) +
                           " in=" + Marshal.ReadInt32(lParam, 24));
                object boxed = Marshal.PtrToStructure(lParam, typeof(WorkRequest));
                WorkRequest req = (WorkRequest)boxed;
                LogLine("START op=" + req.Op + " in=" + req.InSize + " pat=" + req.PatSize + " rep=" + req.RepSize + " utf8=" + req.Utf8 + " size=" + req.Size);
                byte[] output = null;
                int count = 0;
                string error = null;
                try
                {
                    Run(ref req, ref output, ref count, ref error);
                }
                catch (Exception ex)
                {
                    error = ex.GetType().Name + ": " + ex.Message;
                    output = null;
                    LogLine("EX " + ex);
                    Bridge.Log("binwork: " + error);
                }
                Finish(ref req, lParam, output, count, error);
                LogLine("END op=" + req.Op + " result=" + req.Result + " out=" + req.OutSize + " count=" + req.Count + " err=" + (error == null ? "" : error));
                return new IntPtr(1);
            }
            catch (Exception ex)
            {
                Bridge.Log("binwork handle: " + ex);
                return IntPtr.Zero;
            }
        }

        private static void Run(ref WorkRequest req, ref byte[] output, ref int count, ref string error)
        {
            if (req.InSize < 0 || req.InSize > 512 * 1024 * 1024)
                throw new InvalidOperationException("输入大小异常");

            byte[] input = new byte[req.InSize];
            if (req.InSize > 0 && req.InPtr != IntPtr.Zero)
                Marshal.Copy(req.InPtr, input, 0, req.InSize);

            switch (req.Op)
            {
            case 1:
                output = ZlibCompress(input);
                break;
            case 2:
                output = ZlibUncompress(input);
                break;
            case 3:
            {
                Encoding enc = Encoding.GetEncoding(req.Utf8 != 0 ? 65001 : 936);
                string text = enc.GetString(input);
                string pattern = DecodeText(enc, req.PatPtr, req.PatSize);
                string replacement = DecodeText(enc, req.RepPtr, req.RepSize);
                int replaced = 0;
                string result = RegexReplaceText(text, pattern, replacement, req.RegexFlags, out replaced);
                count = replaced;
                output = enc.GetBytes(result);
                break;
            }
            case 5:
            {
                Encoding enc = Encoding.GetEncoding(req.Utf8 != 0 ? 65001 : 936);
                string text = enc.GetString(input);
                string pattern = DecodeText(enc, req.PatPtr, req.PatSize);
                string group = DecodeText(enc, req.RepPtr, req.RepSize);
                int hits = 0;
                string result = RegexExtractText(text, pattern, group, req.RegexFlags, out hits);
                count = hits;
                output = enc.GetBytes(result);
                break;
            }
            case 4:
            {
                Encoding enc = Encoding.GetEncoding(req.Utf8 != 0 ? 65001 : 936);
                string url = DecodeText(enc, req.InPtr, req.InSize);
                string headers = DecodeText(enc, req.PatPtr, req.PatSize);
                string method = DecodeText(enc, req.MethodPtr, req.MethodSize);
                string body = DecodeText(enc, req.RepPtr, req.RepSize);
                string cookie = DecodeText(enc, req.CookiePtr, req.CookieSize);
                string ua = DecodeText(enc, req.UaPtr, req.UaSize);
                int status = 0;
                output = HttpRequest(url, method, headers, body, cookie, ua, req.TimeoutMs, out status);
                count = status;
                break;
            }
            case 6:
            {
                Encoding enc = Encoding.GetEncoding(req.Utf8 != 0 ? 65001 : 936);
                string url = DecodeText(enc, req.InPtr, req.InSize);
                int bridgeId = req.PatPtr != IntPtr.Zero ? Marshal.ReadInt32(req.PatPtr) : 0;
                output = Flash.ReadResourceBytes(bridgeId, url);
                if (output == null)
                    error = "资源未缓存（先加载/替换该 URL）";
                break;
            }
            default:
                error = "未知操作: " + req.Op;
                break;
            }
            if (output == null && error == null)
                error = "处理失败（输出为空）";
        }

        private static string DecodeText(Encoding enc, IntPtr ptr, int size)
        {
            if (ptr == IntPtr.Zero || size <= 0)
                return "";
            byte[] b = new byte[size];
            Marshal.Copy(ptr, b, 0, size);
            return enc.GetString(b);
        }

        private static void Finish(ref WorkRequest req, IntPtr lParam, byte[] output, int count, string error)
        {
            try
            {
                req.Count = count;
                req.OutPtr = IntPtr.Zero;
                req.OutSize = 0;

                if (error == null && output != null)
                {
                    IntPtr mem = LocalAlloc(LMEM_FIXED, (UIntPtr)output.Length);
                    if (mem == IntPtr.Zero)
                    {
                        error = "分配输出内存失败";
                    }
                    else
                    {
                        Marshal.Copy(output, 0, mem, output.Length);
                        req.OutPtr = mem;
                        req.OutSize = output.Length;
                    }
                }

                req.Result = error == null ? 0 : 1;
                byte[] err = Encoding.UTF8.GetBytes(error ?? "");
                if (err.Length > 510)
                    err = Encoding.UTF8.GetBytes((error ?? "").Substring(0, 200));
                req.Error = new byte[512];
                Array.Copy(err, req.Error, Math.Min(err.Length, req.Error.Length - 1));

                Marshal.StructureToPtr(req, lParam, false);
            }
            catch (Exception ex)
            {
                Bridge.Log("binwork finish: " + ex);
                try
                {
                    Marshal.WriteInt32(lParam, 8, 1);   // Result = 1
                }
                catch { }
            }
            finally
            {
                if (req.Done != IntPtr.Zero)
                {
                    try { SetEvent(req.Done); }
                    catch { }
                }
            }
        }

        internal static byte[] ZlibCompress(byte[] input)
        {
            using (MemoryStream ms = new MemoryStream(input.Length / 2 + 1024))
            {
                ms.WriteByte(0x78);
                ms.WriteByte(0x9C);
                using (DeflateStream ds = new DeflateStream(ms, CompressionLevel.Fastest, true))
                    ds.Write(input, 0, input.Length);
                uint adler = Adler32(input);
                ms.WriteByte((byte)(adler >> 24));
                ms.WriteByte((byte)(adler >> 16));
                ms.WriteByte((byte)(adler >> 8));
                ms.WriteByte((byte)adler);
                return ms.ToArray();
            }
        }

        internal static byte[] ZlibUncompress(byte[] input)
        {
            if (input == null || input.Length == 0)
                throw new InvalidOperationException("输入为空");

            // 有些游戏资源（如洛克王国 res.17roco.qq.com/conf/*.config）是
            // “几字节自定义头 + 标准 zlib 流”，头长度不固定（Angel.config 是 7 字节）。
            // 所以先按 0 偏移试，再在前 64 字节里找合法压缩头，用 adler32 校验防止误判。
            int limit = Math.Min(64, input.Length - 6);
            for (int off = 0; off <= limit; off++)
            {
                if (off > 0 && !LooksCompressed(input, off))
                    continue;
                try
                {
                    return DecompressAt(input, off);
                }
                catch
                {
                    // 继续找下一个头
                }
            }

            throw new InvalidOperationException(
                "不是 zlib / gzip / 裸 deflate（头 8 字节 " + Hex(input, 8) +
                "；前 64 字节内也没有通过校验的压缩头）");
        }

        private static bool IsZlibHeader(byte[] d, int off)
        {
            if (off + 2 > d.Length)
                return false;
            int cmf = d[off];
            int flg = d[off + 1];
            if ((cmf & 0x0F) != 8)             // CM 必须是 deflate
                return false;
            return ((cmf << 8) | flg) % 31 == 0;
        }

        private static bool LooksCompressed(byte[] d, int off)
        {
            if (off + 2 > d.Length)
                return false;
            if (d[off] == 0x1F && d[off + 1] == 0x8B)
                return true;
            return IsZlibHeader(d, off);
        }

        private static byte[] DecompressAt(byte[] input, int off)
        {
            // gzip
            if (input.Length - off >= 2 && input[off] == 0x1F && input[off + 1] == 0x8B)
            {
                using (MemoryStream ms = new MemoryStream(input, off, input.Length - off))
                using (GZipStream gz = new GZipStream(ms, CompressionMode.Decompress))
                    return ReadAll(gz);
            }

            if (IsZlibHeader(input, off))
            {
                int hdr = 2;
                if ((input[off + 1] & 0x20) != 0)
                    hdr += 4;                  // 预设字典
                int start = off + hdr;
                int end = input.Length;
                if (end - start <= 4)
                    throw new InvalidDataException("zlib 数据过短");

                byte[] body = Inflate(input, start, end - start - 4);
                uint expect = ((uint)input[end - 4] << 24) | ((uint)input[end - 3] << 16) |
                              ((uint)input[end - 2] << 8) | input[end - 1];
                if (Adler32(body) != expect)
                {
                    // 有的资源在 zlib 流后面还跟了尾部数据，末尾 4 字节就不是 adler；
                    // 只要解出来的内容够大就接受，避免整段解压失败。
                    if (body.Length < 4096)
                        throw new InvalidDataException("adler32 校验失败（该偏移不是 zlib 流）");
                }
                return body;
            }

            if (off == 0)
                return Inflate(input, 0, input.Length);   // 裸 deflate 兜底

            throw new InvalidDataException("未知压缩头");
        }

        private static byte[] Inflate(byte[] data, int offset, int count)
        {
            using (MemoryStream ms = new MemoryStream(data, offset, count))
            using (DeflateStream ds = new DeflateStream(ms, CompressionMode.Decompress))
                return ReadAll(ds);
        }

        private static string Hex(byte[] data, int count)
        {
            int n = Math.Min(count, data == null ? 0 : data.Length);
            StringBuilder sb = new StringBuilder();
            for (int i = 0; i < n; i++)
            {
                if (i > 0) sb.Append(' ');
                sb.Append(data[i].ToString("X2"));
            }
            return sb.ToString();
        }

        private static byte[] HttpRequest(string url, string method, string headers, string body,
                                          string cookie, string userAgent, int timeoutMs, out int status)
        {
            status = 0;
            if (string.IsNullOrEmpty(url))
                throw new InvalidOperationException("网址为空");
            if (timeoutMs <= 0)
                timeoutMs = 30000;
            if (string.IsNullOrEmpty(method))
                method = "GET";
            method = method.Trim().ToUpperInvariant();
            if (method.Length == 0 || method.IndexOf(' ') >= 0)
                throw new InvalidOperationException("方法无效");

            try { ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12; }
            catch { }

            HttpWebRequest req = (HttpWebRequest)WebRequest.Create(url);
            req.Method = method;
            req.UserAgent = string.IsNullOrEmpty(userAgent)
                ? "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/124.0.0.0 Safari/537.36"
                : userAgent;
            req.Accept = "text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8";
            req.Headers["Accept-Language"] = "zh-CN,zh;q=0.9,en;q=0.8";
            req.AutomaticDecompression = DecompressionMethods.GZip | DecompressionMethods.Deflate;
            req.AllowAutoRedirect = true;
            req.KeepAlive = true;
            req.Timeout = timeoutMs;
            req.ReadWriteTimeout = timeoutMs;

            byte[] bodyBytes = string.IsNullOrEmpty(body) ? null : Encoding.UTF8.GetBytes(body);
            string contentType = null;
            string cookieHeader = null;

            if (!string.IsNullOrEmpty(headers))
            {
                foreach (string raw in headers.Replace("\r", "").Split('\n'))
                {
                    string line = raw.Trim();
                    if (line.Length == 0)
                        continue;
                    int colon = line.IndexOf(':');
                    if (colon <= 0)
                        continue;
                    string name = line.Substring(0, colon).Trim();
                    string value = line.Substring(colon + 1).Trim();
                    if (name.Equals("User-Agent", StringComparison.OrdinalIgnoreCase)) { req.UserAgent = value; continue; }
                    if (name.Equals("Accept", StringComparison.OrdinalIgnoreCase)) { req.Accept = value; continue; }
                    if (name.Equals("Referer", StringComparison.OrdinalIgnoreCase)) { req.Referer = value; continue; }
                    if (name.Equals("Content-Type", StringComparison.OrdinalIgnoreCase)) { contentType = value; continue; }
                    if (name.Equals("Cookie", StringComparison.OrdinalIgnoreCase)) { cookieHeader = value; continue; }
                    if (name.Equals("Host", StringComparison.OrdinalIgnoreCase) ||
                        name.Equals("Content-Length", StringComparison.OrdinalIgnoreCase) ||
                        name.Equals("Connection", StringComparison.OrdinalIgnoreCase) ||
                        name.Equals("Transfer-Encoding", StringComparison.OrdinalIgnoreCase))
                        continue;
                    try { req.Headers[name] = value; } catch { }
                }
            }

            // Cookie 参数优先于请求头里的 Cookie；两者都走 CookieContainer，
            // 这样 302 跳转时也能继续带上。
            if (!string.IsNullOrEmpty(cookie))
                cookieHeader = cookie;
            if (!string.IsNullOrEmpty(cookieHeader))
            {
                if (cookieHeader.StartsWith("Cookie:", StringComparison.OrdinalIgnoreCase))
                    cookieHeader = cookieHeader.Substring(7).Trim();
                try
                {
                    req.CookieContainer = new CookieContainer();
                    req.CookieContainer.SetCookies(new Uri(url), cookieHeader);
                }
                catch { }
            }

            if (bodyBytes != null)
            {
                req.ContentLength = bodyBytes.Length;
                if (string.IsNullOrEmpty(contentType))
                    contentType = "application/x-www-form-urlencoded; charset=UTF-8";
            }
            if (!string.IsNullOrEmpty(contentType))
                req.ContentType = contentType;

            if (bodyBytes != null)
            {
                using (Stream rs = req.GetRequestStream())
                    rs.Write(bodyBytes, 0, bodyBytes.Length);
            }

            try
            {
                using (HttpWebResponse resp = (HttpWebResponse)req.GetResponse())
                {
                    status = (int)resp.StatusCode;
                    using (Stream s = resp.GetResponseStream())
                        return ReadAll(s);
                }
            }
            catch (WebException ex)
            {
                HttpWebResponse errResp = ex.Response as HttpWebResponse;
                if (errResp != null)
                {
                    status = (int)errResp.StatusCode;
                    using (Stream s = errResp.GetResponseStream())
                        return ReadAll(s);   // 4xx/5xx 也返回错误页，状态码从 取网页状态 看
                }
                throw new InvalidOperationException(ex.Message + " (" + ex.Status + ")");
            }
        }

        private static byte[] ReadAll(Stream stream)
        {
            using (MemoryStream ms = new MemoryStream())
            {
                byte[] buf = new byte[65536];
                int n;
                while ((n = stream.Read(buf, 0, buf.Length)) > 0)
                    ms.Write(buf, 0, n);
                return ms.ToArray();
            }
        }

        private static Regex BuildRegex(string pattern, int flags)
        {
            RegexOptions o = RegexOptions.Compiled;
            if ((flags & 1) != 0) o |= RegexOptions.IgnoreCase;
            if ((flags & 2) != 0) o |= RegexOptions.Multiline;
            if ((flags & 4) != 0) o |= RegexOptions.Singleline;
            if ((flags & 8) != 0) o |= RegexOptions.IgnorePatternWhitespace;
            return new Regex(pattern ?? "", o, TimeSpan.FromSeconds(120));
        }
        internal static string RegexReplaceText(string text, string pattern, string replacement, int flags, out int count)
        {
            if (pattern == null)
                throw new ArgumentNullException("pattern");
            Regex rx = BuildRegex(pattern, flags);
            int n = 0;
            string result = rx.Replace(text ?? "", delegate(Match m)
            {
                n++;
                return m.Result(replacement ?? "");
            });
            count = n;
            return result;
        }

        internal static string RegexExtractText(string text, string pattern, string group, int flags, out int count)
        {
            if (pattern == null)
                throw new ArgumentNullException("pattern");
            Regex rx = BuildRegex(pattern, flags);
            StringBuilder sb = new StringBuilder();
            int n = 0;
            foreach (Match m in rx.Matches(text ?? ""))
            {
                string v;
                if (string.IsNullOrEmpty(group))
                {
                    v = m.Value;
                }
                else
                {
                    int gi;
                    if (int.TryParse(group, out gi))
                        v = (gi >= 0 && gi < m.Groups.Count) ? m.Groups[gi].Value : "";
                    else
                        v = m.Groups[group].Success ? m.Groups[group].Value : "";
                }
                if (n > 0)
                    sb.Append("\r\n");
                sb.Append(v);
                n++;
            }
            count = n;
            return sb.ToString();
        }
        private static uint Adler32(byte[] data)
        {
            uint a = 1;
            uint b = 0;
            for (int i = 0; i < data.Length; i++)
            {
                a += data[i];
                if (a >= 65521) a -= 65521;
                b += a;
                if (b >= 65521) b -= 65521;
            }
            return (b << 16) | a;
        }
    }
}
