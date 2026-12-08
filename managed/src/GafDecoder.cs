using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace ELanguageWPF
{
    // GAF（gafmedia）基础解码：贴图集 + 帧变化 + 叠加矩阵/透明度。
    // 支持 v4/v5 的 atlas/atlas2/atlas3、stage/timeline、objects、frames；
    // 蒙版、滤镜、嵌套 timeline 不渲染（后续可扩展）。
    internal static class GafDecoder
    {
        private sealed class AtlasElement
        {
            public double PivotX, PivotY;
            public double TopLeftX, TopLeftY;
            public double Width, Height;
            public int AtlasId;
            public int ElementId;
        }
        private sealed class AtlasSource
        {
            public int Id;
            public string Path;
        }
        private sealed class ObjectInfo
        {
            public int ObjectId;
            public int RegionId;
        }
        private sealed class Change
        {
            public int ObjectId;
            public int ZIndex;
            public double Alpha;
            public double A, B, C, D, Tx, Ty;
        }
        private sealed class GafFrame
        {
            public List<Change> Changes = new List<Change>();
        }

        public static AnimatedImage Decode(string path)
        {
            AnimatedImage result = new AnimatedImage();
            try
            {
                using (BinaryReader r = new BinaryReader(File.OpenRead(path), Encoding.UTF8))
                {
                    byte[] sig = r.ReadBytes(4);
                    if (sig.Length != 4 || sig[0] != 'F' || sig[1] != 'A' || sig[2] != 'G')
                    {
                        result.Error = "not a GAF file";
                        return result;
                    }
                    int verMinor = r.ReadByte();
                    int verMajor = r.ReadByte();
                    r.ReadInt32(); // length
                    ReadScale(r);
                    ReadScale(r);

                    List<AtlasElement> elements = new List<AtlasElement>();
                    List<AtlasSource> sources = new List<AtlasSource>();
                    List<ObjectInfo> objects = new List<ObjectInfo>();
                    List<GafFrame> frames = new List<GafFrame>();
                    int stageW = 0, stageH = 0, fps = 24;
                    double timelineW = 0, timelineH = 0;

                    while (r.BaseStream.Position + 6 <= r.BaseStream.Length)
                    {
                        long tagStart = r.BaseStream.Position;
                        short tag = r.ReadInt16();
                        int length = r.ReadInt32();
                        if (tag == 0) break;
                        long end = tagStart + 6 + length;
                        if (end > r.BaseStream.Length) end = r.BaseStream.Length;
                        if (tag == 1 || tag == 2 || tag == 8 || tag == 15)
                            ReadAtlas(r, tag, elements, sources);
                        else if (tag == 9)
                        {
                            fps = r.ReadByte();
                            r.ReadInt32();
                            stageW = r.ReadUInt16();
                            stageH = r.ReadUInt16();
                        }
                        else if (tag == 13)
                        {
                            r.ReadInt32(); // id
                            r.ReadInt32(); // frameCount
                            timelineW = r.ReadSingle();
                            timelineH = r.ReadSingle();
                            r.ReadSingle(); r.ReadSingle(); // pivot
                        }
                        else if (tag == 3 || tag == 10)
                            ReadObjects(r, tag, objects);
                        else if (tag == 4 || tag == 12)
                            ReadFrames(r, tag, frames);
                        r.BaseStream.Position = end;
                    }

                    int width = (int)Math.Max(timelineW, stageW);
                    int height = (int)Math.Max(timelineH, stageH);
                    if (width <= 0 || height <= 0)
                    {
                        result.Error = "GAF stage size missing";
                        return result;
                    }

                    Dictionary<int, Change> state = new Dictionary<int, Change>();
                    foreach (GafFrame f in frames)
                    {
                        foreach (Change c in f.Changes)
                            state[c.ObjectId] = c;
                        DrawingVisual visual = new DrawingVisual();
                        using (DrawingContext dc = visual.RenderOpen())
                        {
                            List<Change> list = new List<Change>(state.Values);
                            list.Sort(delegate(Change a, Change b) { return a.ZIndex.CompareTo(b.ZIndex); });
                            foreach (Change c in list)
                            {
                                ObjectInfo oi = objects.Find(x => x.ObjectId == c.ObjectId);
                                int elId = oi != null ? oi.RegionId : c.ObjectId;
                                AtlasElement el = elements.Find(x => x.ElementId == elId);
                                if (el == null || el.Width <= 0 || el.Height <= 0)
                                    continue;
                                BitmapSource img = LoadAtlas(Path.GetDirectoryName(path),
                                                             sources, el);
                                if (img == null)
                                    continue;
                                Rect src = new Rect(el.TopLeftX, el.TopLeftY, el.Width, el.Height);
                                CroppedBitmap crop = new CroppedBitmap(img,
                                    new Int32Rect((int)Math.Round(src.X), (int)Math.Round(src.Y),
                                                  (int)Math.Round(src.Width), (int)Math.Round(src.Height)));
                                Matrix m = new Matrix(c.A, c.B, c.C, c.D, c.Tx, c.Ty);
                                dc.PushTransform(new MatrixTransform(m));
                                dc.PushOpacity(Math.Max(0, Math.Min(1, c.Alpha)));
                                dc.DrawImage(crop, new Rect(0, 0, crop.PixelWidth, crop.PixelHeight));
                                dc.Pop();
                                dc.Pop();
                            }
                        }
                        RenderTargetBitmap rtb = new RenderTargetBitmap(width, height, 96, 96,
                                                                       PixelFormats.Pbgra32);
                        rtb.Render(visual);
                        rtb.Freeze();
                        result.Frames.Add(rtb);
                    }
                    if (result.Frames.Count == 0)
                        result.Error = "GAF has no renderable frames";
                    result.FrameDelay = TimeSpan.FromMilliseconds(fps > 0 ? 1000.0 / fps : 100);
                }
            }
            catch (Exception ex)
            {
                result.Error = ex.Message;
            }
            return result;
        }

        private static void ReadScale(BinaryReader r)
        {
            int count = r.ReadInt32();
            for (int i = 0; i < count; i++) r.ReadSingle();
        }

        private static string ReadString(BinaryReader r)
        {
            ushort n = r.ReadUInt16();
            if (n == 0) return string.Empty;
            byte[] b = r.ReadBytes(n);
            return Encoding.UTF8.GetString(b);
        }

        private static void ReadAtlas(BinaryReader r, short tag, List<AtlasElement> elements,
                                      List<AtlasSource> sources)
        {
            r.ReadSingle(); // display scale
            int alCount = r.ReadByte();
            for (int i = 0; i < alCount; i++)
            {
                int id = r.ReadInt32();
                int slCount = r.ReadByte();
                for (int j = 0; j < slCount; j++)
                {
                    AtlasSource s = new AtlasSource();
                    s.Id = id;
                    s.Path = ReadString(r);
                    r.ReadSingle();
                    sources.Add(s);
                }
            }
            int elCount = r.ReadInt32();
            for (int i = 0; i < elCount; i++)
            {
                AtlasElement e = new AtlasElement();
                e.PivotX = r.ReadSingle();
                e.PivotY = r.ReadSingle();
                e.TopLeftX = r.ReadSingle();
                e.TopLeftY = r.ReadSingle();
                if (tag == 1 || tag == 2) r.ReadSingle(); // elScale
                e.Width = r.ReadSingle();
                e.Height = r.ReadSingle();
                e.AtlasId = r.ReadInt32();
                e.ElementId = r.ReadInt32();
                if (tag == 2)
                {
                    bool hasScale9 = r.ReadByte() != 0;
                    if (hasScale9) { r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); }
                }
                else if (tag == 15)
                {
                    bool hasScale9 = r.ReadByte() != 0;
                    if (hasScale9) { r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); }
                    r.ReadSingle(); // elScaleX
                    r.ReadSingle(); // elScaleY
                    r.ReadByte();   // rotation
                    ReadString(r);  // linkage
                }
                elements.Add(e);
            }
        }

        private static void ReadObjects(BinaryReader r, short tag, List<ObjectInfo> objects)
        {
            int n = r.ReadInt32();
            for (int i = 0; i < n; i++)
            {
                ObjectInfo o = new ObjectInfo();
                o.ObjectId = r.ReadInt32();
                o.RegionId = r.ReadInt32();
                if (tag != 3) r.ReadInt16();
                objects.Add(o);
            }
        }

        private static void ReadFrames(BinaryReader r, short tag, List<GafFrame> frames)
        {
            int n = r.ReadInt32();
            bool hasFlags = tag != 4;
            for (int i = 0; i < n; i++)
            {
                r.ReadInt32(); // frame number
                bool hasChanges = true, hasActions = false;
                if (hasFlags)
                {
                    hasChanges = r.ReadByte() != 0;
                    hasActions = r.ReadByte() != 0;
                }
                GafFrame f = new GafFrame();
                if (hasChanges)
                {
                    int changeCount = r.ReadInt32();
                    for (int j = 0; j < changeCount; j++)
                    {
                        bool hasColor = false, hasMask = false, hasEffect = false;
                        if (tag != 4)
                        {
                            hasColor = r.ReadByte() != 0;
                            hasMask = r.ReadByte() != 0;
                            hasEffect = r.ReadByte() != 0;
                        }
                        Change c = new Change();
                        c.ObjectId = r.ReadInt32();
                        c.ZIndex = r.ReadInt32();
                        c.Alpha = r.ReadSingle();
                        c.A = r.ReadSingle(); c.B = r.ReadSingle();
                        c.C = r.ReadSingle(); c.D = r.ReadSingle();
                        c.Tx = r.ReadSingle(); c.Ty = r.ReadSingle();
                        if (hasColor)
                            for (int k = 0; k < 7; k++) r.ReadSingle();
                        if (hasEffect)
                        {
                            int filterCount = r.ReadByte();
                            for (int k = 0; k < filterCount; k++)
                            {
                                int ft = r.ReadInt32();
                                if (ft == 0) { r.ReadInt32(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadByte(); r.ReadByte(); }
                                else if (ft == 1) { r.ReadSingle(); r.ReadSingle(); }
                                else if (ft == 2) { r.ReadInt32(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadByte(); r.ReadByte(); }
                                else if (ft == 6) { for (int q = 0; q < 20; q++) r.ReadSingle(); }
                                else break;
                            }
                        }
                        if (hasMask) r.ReadInt32();
                        f.Changes.Add(c);
                    }
                }
                if (hasActions && hasFlags)
                {
                    int actionCount = r.ReadInt32();
                    for (int j = 0; j < actionCount; j++)
                    {
                        r.ReadInt32(); // type
                        ReadString(r); // scope
                        int pcount = r.ReadInt32();
                        for (int k = 0; k < pcount; k++) ReadString(r);
                    }
                }
                frames.Add(f);
            }
        }

        private static BitmapSource LoadAtlas(string sourceDir, List<AtlasSource> sources,
                                               AtlasElement el)
        {
            AtlasSource s = sources.Find(x => x.Id == el.AtlasId) ?? (sources.Count > 0 ? sources[0] : null);
            if (s == null || string.IsNullOrEmpty(s.Path))
                return null;
            string p = s.Path.Replace('/', Path.DirectorySeparatorChar);
            if (!Path.IsPathRooted(p))
                p = Path.Combine(sourceDir ?? string.Empty, p);
            if (!File.Exists(p))
                return null;
            BitmapImage bmp = new BitmapImage();
            bmp.BeginInit();
            bmp.UriSource = new Uri(p, UriKind.Absolute);
            bmp.CacheOption = BitmapCacheOption.OnLoad;
            bmp.EndInit();
            bmp.Freeze();
            return bmp;
        }
    }
}
