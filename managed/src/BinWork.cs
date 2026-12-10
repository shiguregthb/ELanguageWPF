using System;
using System.IO;
using System.IO.Compression;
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
            [MarshalAs(UnmanagedType.ByValArray, SizeConst = 512)]
            public byte[] Error;
        }

        [DllImport("kernel32.dll")]
        private static extern IntPtr LocalAlloc(uint flags, UIntPtr bytes);
        [DllImport("kernel32.dll")]
        private static extern bool SetEvent(IntPtr handle);

        private const uint LMEM_FIXED = 0x0000;

        internal static IntPtr Handle(IntPtr lParam)
        {
            try
            {
                Bridge.Log("binwork: msg op=" + Marshal.ReadInt32(lParam, 4) +
                           " in=" + Marshal.ReadInt32(lParam, 24));
                object boxed = Marshal.PtrToStructure(lParam, typeof(WorkRequest));
                WorkRequest req = (WorkRequest)boxed;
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
                    Bridge.Log("binwork: " + error);
                }
                Finish(ref req, lParam, output, count, error);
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
                string result = RegexReplaceText(text, pattern, replacement, out replaced);
                count = replaced;
                output = enc.GetBytes(result);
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

            // gzip
            if (input.Length >= 2 && input[0] == 0x1F && input[1] == 0x8B)
            {
                using (MemoryStream ms = new MemoryStream(input))
                using (GZipStream gz = new GZipStream(ms, CompressionMode.Decompress))
                    return ReadAll(gz);
            }

            int offset = 0;
            int end = input.Length;
            bool zlib = false;
            if (input.Length >= 6)
            {
                int cmf = input[0];
                int flg = input[1];
                if ((cmf & 0x0F) == 8 && (((cmf << 8) | flg) % 31) == 0)
                {
                    offset = 2;
                    if ((flg & 0x20) != 0)
                        offset += 4;          // 预设字典
                    end = input.Length - 4;   // adler32
                    zlib = true;
                }
            }
            if (!zlib || end <= offset)
            {
                offset = 0;
                end = input.Length;           // 裸 deflate 兜底
            }

            using (MemoryStream ms = new MemoryStream(input, offset, end - offset))
            using (DeflateStream ds = new DeflateStream(ms, CompressionMode.Decompress))
                return ReadAll(ds);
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

        internal static string RegexReplaceText(string text, string pattern, string replacement, out int count)
        {
            if (pattern == null)
                throw new ArgumentNullException("pattern");
            Regex rx = new Regex(pattern, RegexOptions.Compiled, TimeSpan.FromSeconds(120));
            int n = 0;
            string result = rx.Replace(text ?? "", delegate(Match m)
            {
                n++;
                return m.Result(replacement ?? "");
            });
            count = n;
            return result;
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
