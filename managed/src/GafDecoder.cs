using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Text;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace ELanguageWPF
{
    // GAF（gafmedia）基础解码：贴图集 + 帧变化 + 叠加矩阵/透明度。
    // 支持 v4/v5 的 atlas/atlas2/atlas3、stage、objects、frames、嵌套 timeline（取帧数最多的可渲染 timeline）。
    // 蒙版、滤镜、嵌套 timeline 的完整组合暂不渲染。
    internal static class GafDecoder
    {
        private sealed class AtlasElement
        {
            public double PivotX, PivotY;
            public double TopLeftX, TopLeftY, Width, Height;
            public int AtlasId, ElementId;
        }
        private sealed class AtlasSource
        {
            public int Id;
            public string Path;
            public double ContentScale = 1.0;
        }
        private sealed class ObjectInfo
        {
            public int ObjectId, RegionId, Type;
        }
        private sealed class Change
        {
            public int ObjectId, ZIndex;
            public double Alpha;
            public double A, B, C, D, Tx, Ty;
        }
        private sealed class GafFrame
        {
            public List<Change> Changes = new List<Change>();
        }
        private sealed class Timeline
        {
            public int Id, FrameCount;
            public string Linkage;
            public double DisplayScale = 1.0;
            public double X, Y, W, H;
            public Dictionary<string, int[]> Sequences = new Dictionary<string, int[]>(StringComparer.OrdinalIgnoreCase);
            public List<AtlasElement> Elements = new List<AtlasElement>();
            public List<AtlasSource> Sources = new List<AtlasSource>();
            public List<ObjectInfo> Objects = new List<ObjectInfo>();
            public List<GafFrame> Frames = new List<GafFrame>();
        }

        public static AnimatedImage Decode(string path)
        {
            return Decode(path, null);
        }

        public static AnimatedImage Decode(string path, string animName)
        {
            AnimatedImage result = new AnimatedImage();
            try
            {
                using (BinaryReader r = new BinaryReader(File.OpenRead(path), Encoding.UTF8))
                {
                    byte[] sig = r.ReadBytes(4);
                    if (sig.Length != 4 || sig[0] != 'F' || sig[1] != 'A' || sig[2] != 'G')
                    {
                        result.Error = "不是 GAF 文件";
                        return result;
                    }
                    r.ReadByte(); // version minor
                    r.ReadByte(); // version major
                    r.ReadInt32();
                    ReadScale(r);
                    ReadScale(r);

                    List<AtlasElement> gElements = new List<AtlasElement>();
                    List<AtlasSource> gSources = new List<AtlasSource>();
                    List<ObjectInfo> gObjects = new List<ObjectInfo>();
                    List<GafFrame> gFrames = new List<GafFrame>();
                    List<Timeline> timelines = new List<Timeline>();
                    int stageW = 0, stageH = 0, fps = 24;
                    double gDisplayScale = 1.0;

                    while (r.BaseStream.Position + 6 <= r.BaseStream.Length)
                    {
                        long tagStart = r.BaseStream.Position;
                        short tag = r.ReadInt16();
                        int length = r.ReadInt32();
                        if (tag == 0) break;
                        long end = tagStart + 6 + length;
                        if (end > r.BaseStream.Length) end = r.BaseStream.Length;
                        if (tag == 9)
                        {
                            fps = r.ReadByte();
                            r.ReadInt32();
                            stageW = r.ReadUInt16();
                            stageH = r.ReadUInt16();
                        }
                        else if (tag == 13)
                            ParseTimeline(r, end, timelines);
                        else if (tag == 1 || tag == 2 || tag == 8 || tag == 15)
                            ReadAtlas(r, tag, gElements, gSources, ref gDisplayScale);
                        else if (tag == 3 || tag == 10)
                            ReadObjects(r, tag, gObjects);
                        else if (tag == 4 || tag == 12)
                            ReadFrames(r, tag, gFrames);
                        r.BaseStream.Position = end;
                    }

                    Timeline chosen = null;
                    Timeline root = timelines.Find(t => string.Equals(t.Linkage, "Spirit",
                                                                     StringComparison.OrdinalIgnoreCase));
                    if (root != null && root.Frames.Count > 0)
                        chosen = root;
                    if (chosen == null && !string.IsNullOrEmpty(animName))
                    {
                        foreach (Timeline t in timelines)
                        {
                            if (t.Frames.Count == 0)
                                continue;
                            if (string.Equals(t.Linkage, animName, StringComparison.OrdinalIgnoreCase) ||
                                t.Id.ToString() == animName)
                            {
                                chosen = t;
                                break;
                            }
                        }
                    }
                    if (chosen == null)
                    {
                        foreach (Timeline t in timelines)
                            if (t.Frames.Count > 0 &&
                                string.Equals(t.Linkage, "IDLE", StringComparison.OrdinalIgnoreCase))
                            { chosen = t; break; }
                    }
                    if (chosen == null)
                    foreach (Timeline t in timelines)
                    {
                        if (t.Elements.Count == 0 || t.Frames.Count == 0)
                            continue;
                        bool onlyImages = true;
                        foreach (ObjectInfo oi in t.Objects)
                            if (oi.Type != 0) { onlyImages = false; break; }
                        if (chosen == null ||
                            (onlyImages && !AllImages(chosen)) ||
                            (onlyImages == AllImages(chosen) && t.Frames.Count > chosen.Frames.Count))
                            chosen = t;
                    }

                    List<AtlasElement> elements = chosen != null ? chosen.Elements : gElements;
                    List<AtlasSource> sources = chosen != null ? chosen.Sources : gSources;
                    List<ObjectInfo> objects = chosen != null ? chosen.Objects : gObjects;
                    List<GafFrame> frames = chosen != null ? chosen.Frames : gFrames;

                    int playStart = 0;
                    int playEnd = chosen != null ? chosen.Frames.Count - 1 : -1;
                    if (chosen != null && chosen.Sequences.Count > 0)
                    {
                        string seqName = string.IsNullOrEmpty(animName) ? "IDLE" : animName;
                        int[] seq;
                        if (chosen.Sequences.TryGetValue(seqName, out seq))
                        {
                            playStart = Math.Max(0, seq[0] - 1);
                            playEnd = Math.Min(chosen.Frames.Count - 1, seq[1] - 1);
                        }
                    }
                    Bounds content = chosen != null
                        ? ComputeBounds(chosen, timelines, playStart, playEnd)
                        : null;
                    if (content != null &&
                        (!IsFinite(content.X) || !IsFinite(content.Y) ||
                         !IsFinite(content.Width) || !IsFinite(content.Height) ||
                         content.Width <= 0 || content.Height <= 0 ||
                         content.Width > 2000 || content.Height > 2000))
                    {
                        content = new Bounds { X = chosen.X, Y = chosen.Y, Width = chosen.W, Height = chosen.H };
                    }
                    int width = chosen != null
                        ? (int)Math.Ceiling(content.Width)
                        : stageW;
                    int height = chosen != null
                        ? (int)Math.Ceiling(content.Height)
                        : stageH;
                    double offX = chosen != null ? -content.X : 0;
                    double offY = chosen != null ? -content.Y : 0;
                    if (width <= 0 || height <= 0)
                    {
                        result.Error = "GAF 缺少舞台尺寸";
                        return result;
                    }
                    if (frames.Count == 0)
                    {
                        result.Error = "GAF 没有可渲染的 timeline/frames";
                        return result;
                    }

                    Dictionary<int, Change> state = new Dictionary<int, Change>();
                    string missingAtlas = null;
                    bool drewAny = false;
                    int frameIndex = playStart;
                    int totalFrames = chosen != null ? Math.Max(1, playEnd - playStart + 1)
                                                     : frames.Count;
                    for (int n = 0; n < totalFrames; n++)
                    {
                        GafFrame f = chosen != null ? frames[playStart + n] : frames[n];
                        DrawingVisual visual = new DrawingVisual();
                        using (DrawingContext dc = visual.RenderOpen())
                        {
                            if (chosen != null)
                            {
                                DrawTimeline(dc, chosen, frameIndex, timelines,
                                             Path.GetDirectoryName(path), offX, offY,
                                             ref drewAny, ref missingAtlas, 0);
                            }
                            else
                            {
                                foreach (Change c in f.Changes)
                                    state[c.ObjectId] = c;
                                List<Change> list = new List<Change>(state.Values);
                                list.Sort(delegate(Change a, Change b) { return a.ZIndex.CompareTo(b.ZIndex); });
                                DrawChanges(dc, list, objects, elements, sources,
                                            Path.GetDirectoryName(path), offX, offY,
                                            1.0, ref drewAny, ref missingAtlas);
                            }
                        }
                        frameIndex++;
                        RenderTargetBitmap rtb = new RenderTargetBitmap(width, height, 96, 96,
                                                                       PixelFormats.Pbgra32);
                        rtb.Render(visual);
                        rtb.Freeze();
                        result.Frames.Add(rtb);
                    }
                    if (result.Frames.Count == 0)
                        result.Error = missingAtlas != null
                            ? "缺少 GAF 图集：" + missingAtlas
                            : "GAF 没有可渲染的帧";
                    else if (!drewAny && missingAtlas != null)
                    {
                        result.Frames.Clear();
                        result.Error = "缺少 GAF 图集：" + missingAtlas;
                    }
                    result.FrameDelay = TimeSpan.FromMilliseconds(fps > 0 ? 1000.0 / fps : 100);
                }
            }
            catch (Exception ex)
            {
                result.Error = ex.Message;
            }
            return result;
        }

        public static List<string> GetAtlasSources(string path)
        {
            List<string> result = new List<string>();
            try
            {
                using (BinaryReader r = new BinaryReader(File.OpenRead(path), Encoding.UTF8))
                {
                    if (r.ReadByte() != 'F' || r.ReadByte() != 'A' || r.ReadByte() != 'G')
                        return result;
                    r.ReadByte();
                    r.ReadByte(); r.ReadByte();
                    r.ReadInt32();
                    ReadScale(r); ReadScale(r);
                    while (r.BaseStream.Position + 6 <= r.BaseStream.Length)
                    {
                        long start = r.BaseStream.Position;
                        short tag = r.ReadInt16();
                        int len = r.ReadInt32();
                        if (tag == 0) break;
                        long end = start + 6 + len;
                        if (end > r.BaseStream.Length) end = r.BaseStream.Length;
                        if (tag == 13)
                            CollectTimelineSources(r, end, result);
                        else if (tag == 1 || tag == 2 || tag == 8 || tag == 15)
                            ReadAtlasPaths(r, tag, result);
                        r.BaseStream.Position = end;
                    }
                }
            }
            catch { }
            List<string> unique = new List<string>();
            foreach (string s in result)
                if (!unique.Contains(s)) unique.Add(s);
            return unique;
        }

        private static void CollectTimelineSources(BinaryReader r, long end, List<string> sources)
        {
            r.ReadInt32(); r.ReadInt32();
            r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle();
            r.ReadSingle(); r.ReadSingle();
            if (r.ReadByte() != 0) ReadString(r);
            while (r.BaseStream.Position + 6 <= end)
            {
                long start = r.BaseStream.Position;
                short tag = r.ReadInt16();
                int len = r.ReadInt32();
                if (tag == 0) break;
                long tagEnd = start + 6 + len;
                if (tagEnd > end) tagEnd = end;
                if (tag == 1 || tag == 2 || tag == 8 || tag == 15)
                    ReadAtlasPaths(r, tag, sources);
                else if (tag == 13)
                    CollectTimelineSources(r, tagEnd, sources);
                r.BaseStream.Position = tagEnd;
            }
        }

        private static void ReadAtlasPaths(BinaryReader r, short tag, List<string> paths)
        {
            List<AtlasSource> tmp = new List<AtlasSource>();
            double dummy = 1.0;
            ReadAtlas(r, tag, new List<AtlasElement>(), tmp, ref dummy);
            foreach (AtlasSource s in tmp)
                if (!string.IsNullOrEmpty(s.Path)) paths.Add(s.Path);
        }

        private static void BuildCumulative(Timeline tl)
        {
            Dictionary<int, Change> state = new Dictionary<int, Change>();
            for (int i = 0; i < tl.Frames.Count; i++)
            {
                foreach (Change c in tl.Frames[i].Changes)
                {
                    if (c.Alpha <= 0) state.Remove(c.ObjectId);
                    else state[c.ObjectId] = c;
                }
                List<Change> list = new List<Change>(state.Values);
                list.Sort(delegate(Change a, Change b) { return a.ZIndex.CompareTo(b.ZIndex); });
                tl.Frames[i].Changes = list;
            }
        }

        private static bool IsFinite(double v)
        {
            return !double.IsNaN(v) && !double.IsInfinity(v);
        }

        private sealed class Bounds
        {
            public double X, Y, Width, Height;
        }

        private static Bounds ComputeBounds(Timeline root, List<Timeline> all, int start, int end)
        {
            double minX = double.MaxValue, minY = double.MaxValue;
            double maxX = double.MinValue, maxY = double.MinValue;
            bool any = false;
            int count = Math.Max(1, end - start + 1);
            int samples = Math.Min(count, 24);
            for (int k = 0; k < samples; k++)
            {
                int fi = start + k;
                AccumulateBounds(root, fi, Matrix.Identity, all,
                                 ref minX, ref minY, ref maxX, ref maxY, ref any, 0);
            }
            if (!any)
                return new Bounds { X = root.X, Y = root.Y, Width = root.W, Height = root.H };
            return new Bounds { X = minX, Y = minY, Width = maxX - minX, Height = maxY - minY };
        }

        private static void AccumulateBounds(Timeline tl, int frameIndex, Matrix parent,
                                             List<Timeline> all,
                                             ref double minX, ref double minY,
                                             ref double maxX, ref double maxY,
                                             ref bool any, int depth)
        {
            if (tl == null || tl.Frames.Count == 0 || depth > 5) return;
            if (frameIndex < 0) frameIndex = 0;
            if (frameIndex >= tl.Frames.Count) frameIndex = tl.Frames.Count - 1;

            double ds = tl.DisplayScale > 0.01 ? tl.DisplayScale : 1.0;
            foreach (Change c in tl.Frames[frameIndex].Changes)
            {
                if (c.Alpha <= 0) continue;
                ObjectInfo oi = tl.Objects.Find(x => x.ObjectId == c.ObjectId);
                Matrix cm = new Matrix(c.A, c.B, c.C, c.D, c.Tx, c.Ty);
                Matrix world = Matrix.Multiply(parent, cm);
                if (oi != null && oi.Type == 2)
                {
                    Timeline child = all.Find(x => x.Id == oi.RegionId);
                    if (child != null)
                        AccumulateBounds(child, frameIndex, world, all,
                                         ref minX, ref minY, ref maxX, ref maxY, ref any, depth + 1);
                    continue;
                }
                int elId = oi != null ? oi.RegionId : c.ObjectId;
                AtlasElement el = tl.Elements.Find(x => x.ElementId == elId);
                if (el == null || el.Width <= 0 || el.Height <= 0) continue;
                double x0 = -el.PivotX / ds, y0 = -el.PivotY / ds;
                double x1 = (el.Width - el.PivotX) / ds, y1 = (el.Height - el.PivotY) / ds;
                double[,] pts = { { x0, y0 }, { x1, y0 }, { x0, y1 }, { x1, y1 } };
                for (int i = 0; i < 4; i++)
                {
                    Point p = world.Transform(new Point(pts[i, 0], pts[i, 1]));
                    if (!any)
                    {
                        minX = maxX = p.X; minY = maxY = p.Y; any = true;
                    }
                    else
                    {
                        minX = Math.Min(minX, p.X); minY = Math.Min(minY, p.Y);
                        maxX = Math.Max(maxX, p.X); maxY = Math.Max(maxY, p.Y);
                    }
                }
            }
        }

        private static void DrawTimeline(DrawingContext dc, Timeline tl, int frameIndex,
                                         List<Timeline> all, string dir, double offX, double offY,
                                         ref bool drew, ref string missing, int depth)
        {
            if (tl == null || tl.Frames.Count == 0 || depth > 5)
                return;
            if (frameIndex < 0) frameIndex = 0;
            if (frameIndex >= tl.Frames.Count) frameIndex = tl.Frames.Count - 1;

            List<Change> list = new List<Change>(tl.Frames[frameIndex].Changes);
            list.Sort(delegate(Change a, Change b) { return a.ZIndex.CompareTo(b.ZIndex); });

            List<Change> images = new List<Change>();
            foreach (Change c in list)
            {
                ObjectInfo oi = tl.Objects.Find(x => x.ObjectId == c.ObjectId);
                int type = oi != null ? oi.Type : 0;
                if (type == 2 && oi != null)
                {
                    Timeline child = all.Find(x => x.Id == oi.RegionId);
                    if (child != null && child.Frames.Count > 0)
                    {
                        int childFrame = tl.Frames.Count > 0
                            ? (int)((long)frameIndex * child.Frames.Count / tl.Frames.Count)
                            : 0;
                        Matrix cm = new Matrix(c.A, c.B, c.C, c.D, c.Tx + offX, c.Ty + offY);
                        dc.PushTransform(new MatrixTransform(cm));
                        dc.PushOpacity(Math.Max(0, Math.Min(1, c.Alpha)));
                        DrawTimeline(dc, child, childFrame, all, dir, 0, 0,
                                     ref drew, ref missing, depth + 1);
                        dc.Pop();
                        dc.Pop();
                    }
                    continue;
                }
                images.Add(c);
            }
            DrawChanges(dc, images, tl.Objects, tl.Elements, tl.Sources, dir,
                        offX, offY, tl.DisplayScale, ref drew, ref missing);
        }

        private static void DrawChanges(DrawingContext dc, List<Change> list,
                                        List<ObjectInfo> objects, List<AtlasElement> elements,
                                        List<AtlasSource> sources, string dir,
                                        double offX, double offY, double displayScale,
                                        ref bool drew, ref string missing)
        {
            if (displayScale <= 0.01) displayScale = 1.0;
            foreach (Change c in list)
            {
                ObjectInfo oi = objects.Find(x => x.ObjectId == c.ObjectId);
                int elId = oi != null ? oi.RegionId : c.ObjectId;
                AtlasElement el = elements.Find(x => x.ElementId == elId);
                if (el == null || el.Width <= 0 || el.Height <= 0)
                    continue;
                BitmapSource img = LoadAtlas(dir, sources, el, out missing);
                if (img == null)
                    continue;
                drew = true;
                int sx = (int)Math.Round(el.TopLeftX);
                int sy = (int)Math.Round(el.TopLeftY);
                int sw = (int)Math.Round(el.Width);
                int sh = (int)Math.Round(el.Height);
                if (sx < 0) sx = 0;
                if (sy < 0) sy = 0;
                if (sx + sw > img.PixelWidth) sw = img.PixelWidth - sx;
                if (sy + sh > img.PixelHeight) sh = img.PixelHeight - sy;
                if (sw <= 0 || sh <= 0)
                    continue;
                CroppedBitmap crop = new CroppedBitmap(img, new Int32Rect(sx, sy, sw, sh));
                Matrix m = new Matrix(c.A, c.B, c.C, c.D, c.Tx + offX, c.Ty + offY);
                dc.PushTransform(new MatrixTransform(m));
                dc.PushOpacity(Math.Max(0, Math.Min(1, c.Alpha)));
                dc.DrawImage(crop, new Rect(-el.PivotX / displayScale,
                                            -el.PivotY / displayScale,
                                            sw / displayScale, sh / displayScale));
                dc.Pop();
                dc.Pop();
            }
        }

        private static void ReadSequences(BinaryReader r, Dictionary<string, int[]> sequences)
        {
            int n = r.ReadInt32();
            for (int i = 0; i < n; i++)
            {
                string name = ReadString(r);
                int start = r.ReadUInt16();
                int end = r.ReadUInt16();
                if (!string.IsNullOrEmpty(name))
                    sequences[name] = new int[] { start, end };
            }
        }

        private static void ParseTimeline(BinaryReader r, long end, List<Timeline> timelines)
        {
            Timeline tl = new Timeline();
            tl.Id = r.ReadInt32();
            tl.FrameCount = r.ReadInt32();
            tl.X = r.ReadSingle();
            tl.Y = r.ReadSingle();
            tl.W = r.ReadSingle();
            tl.H = r.ReadSingle();
            r.ReadSingle(); r.ReadSingle(); // pivot
            bool hasLinkage = r.ReadByte() != 0;
            tl.Linkage = hasLinkage ? ReadString(r) : string.Empty;
            while (r.BaseStream.Position + 6 <= end)
            {
                long tagStart = r.BaseStream.Position;
                short tag = r.ReadInt16();
                int length = r.ReadInt32();
                if (tag == 0) break;
                long tagEnd = tagStart + 6 + length;
                if (tagEnd > end) tagEnd = end;
                if (tag == 1 || tag == 2 || tag == 8 || tag == 15)
                    ReadAtlas(r, tag, tl.Elements, tl.Sources, ref tl.DisplayScale);
                else if (tag == 3 || tag == 10)
                    ReadObjects(r, tag, tl.Objects);
                else if (tag == 4 || tag == 12)
                    ReadFrames(r, tag, tl.Frames);
                else if (tag == 6)
                    ReadSequences(r, tl.Sequences);
                else if (tag == 13)
                    ParseTimeline(r, tagEnd, timelines);
                r.BaseStream.Position = tagEnd;
            }
            while (tl.Frames.Count < tl.FrameCount)
                tl.Frames.Add(new GafFrame());
            BuildCumulative(tl);
            timelines.Add(tl);
        }

        private static bool AllImages(Timeline t)
        {
            foreach (ObjectInfo oi in t.Objects)
                if (oi.Type != 0) return false;
            return true;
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
                                      List<AtlasSource> sources, ref double displayScale)
        {
            displayScale = r.ReadSingle();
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
                    s.ContentScale = r.ReadSingle();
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
                if (tag == 1 || tag == 2 || tag == 8) r.ReadSingle();
                e.Width = r.ReadSingle();
                e.Height = r.ReadSingle();
                e.AtlasId = r.ReadInt32();
                e.ElementId = r.ReadInt32();
                if (tag == 2 || tag == 8)
                {
                    bool hasScale9 = r.ReadByte() != 0;
                    if (hasScale9) { r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); }
                }
                else if (tag == 15)
                {
                    bool hasScale9 = r.ReadByte() != 0;
                    if (hasScale9) { r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); r.ReadSingle(); }
                    r.ReadSingle(); r.ReadSingle();
                    r.ReadByte();
                    ReadString(r);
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
                if (tag != 3) o.Type = r.ReadInt16();
                objects.Add(o);
            }
        }

        private static void ReadFrames(BinaryReader r, short tag, List<GafFrame> frames)
        {
            int n = r.ReadInt32();
            bool hasFlags = tag != 4;
            try
            {
            for (int i = 0; i < n; i++)
            {
                int frameNum = r.ReadInt32();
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
                        r.ReadInt32();
                        ReadString(r);
                        int pcount = r.ReadInt32();
                        for (int k = 0; k < pcount; k++) ReadString(r);
                    }
                }
                int frameIndex = frameNum - 1;
                if (frameIndex < 0 || frameIndex > 4096)
                    continue;
                while (frames.Count <= frameIndex)
                    frames.Add(new GafFrame());
                frames[frameIndex] = f;
            }
            }
            catch (EndOfStreamException) { }
        }

        private static BitmapSource TrimTransparent(BitmapSource src)
        {
            try
            {
                int w = src.PixelWidth, h = src.PixelHeight;
                byte[] px = new byte[w * h * 4];
                src.CopyPixels(px, w * 4, 0);
                int minX = w, minY = h, maxX = -1, maxY = -1;
                for (int y = 0; y < h; y++)
                {
                    int row = y * w * 4;
                    for (int x = 0; x < w; x++)
                    {
                        if (px[row + x * 4 + 3] > 8)
                        {
                            if (x < minX) minX = x;
                            if (x > maxX) maxX = x;
                            if (y < minY) minY = y;
                            if (y > maxY) maxY = y;
                        }
                    }
                }
                if (maxX < minX || maxY < minY)
                    return src;
                return new CroppedBitmap(src, new Int32Rect(minX, minY,
                    maxX - minX + 1, maxY - minY + 1));
            }
            catch { return src; }
        }

        private static readonly Dictionary<string, BitmapSource> s_atlasCache =
            new Dictionary<string, BitmapSource>(StringComparer.OrdinalIgnoreCase);

        private static BitmapSource LoadAtlas(string sourceDir, List<AtlasSource> sources,
                                               AtlasElement el, out string missing)
        {
            missing = null;
            AtlasSource s = sources.Find(x => x.Id == el.AtlasId && Math.Abs(x.ContentScale - 1.0) < 0.001);
            if (s == null)
                s = sources.Find(x => x.Id == el.AtlasId) ?? (sources.Count > 0 ? sources[0] : null);
            if (s == null || string.IsNullOrEmpty(s.Path))
                return null;
            string p = s.Path.Replace('/', Path.DirectorySeparatorChar);
            if (!Path.IsPathRooted(p))
                p = Path.Combine(sourceDir ?? string.Empty, p);
            p = Path.GetFullPath(p);
            if (!File.Exists(p))
            {
                missing = p;
                return null;
            }
            lock (s_atlasCache)
            {
                BitmapSource cached;
                if (s_atlasCache.TryGetValue(p, out cached))
                    return cached;
            }
            BitmapImage bmp = new BitmapImage();
            bmp.BeginInit();
            bmp.UriSource = new Uri(p, UriKind.Absolute);
            bmp.CacheOption = BitmapCacheOption.OnLoad;
            bmp.EndInit();
            bmp.Freeze();
            lock (s_atlasCache) { s_atlasCache[p] = bmp; }
            return bmp;
        }
    }
}
