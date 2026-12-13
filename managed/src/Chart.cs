using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace ELanguageWPF
{
    internal sealed class ChartPoint
    {
        public string Label;
        public double Value;
    }

    // E05 WPF图表：折线/柱状/饼图，纯 WPF 绘制，无第三方图表库。
    internal sealed class ChartView : FrameworkElement
    {
        internal List<ChartPoint> Points = new List<ChartPoint>();
        internal int Type;
        internal uint C1 = 0x3A6EA5;
        internal uint C2 = 0xE67E22;
        internal uint C3 = 0x27AE60;
        internal bool Legend = true;
        internal bool ShowValues;
        internal bool Grid = true;
        internal double FontSize = 12;
        internal double Scale = 1;
        internal string Title = "";
        internal Color Fg = Color.FromRgb(70, 70, 70);
        internal Action<int> PointClicked;

        private Rect _plot;
        private double[] _xs = new double[0];
        private double[] _ys = new double[0];
        private double _barW;
        private Point _center;
        private double _radius;
        private double _startAngle = -90;
        private double _total;

        private static Color ColorOf(uint c)
        {
            return Color.FromRgb((byte)(c & 0xFF), (byte)((c >> 8) & 0xFF), (byte)((c >> 16) & 0xFF));
        }

        private static SolidColorBrush BrushOf(uint c)
        {
            SolidColorBrush b = new SolidColorBrush(ColorOf(c));
            b.Freeze();
            return b;
        }

        private FormattedText Fmt(string text, double size, Brush brush, bool bold)
        {
            Typeface tf = new Typeface(new FontFamily("Microsoft YaHei"), FontStyles.Normal,
                                       bold ? FontWeights.Bold : FontWeights.Normal,
                                       FontStretches.Normal);
            double dpi = 1.0;
            try { dpi = VisualTreeHelper.GetDpi(this).PixelsPerDip; } catch { }
            return new FormattedText(text ?? "", CultureInfo.CurrentCulture, FlowDirection.LeftToRight,
                                     tf, Math.Max(6, size), brush, dpi);
        }

        private FormattedText Fmt(string text, double size, Brush brush)
        {
            return Fmt(text, size, brush, false);
        }

        protected override void OnRender(DrawingContext dc)
        {
            base.OnRender(dc);
            Draw(dc, ActualWidth, ActualHeight);
        }

        internal void Draw(DrawingContext dc, double w, double h)
        {
            if (w < 20 || h < 20)
                return;

            Brush fg = new SolidColorBrush(Fg);
            Brush gridBrush = new SolidColorBrush(Color.FromRgb(232, 232, 232));
            Brush axisBrush = new SolidColorBrush(Color.FromRgb(190, 190, 190));

            double pad = 10;
            double titleH = 0;
            if (!string.IsNullOrEmpty(Title))
            {
                FormattedText ft = Fmt(Title, FontSize + 3, fg, true);
                dc.DrawText(ft, new Point(pad, pad));
                titleH = ft.Height + 8;
            }

            double left = 54;
            double right = w - 16;
            double top = pad + titleH + 8;
            double bottom = h - 28;
            if (Legend)
                bottom -= 22;
            if (right - left < 20 || bottom - top < 20)
                return;

            _plot = new Rect(left, top, right - left, bottom - top);
            dc.DrawLine(new Pen(axisBrush, 1), new Point(left, bottom), new Point(right, bottom));
            dc.DrawLine(new Pen(axisBrush, 1), new Point(left, top), new Point(left, bottom));

            if (Points.Count == 0)
            {
                FormattedText empty = Fmt("暂无数据", FontSize + 1, fg);
                dc.DrawText(empty, new Point((w - empty.Width) / 2, (h - empty.Height) / 2));
                return;
            }

            if (Type == 2)
                RenderPie(dc, fg, gridBrush);
            else
                RenderBarsOrLine(dc, fg, gridBrush);

            if (Legend)
                RenderLegend(dc, fg, w, h);
        }

        private void RenderBarsOrLine(DrawingContext dc, Brush fg, Brush gridBrush)
        {
            double max = 1;
            foreach (ChartPoint p in Points)
                if (p.Value > max) max = p.Value;
            max *= 1.15;

            for (int i = 0; i <= 4; i++)
            {
                double y = _plot.Bottom - _plot.Height * i / 4.0;
                if (i > 0 && Grid)
                    dc.DrawLine(new Pen(gridBrush, 1), new Point(_plot.Left, y), new Point(_plot.Right, y));
                FormattedText lab = Fmt((max * i / 4.0).ToString("0.#"), FontSize - 2, fg);
                dc.DrawText(lab, new Point(_plot.Left - lab.Width - 5, y - lab.Height / 2));
            }

            int n = Points.Count;
            _xs = new double[n];
            _ys = new double[n];
            for (int i = 0; i < n; i++)
            {
                _xs[i] = _plot.Left + (i + 0.5) * _plot.Width / n;
                _ys[i] = _plot.Bottom - Points[i].Value / max * _plot.Height;
            }

            if (Type == 1)
            {
                _barW = Math.Max(2, _plot.Width / n * 0.56);
                for (int i = 0; i < n; i++)
                {
                    double y = _ys[i];
                    Rect r = new Rect(_xs[i] - _barW / 2, y, _barW, Math.Max(0, _plot.Bottom - y));
                    dc.DrawRectangle(BrushOf(C1), null, r);
                    if (ShowValues)
                    {
                        FormattedText val = Fmt(Points[i].Value.ToString("0.#"), FontSize - 2, fg);
                        dc.DrawText(val, new Point(_xs[i] - val.Width / 2, y - val.Height - 2));
                    }
                }
            }
            else
            {
                Pen pen = new Pen(BrushOf(C1), Math.Max(1, 2 / Scale));
                StreamGeometry geo = new StreamGeometry();
                using (StreamGeometryContext ctx = geo.Open())
                {
                    ctx.BeginFigure(new Point(_xs[0], _ys[0]), false, false);
                    for (int i = 1; i < n; i++)
                        ctx.LineTo(new Point(_xs[i], _ys[i]), true, false);
                }
                geo.Freeze();
                dc.DrawGeometry(null, pen, geo);
                for (int i = 0; i < n; i++)
                {
                    dc.DrawEllipse(BrushOf(C1), new Pen(Brushes.White, 1), new Point(_xs[i], _ys[i]), 3, 3);
                    if (ShowValues)
                    {
                        FormattedText val = Fmt(Points[i].Value.ToString("0.#"), FontSize - 2, fg);
                        dc.DrawText(val, new Point(_xs[i] - val.Width / 2, _ys[i] - val.Height - 6));
                    }
                }
            }

            for (int i = 0; i < n; i++)
            {
                FormattedText lab = Fmt(Points[i].Label, FontSize - 2, fg);
                double x = _xs[i] - lab.Width / 2;
                if (x < 0) x = 0;
                dc.DrawText(lab, new Point(x, _plot.Bottom + 5));
            }
        }

        private void RenderPie(DrawingContext dc, Brush fg, Brush gridBrush)
        {
            double sum = 0;
            foreach (ChartPoint p in Points) sum += Math.Max(0, p.Value);
            if (sum <= 0) sum = 1;

            _center = new Point(_plot.Left + _plot.Width / 2, _plot.Top + _plot.Height / 2);
            _radius = Math.Max(8, Math.Min(_plot.Width, _plot.Height) * 0.40);
            _total = sum;
            _startAngle = -90;

            double angle = -90;
            for (int i = 0; i < Points.Count; i++)
            {
                double sweep = Math.Max(0, Points[i].Value) / sum * 360.0;
                if (sweep <= 0) continue;
                uint color = i % 3 == 0 ? C1 : (i % 3 == 1 ? C2 : C3);
                DrawSlice(dc, _center, _radius, angle, sweep, BrushOf(color));
                if (ShowValues && sweep > 8)
                {
                    double mid = (angle + sweep / 2) * Math.PI / 180.0;
                    FormattedText val = Fmt((Points[i].Value / sum * 100).ToString("0.#") + "%",
                                            FontSize - 2, Brushes.White);
                    dc.DrawText(val, new Point(_center.X + Math.Cos(mid) * _radius * 0.62 - val.Width / 2,
                                               _center.Y + Math.Sin(mid) * _radius * 0.62 - val.Height / 2));
                }
                angle += sweep;
            }
        }

        private static void DrawSlice(DrawingContext dc, Point c, double r, double start, double sweep, Brush brush)
        {
            if (sweep >= 359.999)
            {
                dc.DrawEllipse(brush, new Pen(Brushes.White, 1), c, r, r);
                return;
            }
            double a1 = start * Math.PI / 180.0;
            double a2 = (start + sweep) * Math.PI / 180.0;
            Point p1 = new Point(c.X + Math.Cos(a1) * r, c.Y + Math.Sin(a1) * r);
            Point p2 = new Point(c.X + Math.Cos(a2) * r, c.Y + Math.Sin(a2) * r);

            PathFigure fig = new PathFigure();
            fig.StartPoint = c;
            fig.Segments.Add(new LineSegment(p1, true));
            fig.Segments.Add(new ArcSegment(p2, new Size(r, r), 0, sweep > 180,
                                            SweepDirection.Clockwise, true));
            fig.IsClosed = true;
            PathGeometry geo = new PathGeometry();
            geo.Figures.Add(fig);
            geo.Freeze();
            dc.DrawGeometry(brush, new Pen(Brushes.White, 1), geo);
        }

        private void RenderLegend(DrawingContext dc, Brush fg, double w, double h)
        {
            double x = 10;
            double y = h - 20;
            for (int i = 0; i < Points.Count; i++)
            {
                uint color = Type == 2
                    ? (i % 3 == 0 ? C1 : (i % 3 == 1 ? C2 : C3))
                    : C1;
                string label = Type == 2 ? Points[i].Label : "数据";
                FormattedText ft = Fmt(label, FontSize - 3, fg);
                if (x + 14 + ft.Width > w - 6) break;
                dc.DrawRectangle(BrushOf(color), null, new Rect(x, y + 2, 9, 9));
                dc.DrawText(ft, new Point(x + 13, y));
                x += 13 + ft.Width + 14;
                if (Type != 2) break;
            }
        }

        protected override HitTestResult HitTestCore(PointHitTestParameters hitTestParameters)
        {
            return new PointHitTestResult(this, hitTestParameters.HitPoint);
        }

        protected override void OnMouseLeftButtonUp(MouseButtonEventArgs e)
        {
            base.OnMouseLeftButtonUp(e);
            if (PointClicked == null || Points.Count == 0) return;
            Point p = e.GetPosition(this);
            int idx = HitIndex(p);
            if (idx >= 0 && idx < Points.Count)
                PointClicked(idx);
        }

        private int HitIndex(Point p)
        {
            if (Type == 2)
            {
                double dx = p.X - _center.X;
                double dy = p.Y - _center.Y;
                double dist = Math.Sqrt(dx * dx + dy * dy);
                if (dist > _radius) return -1;
                double ang = Math.Atan2(dy, dx) * 180.0 / Math.PI;
                while (ang < _startAngle) ang += 360;
                double sum = 0;
                double total = _total <= 0 ? 1 : _total;
                for (int i = 0; i < Points.Count; i++)
                {
                    double sweep = Math.Max(0, Points[i].Value) / total * 360.0;
                    if (ang >= _startAngle + sum && ang < _startAngle + sum + sweep)
                        return i;
                    sum += sweep;
                }
                return -1;
            }

            if (!_plot.Contains(p) && p.Y > _plot.Bottom + 20) return -1;
            if (_xs.Length == 0) return -1;
            int nearest = 0;
            double best = double.MaxValue;
            for (int i = 0; i < _xs.Length; i++)
            {
                double d = Math.Abs(p.X - _xs[i]);
                if (d < best) { best = d; nearest = i; }
            }
            return nearest;
        }
    }

    internal static class Chart
    {
        internal static FrameworkElement Build(Ui.Comp c)
        {
            Border root = new Border();
            root.ClipToBounds = true;
            ChartView view = new ChartView();
            root.Child = view;
            c.ChartRoot = root;
            c.ChartView = view;
            view.PointClicked = delegate(int idx)
            {
                if (c.ChartView != null && idx >= 0 && idx < c.ChartView.Points.Count)
                    Bridge.Raise(c.Id, Const.EV_CHART_CLICK, idx, c.ChartView.Points[idx].Label);
            };
            Apply(c);
            return root;
        }

        internal static void Apply(Ui.Comp c)
        {
            if (c.ChartView == null) return;
            ChartView v = c.ChartView;
            v.Points = Parse(Text.FromBytes(c.Prop.ChartData));
            v.Type = c.Prop.ChartType;
            v.C1 = (uint)c.Prop.ChartColor1;
            v.C2 = (uint)c.Prop.ChartColor2;
            v.C3 = (uint)c.Prop.ChartColor3;
            v.Legend = c.Prop.ChartLegend != 0;
            v.ShowValues = c.Prop.ChartValues != 0;
            v.Grid = c.Prop.ChartGrid != 0;
            v.Scale = (c.Prop.DpiScale != 0 && c.Scale > 0) ? c.Scale : 1.0;
            v.FontSize = Math.Max(6, (c.Prop.FontSize > 0 ? c.Prop.FontSize : 12) / v.Scale);
            v.Fg = ColorOf((uint)c.Prop.Fg);
            v.Title = Text.FromBytes(c.Prop.ChartTitle);

            if (c.ChartRoot != null)
            {
                c.ChartRoot.Background = new SolidColorBrush(ColorOf(c.Prop.Bg));
                c.ChartRoot.BorderBrush = new SolidColorBrush(ColorOf(c.Prop.Border));
                c.ChartRoot.BorderThickness = new Thickness(1);
                c.ChartRoot.CornerRadius = new CornerRadius(c.Prop.Radius / v.Scale);
            }
            v.InvalidateVisual();
        }

        internal static void Command(Ui.Comp c, int id, string text)
        {
            if (id == 1200) Save(c, text);
        }

        private static Color ColorOf(uint c)
        {
            return Color.FromRgb((byte)(c & 0xFF), (byte)((c >> 8) & 0xFF), (byte)((c >> 16) & 0xFF));
        }

        private static List<ChartPoint> Parse(string text)
        {
            List<ChartPoint> list = new List<ChartPoint>();
            if (string.IsNullOrEmpty(text)) return list;
            foreach (string raw in text.Replace("\r", "").Replace('，', ',').Split('\n'))
            {
                string line = raw.Trim();
                if (line.Length == 0) continue;
                int sep = line.IndexOf(',');
                if (sep < 0) sep = line.IndexOf('\t');
                string label = sep >= 0 ? line.Substring(0, sep).Trim() : line;
                string num = sep >= 0 ? line.Substring(sep + 1).Trim() : "0";
                double v;
                if (!double.TryParse(num, NumberStyles.Float, CultureInfo.InvariantCulture, out v) &&
                    !double.TryParse(num, out v))
                    v = 0;
                list.Add(new ChartPoint { Label = label, Value = v });
            }
            return list;
        }

        private static void Save(Ui.Comp c, string path)
        {
            if (c.ChartRoot == null || c.ChartView == null || string.IsNullOrEmpty(path)) return;
            try
            {
                double w = c.ChartRoot.ActualWidth;
                double h = c.ChartRoot.ActualHeight;
                if (w < 1 || h < 1) return;

                // 直接画到 DrawingVisual：不依赖 WPF 的 render pass，避免
                // “刚改完数据立刻保存”时 RenderTargetBitmap 拿到旧画面。
                ChartView v = c.ChartView;
                DrawingVisual visual = new DrawingVisual();
                using (DrawingContext dc = visual.RenderOpen())
                {
                    double radius = Math.Max(0, c.Prop.Radius / v.Scale);
                    dc.DrawRoundedRectangle(
                        new SolidColorBrush(ColorOf(c.Prop.Bg)),
                        new Pen(new SolidColorBrush(ColorOf(c.Prop.Border)), 1),
                        new Rect(0, 0, w, h), radius, radius);
                    v.Draw(dc, w, h);
                }

                RenderTargetBitmap bmp = new RenderTargetBitmap(
                    (int)Math.Ceiling(w), (int)Math.Ceiling(h), 96, 96, PixelFormats.Pbgra32);
                bmp.Render(visual);

                PngBitmapEncoder enc = new PngBitmapEncoder();
                enc.Frames.Add(BitmapFrame.Create(bmp));

                string dir = Path.GetDirectoryName(path);
                if (!string.IsNullOrEmpty(dir) && !Directory.Exists(dir))
                    Directory.CreateDirectory(dir);

                using (FileStream fs = new FileStream(path, FileMode.Create, FileAccess.Write))
                    enc.Save(fs);
            }
            catch (Exception ex)
            {
                Bridge.Log("chart save: " + ex.Message);
            }
        }
    }
}
