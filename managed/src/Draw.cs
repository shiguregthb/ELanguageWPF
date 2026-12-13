using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Ink;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace ELanguageWPF
{
    // E03 WPF绘图板：InkCanvas 自由笔迹 + 撤销/重做 + 保存 PNG。
    // 笔迹只存在运行期，不写进属性块；属性块只保存画笔/背景/模式。
    internal static class Draw
    {
        private static Color ColorOf(uint c)
        {
            return Color.FromRgb((byte)(c & 0xFF), (byte)((c >> 8) & 0xFF), (byte)((c >> 16) & 0xFF));
        }

        private static double U(Ui.Comp c, double v)
        {
            double s = (c.Prop.DpiScale != 0 && c.Scale > 0) ? c.Scale : 1.0;
            return v / s;
        }

        internal static FrameworkElement Build(Ui.Comp c)
        {
            Border root = new Border();
            root.ClipToBounds = true;

            Grid grid = new Grid();
            InkCanvas ink = new InkCanvas();
            ink.Background = Brushes.Transparent;
            ink.DefaultDrawingAttributes = new DrawingAttributes();
            grid.Children.Add(ink);

            // 文本/图片绘制层；不参与命中测试，鼠标仍然落到 InkCanvas。
            Canvas overlay = new Canvas();
            overlay.IsHitTestVisible = false;
            grid.Children.Add(overlay);
            root.Child = grid;

            c.DrawRoot = root;
            c.DrawInk = ink;
            c.DrawOverlay = overlay;
            c.DrawUndoStack = new List<List<Stroke>>();
            c.DrawRedoStack = new List<List<Stroke>>();
            c.DrawLastSnapshot = new List<Stroke>();

            ink.StrokeCollected += delegate
            {
                if (c.DrawRestoring) return;
                PushPrevious(c);
                c.DrawRedoStack.Clear();
                Notify(c);
            };
            ink.StrokeErased += delegate
            {
                if (c.DrawRestoring) return;
                PushPrevious(c);
                c.DrawRedoStack.Clear();
                Notify(c);
            };

            Apply(c);
            return root;
        }

        internal static void Apply(Ui.Comp c)
        {
            if (c.DrawInk == null) return;
            if (c.DrawRoot != null)
            {
                c.DrawRoot.Background = new SolidColorBrush(ColorOf(c.Prop.Bg));
                c.DrawRoot.BorderBrush = new SolidColorBrush(ColorOf(c.Prop.Border));
                c.DrawRoot.BorderThickness = new Thickness(1);
                c.DrawRoot.CornerRadius = new CornerRadius(U(c, Math.Max(0, c.Prop.Radius)));
            }

            double width = U(c, Math.Max(1, Math.Min(64, c.Prop.DrawWidth)));
            DrawingAttributes da = c.DrawInk.DefaultDrawingAttributes;
            if (da == null)
            {
                da = new DrawingAttributes();
                c.DrawInk.DefaultDrawingAttributes = da;
            }
            da.Color = ColorOf((uint)c.Prop.DrawPen);
            da.Width = width;
            da.Height = width;
            da.FitToCurve = true;

            if (c.Prop.DrawReadonly != 0)
                c.DrawInk.EditingMode = InkCanvasEditingMode.None;
            else if (c.Prop.DrawMode == 1)
                c.DrawInk.EditingMode = InkCanvasEditingMode.EraseByStroke;
            else if (c.Prop.DrawMode == 2)
                c.DrawInk.EditingMode = InkCanvasEditingMode.Select;
            else
                c.DrawInk.EditingMode = InkCanvasEditingMode.Ink;

            c.DrawInk.Cursor = c.Prop.DrawMode == 1 ? System.Windows.Input.Cursors.Cross : System.Windows.Input.Cursors.Pen;
        }

        internal static void Command(Ui.Comp c, int id, string text)
        {
            if (c.DrawInk == null) return;
            switch (id)
            {
                case 1100: // 清空
                    PushPrevious(c);
                    Restore(c, new List<Stroke>());
                    c.DrawLastSnapshot = new List<Stroke>();
                    if (c.DrawOverlay != null) c.DrawOverlay.Children.Clear();
                    c.DrawRedoStack.Clear();
                    Notify(c);
                    break;
                case 1101: // 撤销
                    if (c.DrawUndoStack.Count == 0) return;
                    c.DrawRedoStack.Add(new List<Stroke>(c.DrawInk.Strokes));
                    Restore(c, Pop(c.DrawUndoStack));
                    c.DrawLastSnapshot = new List<Stroke>(c.DrawInk.Strokes);
                    Notify(c);
                    break;
                case 1102: // 重做
                    if (c.DrawRedoStack.Count == 0) return;
                    c.DrawUndoStack.Add(new List<Stroke>(c.DrawInk.Strokes));
                    Restore(c, Pop(c.DrawRedoStack));
                    c.DrawLastSnapshot = new List<Stroke>(c.DrawInk.Strokes);
                    Notify(c);
                    break;
                case 1103: // 保存 PNG
                    Save(c, text);
                    break;
                case 1104: // 绘制文本（当前编码）
                case 1105: // 绘制文本（UTF-8 字节集）
                    DrawTextPayload(c, text, id == 1105);
                    break;
                case 1106: // 绘制图片字节集
                    DrawImagePayload(c, text);
                    break;
            }
        }

        private static int IntOf(string s)
        {
            int v;
            return int.TryParse((s ?? "").Trim(), out v) ? v : 0;
        }

        private static string[] PayloadLines(string payload, int count)
        {
            string[] p = (payload ?? "").Replace("\r", "").Split(new char[] { '\n' }, count);
            return p;
        }

        private static byte[] ReadTempBytes(string spec)
        {
            if (string.IsNullOrEmpty(spec)) return null;
            string path = spec.Trim();
            if (path.Length > 0 && path[0] == '@')
                path = path.Substring(1).Trim();
            try
            {
                byte[] b = File.ReadAllBytes(path);
                try { File.Delete(path); } catch { }
                return b;
            }
            catch
            {
                return null;
            }
        }

        private static void DrawTextPayload(Ui.Comp c, string payload, bool utf8)
        {
            string[] p = PayloadLines(payload, 6);
            if (p.Length < 6) return;
            int x = IntOf(p[0]);
            int y = IntOf(p[1]);
            string font = p[2];
            int size = IntOf(p[3]);
            int color = IntOf(p[4]);
            byte[] bytes = ReadTempBytes(p[5]);
            if (bytes == null) return;

            string text = utf8 ? Encoding.UTF8.GetString(bytes) : Text.FromBytes(bytes);
            if (text.Length > 0 && text[0] == '\uFEFF')
                text = text.Substring(1);
            AddText(c, x, y, font, size, color, text);
        }

        private static void DrawImagePayload(Ui.Comp c, string payload)
        {
            string[] p = PayloadLines(payload, 6);
            if (p.Length < 6) return;
            int x = IntOf(p[0]);
            int y = IntOf(p[1]);
            int w = IntOf(p[2]);
            int h = IntOf(p[3]);
            int stretch = IntOf(p[4]);
            byte[] bytes = ReadTempBytes(p[5]);
            if (bytes == null || bytes.Length == 0) return;

            try
            {
                BitmapImage bmp = new BitmapImage();
                using (MemoryStream ms = new MemoryStream(bytes))
                {
                    bmp.BeginInit();
                    bmp.CacheOption = BitmapCacheOption.OnLoad;
                    bmp.StreamSource = ms;
                    bmp.EndInit();
                }
                bmp.Freeze();

                Image img = new Image();
                img.Source = bmp;
                if (w > 0) img.Width = U(c, w);
                if (h > 0) img.Height = U(c, h);
                img.Stretch = stretch == 1 ? Stretch.Fill :
                              stretch == 2 ? Stretch.UniformToFill :
                              stretch == 3 ? Stretch.None : Stretch.Uniform;
                Place(c, img, x, y);
                c.DrawOverlay.Children.Add(img);
            }
            catch (Exception ex)
            {
                Bridge.Log("draw image: " + ex.Message);
            }
        }

        private static void AddText(Ui.Comp c, int x, int y, string font, int size, int color, string text)
        {
            if (c.DrawOverlay == null || string.IsNullOrEmpty(text)) return;
            TextBlock tb = new TextBlock();
            tb.Text = text;
            try
            {
                tb.FontFamily = new FontFamily(string.IsNullOrEmpty(font) ? "Microsoft YaHei" : font);
            }
            catch
            {
                tb.FontFamily = new FontFamily("Microsoft YaHei");
            }
            tb.FontSize = U(c, size > 0 ? size : 14);
            tb.Foreground = new SolidColorBrush(
                color >= 0 ? ColorOf((uint)color) : ColorOf((uint)c.Prop.DrawPen));
            tb.TextWrapping = TextWrapping.NoWrap;
            Place(c, tb, x, y);
            c.DrawOverlay.Children.Add(tb);
        }

        private static void Place(Ui.Comp c, FrameworkElement el, int x, int y)
        {
            el.Measure(new Size(double.PositiveInfinity, double.PositiveInfinity));
            double w = el.DesiredSize.Width;
            double h = el.DesiredSize.Height;
            double left = x < 0 && c.DrawRoot != null && c.DrawRoot.ActualWidth > 0
                ? (c.DrawRoot.ActualWidth - w) / 2 : U(c, x);
            double top = y < 0 && c.DrawRoot != null && c.DrawRoot.ActualHeight > 0
                ? (c.DrawRoot.ActualHeight - h) / 2 : U(c, y);
            Canvas.SetLeft(el, left);
            Canvas.SetTop(el, top);
        }

        private static void PushPrevious(Ui.Comp c)
        {
            if (c.DrawInk == null) return;
            if (c.DrawLastSnapshot == null)
                c.DrawLastSnapshot = new List<Stroke>();
            c.DrawUndoStack.Add(c.DrawLastSnapshot);
            c.DrawLastSnapshot = new List<Stroke>(c.DrawInk.Strokes);
            if (c.DrawUndoStack.Count > 50)
                c.DrawUndoStack.RemoveAt(0);
        }

        private static List<Stroke> Pop(List<List<Stroke>> stack)
        {
            int last = stack.Count - 1;
            List<Stroke> value = stack[last];
            stack.RemoveAt(last);
            return value;
        }

        private static void Restore(Ui.Comp c, List<Stroke> strokes)
        {
            c.DrawRestoring = true;
            try
            {
                c.DrawInk.Strokes.Clear();
                foreach (Stroke s in strokes)
                    c.DrawInk.Strokes.Add(s);
            }
            finally
            {
                c.DrawRestoring = false;
            }
        }

        private static void Notify(Ui.Comp c)
        {
            if (c.DrawInk == null) return;
            Bridge.Raise(c.Id, Const.EV_DRAW_CHANGED, c.DrawInk.Strokes.Count, "");
        }

        private static void Save(Ui.Comp c, string path)
        {
            if (c.DrawRoot == null || string.IsNullOrEmpty(path)) return;
            try
            {
                double w = c.DrawRoot.ActualWidth;
                double h = c.DrawRoot.ActualHeight;
                if (w < 1 || h < 1) return;

                // 文本/图片是 Canvas 子元素，先强制布局再渲染，避免刚加完就保存
                // 时新子元素还没 Arranged。
                c.DrawRoot.Measure(new Size(w, h));
                c.DrawRoot.Arrange(new Rect(0, 0, w, h));
                c.DrawRoot.UpdateLayout();

                RenderTargetBitmap bmp = new RenderTargetBitmap(
                    (int)Math.Ceiling(w), (int)Math.Ceiling(h), 96, 96, PixelFormats.Pbgra32);
                bmp.Render(c.DrawRoot);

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
                Bridge.Log("draw save: " + ex.Message);
            }
        }
    }
}
