using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Text;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace ELanguageWPF
{
    // 统一动画解码：GIF / APNG / GAF（基础图集动画）。
    // B11、B12 以及后续组件共用，避免每个组件各写一套。
    internal sealed class AnimatedImage
    {
        public readonly List<BitmapSource> Frames = new List<BitmapSource>();
        public TimeSpan FrameDelay = TimeSpan.FromMilliseconds(100);
        public string Error;

        public bool IsAnimated { get { return Frames.Count > 1; } }

        public static AnimatedImage Load(string path)
        {
            return Load(path, null);
        }

        public static AnimatedImage Load(string path, string animName)
        {
            AnimatedImage result = new AnimatedImage();
            try
            {
                if (string.IsNullOrEmpty(path) || !File.Exists(path))
                {
                    result.Error = "file not found";
                    return result;
                }
                string ext = Path.GetExtension(path).ToLowerInvariant();
                byte[] head = new byte[4];
                using (FileStream fs = File.OpenRead(path))
                    fs.Read(head, 0, head.Length);
                bool isGaf = head[0] == (byte)'F' && head[1] == (byte)'A' && head[2] == (byte)'G';
                bool isGafCompressed = head[0] == (byte)'C' && head[1] == (byte)'A' && head[2] == (byte)'G';
                if (isGafCompressed)
                {
                    result.Error = "压缩 GAF（CAG）暂不支持，请用 GAF Converter 导出未压缩 .gaf";
                    return result;
                }
                if (isGaf)
                    return GafDecoder.Decode(path, animName);
                if (ext == ".gif")
                {
                    GifBitmapDecoder dec = new GifBitmapDecoder(new Uri(path, UriKind.Absolute),
                        BitmapCreateOptions.PreservePixelFormat, BitmapCacheOption.OnLoad);
                    foreach (BitmapFrame f in dec.Frames)
                        result.Frames.Add(f);
                    if (result.Frames.Count == 0)
                        result.Error = "empty gif";
                    return result;
                }
                if (ext == ".png")
                {
                    AnimatedImage apng = DecodeApng(path);
                    if (apng != null && apng.Frames.Count > 0)
                        return apng;
                }
                if (ext == ".gaf")
                    return GafDecoder.Decode(path);
                // 普通静态图
                BitmapImage bmp = new BitmapImage();
                bmp.BeginInit();
                bmp.UriSource = new Uri(path, UriKind.Absolute);
                bmp.CacheOption = BitmapCacheOption.OnLoad;
                bmp.EndInit();
                bmp.Freeze();
                result.Frames.Add(bmp);
                return result;
            }
            catch (Exception ex)
            {
                result.Error = ex.Message;
                return result;
            }
        }

        private static AnimatedImage DecodeApng(string path)
        {
            byte[] data = File.ReadAllBytes(path);
            if (data.Length < 8 || data[0] != 0x89 || data[1] != 0x50 || data[2] != 0x4E || data[3] != 0x47)
                return null;
            int pos = 8;
            int width = 0, height = 0, bitDepth = 8, colorType = 6;
            bool hasActl = false;
            List<byte[]> idat = new List<byte[]>();
            List<byte[]> palette = new List<byte[]>();
            List<byte[]> transparency = new List<byte[]>();

            List<ApngFrame> frames = new List<ApngFrame>();
            ApngFrame current = null;
            while (pos + 8 <= data.Length)
            {
                int len = ReadInt32(data, pos);
                string type = Encoding.ASCII.GetString(data, pos + 4, 4);
                int dataPos = pos + 8;
                if (len < 0 || dataPos + len + 4 > data.Length)
                    break;
                if (type == "IHDR")
                {
                    width = ReadInt32(data, dataPos);
                    height = ReadInt32(data, dataPos + 4);
                    bitDepth = data[dataPos + 8];
                    colorType = data[dataPos + 9];
                }
                else if (type == "acTL")
                {
                    hasActl = true;
                }
                else if (type == "PLTE")
                {
                    byte[] p = new byte[len];
                    Buffer.BlockCopy(data, dataPos, p, 0, len);
                    palette.Add(p);
                }
                else if (type == "tRNS")
                {
                    byte[] t = new byte[len];
                    Buffer.BlockCopy(data, dataPos, t, 0, len);
                    transparency.Add(t);
                }
                else if (type == "IDAT")
                {
                    byte[] id = new byte[len];
                    Buffer.BlockCopy(data, dataPos, id, 0, len);
                    idat.Add(id);
                }
                else if (type == "fcTL")
                {
                    ApngFrame f = new ApngFrame();
                    f.Width = ReadInt32(data, dataPos + 4);
                    f.Height = ReadInt32(data, dataPos + 8);
                    f.X = ReadInt32(data, dataPos + 12);
                    f.Y = ReadInt32(data, dataPos + 16);
                    int num = ReadUInt16(data, dataPos + 20);
                    int den = ReadUInt16(data, dataPos + 22);
                    f.DelayMs = den == 0 ? 100 : (num * 1000.0 / den);
                    f.Dispose = data[dataPos + 24];
                    f.Blend = data[dataPos + 25];
                    frames.Add(f);
                    current = f;
                }
                else if (type == "fdAT" && current != null)
                {
                    int n = len - 4;
                    if (n > 0)
                    {
                        byte[] part = new byte[n];
                        Buffer.BlockCopy(data, dataPos + 4, part, 0, n);
                        current.Data.Add(part);
                    }
                }
                else if (type == "IEND")
                {
                    break;
                }
                pos = dataPos + len + 4;
            }
            if (!hasActl || frames.Count == 0 || width <= 0 || height <= 0)
                return null;
            // 首帧使用 IDAT（如果 fcTL 在 IDAT 之前）
            if (frames[0].Data.Count == 0 && idat.Count > 0)
                frames[0].Data.AddRange(idat);

            byte[] canvas = new byte[width * height * 4];
            byte[] previous = null;
            AnimatedImage result = new AnimatedImage();
            result.FrameDelay = TimeSpan.FromMilliseconds(Math.Max(20, frames[0].DelayMs));

            foreach (ApngFrame f in frames)
            {
                if (f.Data.Count == 0)
                    continue;
                BitmapSource sub = DecodePngFrame(f, bitDepth, colorType, palette, transparency);
                if (sub == null)
                    continue;
                if (f.Dispose == 2 && previous == null)
                    previous = (byte[])canvas.Clone();
                Composite(canvas, width, height, sub, f.X, f.Y, f.Blend == 0);
                BitmapSource composed = BitmapSource.Create(width, height, 96, 96,
                    PixelFormats.Bgra32, null, canvas, width * 4);
                composed.Freeze();
                result.Frames.Add(composed);
                if (f.Dispose == 1)
                {
                    ClearRect(canvas, width, height, f.X, f.Y, f.Width, f.Height);
                }
                else if (f.Dispose == 2 && previous != null)
                {
                    Buffer.BlockCopy(previous, 0, canvas, 0, canvas.Length);
                    previous = null;
                }
            }
            if (result.Frames.Count == 0)
                return null;
            return result;
        }

        private sealed class ApngFrame
        {
            public int Width, Height, X, Y;
            public double DelayMs = 100;
            public byte Dispose, Blend;
            public List<byte[]> Data = new List<byte[]>();
        }

        private static BitmapSource DecodePngFrame(ApngFrame f, int bitDepth, int colorType,
                                                   List<byte[]> palette, List<byte[]> transparency)
        {
            using (MemoryStream ms = new MemoryStream())
            {
                ms.Write(new byte[] { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A }, 0, 8);
                byte[] ihdr = new byte[13];
                WriteInt32(ihdr, 0, f.Width);
                WriteInt32(ihdr, 4, f.Height);
                ihdr[8] = (byte)bitDepth;
                ihdr[9] = (byte)colorType;
                ihdr[10] = 0;
                ihdr[11] = 0;
                ihdr[12] = 0;
                WriteChunk(ms, "IHDR", ihdr);
                foreach (byte[] p in palette)
                    WriteChunk(ms, "PLTE", p);
                foreach (byte[] t in transparency)
                    WriteChunk(ms, "tRNS", t);
                using (MemoryStream z = new MemoryStream())
                {
                    foreach (byte[] part in f.Data)
                        z.Write(part, 0, part.Length);
                    WriteChunk(ms, "IDAT", z.ToArray());
                }
                WriteChunk(ms, "IEND", new byte[0]);
                ms.Position = 0;
                PngBitmapDecoder dec = new PngBitmapDecoder(ms, BitmapCreateOptions.PreservePixelFormat,
                                                             BitmapCacheOption.OnLoad);
                return dec.Frames.Count > 0 ? dec.Frames[0] : null;
            }
        }

        private static void Composite(byte[] canvas, int cw, int ch, BitmapSource src,
                                      int ox, int oy, bool replace)
        {
            BitmapSource bgra = src;
            if (bgra.Format != PixelFormats.Bgra32)
                bgra = new FormatConvertedBitmap(src, PixelFormats.Bgra32, null, 0);
            int sw = bgra.PixelWidth, sh = bgra.PixelHeight;
            byte[] pixels = new byte[sw * sh * 4];
            bgra.CopyPixels(pixels, sw * 4, 0);
            for (int y = 0; y < sh; y++)
            {
                int cy = oy + y;
                if (cy < 0 || cy >= ch) continue;
                for (int x = 0; x < sw; x++)
                {
                    int cx = ox + x;
                    if (cx < 0 || cx >= cw) continue;
                    int si = (y * sw + x) * 4;
                    int di = (cy * cw + cx) * 4;
                    byte sa = pixels[si + 3];
                    if (replace || sa == 255)
                    {
                        canvas[di] = pixels[si];
                        canvas[di + 1] = pixels[si + 1];
                        canvas[di + 2] = pixels[si + 2];
                        canvas[di + 3] = sa;
                    }
                    else if (sa > 0)
                    {
                        int a = sa;
                        int inv = 255 - a;
                        canvas[di] = (byte)((pixels[si] * a + canvas[di] * inv) / 255);
                        canvas[di + 1] = (byte)((pixels[si + 1] * a + canvas[di + 1] * inv) / 255);
                        canvas[di + 2] = (byte)((pixels[si + 2] * a + canvas[di + 2] * inv) / 255);
                        canvas[di + 3] = (byte)Math.Min(255, a + canvas[di + 3] * inv / 255);
                    }
                }
            }
        }

        private static void ClearRect(byte[] canvas, int cw, int ch, int x, int y, int w, int h)
        {
            for (int yy = y; yy < y + h; yy++)
            {
                if (yy < 0 || yy >= ch) continue;
                for (int xx = x; xx < x + w; xx++)
                {
                    if (xx < 0 || xx >= cw) continue;
                    int i = (yy * cw + xx) * 4;
                    canvas[i] = canvas[i + 1] = canvas[i + 2] = canvas[i + 3] = 0;
                }
            }
        }

        private static void WriteChunk(Stream s, string type, byte[] data)
        {
            byte[] len = new byte[4];
            WriteInt32(len, 0, data.Length);
            s.Write(len, 0, 4);
            byte[] t = Encoding.ASCII.GetBytes(type);
            s.Write(t, 0, 4);
            s.Write(data, 0, data.Length);
            uint crc = Crc32(t, data);
            byte[] c = new byte[4];
            WriteInt32(c, 0, (int)crc);
            s.Write(c, 0, 4);
        }

        private static uint[] s_crcTable;
        private static uint Crc32(byte[] type, byte[] data)
        {
            if (s_crcTable == null)
            {
                s_crcTable = new uint[256];
                for (uint n = 0; n < 256; n++)
                {
                    uint c = n;
                    for (int k = 0; k < 8; k++)
                        c = (c & 1) != 0 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                    s_crcTable[n] = c;
                }
            }
            uint crc = 0xFFFFFFFFu;
            foreach (byte b in type) crc = s_crcTable[(crc ^ b) & 0xFF] ^ (crc >> 8);
            foreach (byte b in data) crc = s_crcTable[(crc ^ b) & 0xFF] ^ (crc >> 8);
            return crc ^ 0xFFFFFFFFu;
        }

        private static int ReadInt32(byte[] b, int p)
        {
            return b[p] << 24 | b[p + 1] << 16 | b[p + 2] << 8 | b[p + 3];
        }
        private static int ReadUInt16(byte[] b, int p)
        {
            return b[p] << 8 | b[p + 1];
        }
        private static void WriteInt32(byte[] b, int p, int v)
        {
            b[p] = (byte)(v >> 24); b[p + 1] = (byte)(v >> 16);
            b[p + 2] = (byte)(v >> 8); b[p + 3] = (byte)v;
        }
    }
}
