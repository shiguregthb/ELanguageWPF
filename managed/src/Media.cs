using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

namespace ELanguageWPF
{
    // E01 媒体播放器：FFmpeg CLI 解码 bgra 原始帧 -> WPF WriteableBitmap。
    // 这样 Alpha MOV（ProRes 4444 / QTRLE / PNG-in-MOV）能保留 alpha，
    // 不依赖 WPF MediaElement（它不支持 Alpha）。
    internal static class Media
    {
        private sealed class Info
        {
            public int W;
            public int H;
            public double Fps;
            public int DurationMs;
            public int Frames;
        }

        internal static FrameworkElement Build(Ui.Comp c)
        {
            bool transparent = c.Prop.MediaTransparent != 0;
            Border root = new Border();
            root.Background = transparent ? Brushes.Transparent : new SolidColorBrush(ColorFromRef(c.Prop.Bg));
            root.ClipToBounds = true;

            Grid grid = new Grid();
            grid.RowDefinitions.Add(new RowDefinition());
            grid.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
            root.Child = grid;

            Image image = new Image();
            image.Stretch = StretchOf(c.Prop.MediaStretch);
            image.HorizontalAlignment = HorizontalAlignment.Stretch;
            image.VerticalAlignment = VerticalAlignment.Stretch;
            image.SnapsToDevicePixels = true;
            RenderOptions.SetBitmapScalingMode(image, BitmapScalingMode.HighQuality);
            Grid.SetRow(image, 0);
            grid.Children.Add(image);
            c.MediaImage = image;

            Grid controls = new Grid();
            controls.Height = 30;
            controls.Visibility = c.Prop.MediaControls != 0 ? Visibility.Visible : Visibility.Collapsed;
            controls.Background = new SolidColorBrush(Color.FromArgb(190, 0, 0, 0));
            controls.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            controls.ColumnDefinitions.Add(new ColumnDefinition());
            controls.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            controls.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
            Grid.SetRow(controls, 1);
            grid.Children.Add(controls);

            Button play = new Button();
            play.Width = 30;
            play.Height = 30;
            play.Padding = new Thickness(0);
            play.Margin = new Thickness(0);
            play.Background = Brushes.Transparent;
            play.BorderThickness = new Thickness(0);
            play.Cursor = System.Windows.Input.Cursors.Hand;
            TextBlock glyph = new TextBlock();
            glyph.Text = "\u25B6";
            glyph.Foreground = Brushes.White;
            glyph.FontSize = 12;
            glyph.HorizontalAlignment = HorizontalAlignment.Center;
            glyph.VerticalAlignment = VerticalAlignment.Center;
            play.Content = glyph;
            play.Click += delegate { Toggle(c); };
            Grid.SetColumn(play, 0);
            controls.Children.Add(play);
            c.MediaPlayButton = play;
            c.MediaPlayGlyph = glyph;

            Slider slider = new Slider();
            slider.Minimum = 0;
            slider.Maximum = 1;
            slider.Value = 0;
            slider.IsMoveToPointEnabled = true;
            slider.Margin = new Thickness(4, 0, 6, 0);
            slider.VerticalAlignment = VerticalAlignment.Center;
            slider.PreviewMouseLeftButtonUp += delegate
            {
                if (c.MediaDurationMs > 0)
                    SeekTime(c, (int)slider.Value);
            };
            Grid.SetColumn(slider, 1);
            controls.Children.Add(slider);
            c.MediaSlider = slider;

            TextBlock time = new TextBlock();
            time.Foreground = Brushes.White;
            time.FontFamily = new FontFamily("Microsoft YaHei");
            time.FontSize = 11;
            time.VerticalAlignment = VerticalAlignment.Center;
            time.Margin = new Thickness(0, 0, 6, 0);
            time.Text = "00:00 / 00:00";
            Grid.SetColumn(time, 2);
            controls.Children.Add(time);
            c.MediaTimeText = time;

            TextBlock frameText = new TextBlock();
            frameText.Foreground = Brushes.White;
            frameText.FontFamily = new FontFamily("Microsoft YaHei");
            frameText.FontSize = 11;
            frameText.VerticalAlignment = VerticalAlignment.Center;
            frameText.Margin = new Thickness(0, 0, 8, 0);
            frameText.Visibility = c.Prop.MediaFrameMode != 0 ? Visibility.Visible : Visibility.Collapsed;
            frameText.Text = "帧 0 / 0";
            Grid.SetColumn(frameText, 3);
            controls.Children.Add(frameText);
            c.MediaFrameText = frameText;

            string file = Text.FromBytes(c.Prop.MediaFile);
            if (!string.IsNullOrEmpty(file))
                Open(c, file);
            else
                RefreshLabels(c);
            return root;
        }

        internal static void Command(Ui.Comp c, int id, int value, string text)
        {
            switch (id)
            {
                case 900: Open(c, text); break;
                case 901: Play(c); break;
                case 902: Pause(c); break;
                case 903: Stop(c); break;
                case 904: SeekTime(c, value); break;
                case 905: SeekFrame(c, value); break;
                case 906: Export(c, value, text); break;
                case 907: ExportFrame(c, value, text); break;
                case 908: c.Prop.MediaVolume = value; Apply(c); break;
            }
        }

        internal static void Open(Ui.Comp c, string path)
        {
            Stop(c);
            c.MediaFile = path;
            c.MediaPlaying = false;
            c.MediaPaused = false;
            if (string.IsNullOrEmpty(path))
            {
                RefreshLabels(c);
                return;
            }
            if (!File.Exists(path))
            {
                Error(c, "文件不存在: " + path);
                return;
            }

            int gen = ++c.MediaGeneration;
            Thread t = new Thread(delegate()
            {
                Info info = Probe(path);
                if (c.MediaImage == null)
                    return;
                c.MediaImage.Dispatcher.BeginInvoke(new Action(delegate
                {
                    if (gen != c.MediaGeneration)
                        return;
                    if (info.W <= 0 || info.H <= 0)
                    {
                        Error(c, "无法解析视频流");
                        return;
                    }
                    c.MediaWidth = info.W;
                    c.MediaHeight = info.H;
                    c.MediaFps = info.Fps > 0 ? info.Fps : 25;
                    c.MediaDurationMs = info.DurationMs;
                    c.MediaTotalFrames = info.Frames > 0 ? info.Frames : (int)Math.Round(info.DurationMs * c.MediaFps / 1000.0);
                    c.MediaBitmap = new WriteableBitmap(info.W, info.H, 96, 96, PixelFormats.Bgra32, null);
                    c.MediaImage.Source = c.MediaBitmap;
                    c.MediaFrameIndex = 0;
                    Bridge.Raise(c.Id, Const.EV_MEDIA_OPEN, c.MediaDurationMs,
                                 c.MediaTotalFrames.ToString(CultureInfo.InvariantCulture));
                    RefreshLabels(c);
                    if (c.Prop.MediaAutoplay != 0)
                        StartAt(c, 0, false);
                    else
                        StartAt(c, 0, true);
                }), DispatcherPriority.Background);
            });
            t.IsBackground = true;
            t.Start();
        }

        internal static void Play(Ui.Comp c)
        {
            if (string.IsNullOrEmpty(c.MediaFile) || c.MediaImage == null)
                return;
            if (c.MediaPlaying)
                return;
            int start = c.MediaPaused ? c.Prop.MediaTime : c.Prop.MediaTime;
            StartAt(c, start, false);
        }

        internal static void Pause(Ui.Comp c)
        {
            if (!c.MediaPlaying)
                return;
            StopProcess(c);
            c.MediaPlaying = false;
            c.MediaPaused = true;
            c.Prop.MediaTime = CurrentTime(c);
            c.Prop.MediaFrame = c.MediaFrameIndex;
            try { if (c.MediaAudio != null) c.MediaAudio.Pause(); } catch { }
            RefreshLabels(c);
            SetGlyph(c, "\u25B6");
        }

        internal static void Stop(Ui.Comp c)
        {
            StopProcess(c);
            c.MediaPlaying = false;
            c.MediaPaused = false;
            c.MediaFrameIndex = 0;
            c.Prop.MediaTime = 0;
            c.Prop.MediaFrame = 0;
            try { if (c.MediaAudio != null) { c.MediaAudio.Stop(); c.MediaAudio.Close(); c.MediaAudio = null; } } catch { }
            RefreshLabels(c);
            SetGlyph(c, "\u25B6");
        }

        internal static void Destroy(Ui.Comp c)
        {
            c.MediaGeneration++;
            StopProcess(c);
            try { if (c.MediaAudio != null) { c.MediaAudio.Stop(); c.MediaAudio.Close(); } } catch { }
            c.MediaAudio = null;
        }

        internal static void Apply(Ui.Comp c)
        {
            if (c.MediaImage != null)
                c.MediaImage.Stretch = StretchOf(c.Prop.MediaStretch);
            if (c.MediaAudio != null)
            {
                try
                {
                    c.MediaAudio.Volume = c.Prop.MediaMute != 0 ? 0 : Math.Max(0, Math.Min(100, c.Prop.MediaVolume)) / 100.0;
                }
                catch { }
            }
        }

        internal static void RefreshLabels(Ui.Comp c)
        {
            if (c.MediaSlider != null)
            {
                c.MediaSuppressSlider = true;
                int dur = c.MediaDurationMs > 0 ? c.MediaDurationMs : 0;
                c.MediaSlider.Maximum = Math.Max(1, dur);
                c.MediaSlider.Value = Math.Max(0, Math.Min(dur, c.Prop.MediaTime));
                c.MediaSuppressSlider = false;
            }
            if (c.MediaTimeText != null)
            {
                c.MediaTimeText.Text = TimeText(c.Prop.MediaTime) + " / " + TimeText(c.MediaDurationMs);
                c.MediaTimeText.Visibility = c.Prop.MediaFrameMode != 0 ? Visibility.Collapsed : Visibility.Visible;
            }
            if (c.MediaFrameText != null)
            {
                c.MediaFrameText.Text = "帧 " + c.Prop.MediaFrame + " / " + c.MediaTotalFrames;
                c.MediaFrameText.Visibility = c.Prop.MediaFrameMode != 0 ? Visibility.Visible : Visibility.Collapsed;
            }
        }

        private static void Toggle(Ui.Comp c)
        {
            if (c.MediaPlaying)
                Pause(c);
            else
                Play(c);
        }

        private static void StartAt(Ui.Comp c, int startMs, bool oneFrame)
        {
            StopProcess(c);
            if (c.MediaBitmap == null)
                return;
            int gen = ++c.MediaGeneration;
            c.MediaFrameIndex = Math.Max(0, (int)Math.Round(startMs * c.MediaFps / 1000.0));
            c.Prop.MediaTime = Math.Max(0, startMs);
            c.Prop.MediaFrame = c.MediaFrameIndex;
            c.MediaPaused = oneFrame;
            c.MediaPlaying = !oneFrame;

            string ff = FindFfmpeg();
            if (ff == null)
            {
                Error(c, "未找到 ffmpeg.exe；请设置 ELWP_FFMPEG 或放到 runtime\\ffmpeg\\ffmpeg.exe");
                return;
            }

            string args = "-v error ";
            if (startMs > 0)
                args += "-ss " + (startMs / 1000.0).ToString("0.###", CultureInfo.InvariantCulture) + " ";
            if (!oneFrame)
                args += "-re ";
            args += "-i \"" + c.MediaFile + "\" ";
            if (oneFrame)
                args += "-frames:v 1 ";
            args += "-an -sn -f rawvideo -pix_fmt bgra -";

            try
            {
                ProcessStartInfo psi = new ProcessStartInfo(ff, args);
                psi.UseShellExecute = false;
                psi.CreateNoWindow = true;
                psi.RedirectStandardOutput = true;
                psi.RedirectStandardError = true;
                Process p = new Process();
                p.StartInfo = psi;
                p.Start();
                c.MediaProcess = p;
                if (!oneFrame && c.Prop.MediaMute == 0)
                    StartAudio(c, startMs);

                int w = c.MediaWidth, h = c.MediaHeight;
                int stride = w * 4;
                byte[] buf = new byte[stride * h];
                Thread reader = new Thread(delegate()
                {
                    try
                    {
                        Stream s = p.StandardOutput.BaseStream;
                        while (gen == c.MediaGeneration)
                        {
                            int read = 0;
                            while (read < buf.Length)
                            {
                                int n = s.Read(buf, read, buf.Length - read);
                                if (n <= 0)
                                    break;
                                read += n;
                            }
                            if (read < buf.Length)
                                break;
                            byte[] frame = (byte[])buf.Clone();
                            int frameIndex = c.MediaFrameIndex;
                            c.MediaImage.Dispatcher.BeginInvoke(new Action(delegate
                            {
                                if (gen != c.MediaGeneration)
                                    return;
                                try
                                {
                                    c.MediaBitmap.WritePixels(new Int32Rect(0, 0, w, h), frame, stride, 0);
                                }
                                catch { }
                                c.Prop.MediaTime = (int)Math.Round(frameIndex * 1000.0 / c.MediaFps);
                                c.Prop.MediaFrame = frameIndex;
                                c.MediaFrameIndex = frameIndex + 1;
                                RefreshLabels(c);
                                int step = Math.Max(1, (int)(c.MediaFps / 10));
                                if (frameIndex % step == 0)
                                    Bridge.Raise(c.Id, Const.EV_MEDIA_POS, c.Prop.MediaTime,
                                                 frameIndex.ToString(CultureInfo.InvariantCulture));
                                if (c.MediaAudio != null && c.MediaPlaying)
                                {
                                    try
                                    {
                                        double drift = Math.Abs(c.MediaAudio.Position.TotalMilliseconds - c.Prop.MediaTime);
                                        if (drift > 350)
                                            c.MediaAudio.Position = TimeSpan.FromMilliseconds(c.Prop.MediaTime);
                                    }
                                    catch { }
                                }
                            }), DispatcherPriority.Render);
                        }
                    }
                    catch (Exception ex)
                    {
                        c.MediaImage.Dispatcher.BeginInvoke(new Action(delegate
                        {
                            if (gen == c.MediaGeneration)
                                Error(c, ex.Message);
                        }));
                    }
                    finally
                    {
                        try { p.WaitForExit(50); } catch { }
                        c.MediaImage.Dispatcher.BeginInvoke(new Action(delegate
                        {
                            if (gen != c.MediaGeneration)
                                return;
                            if (c.MediaPaused)
                                return;
                            if (c.Prop.MediaLoop != 0 && !string.IsNullOrEmpty(c.MediaFile))
                            {
                                StartAt(c, 0, false);
                                return;
                            }
                            c.MediaPlaying = false;
                            c.MediaPaused = false;
                            SetGlyph(c, "\u25B6");
                            Bridge.Raise(c.Id, Const.EV_MEDIA_POS, c.MediaDurationMs,
                                         c.MediaTotalFrames.ToString(CultureInfo.InvariantCulture));
                            Bridge.Raise(c.Id, Const.EV_MEDIA_END, 0, "");
                        }), DispatcherPriority.Background);
                    }
                });
                reader.IsBackground = true;
                c.MediaThread = reader;
                reader.Start();
                SetGlyph(c, oneFrame ? "\u25B6" : "\u23F8");
            }
            catch (Exception ex)
            {
                Error(c, ex.Message);
            }
        }

        private static void StartAudio(Ui.Comp c, int startMs)
        {
            try
            {
                if (c.MediaAudio == null)
                {
                    c.MediaAudio = new System.Windows.Media.MediaPlayer();
                    c.MediaAudio.Open(new Uri(c.MediaFile, UriKind.Absolute));
                }
                c.MediaAudio.Volume = c.Prop.MediaMute != 0 ? 0 : Math.Max(0, Math.Min(100, c.Prop.MediaVolume)) / 100.0;
                if (startMs > 0)
                    c.MediaAudio.Position = TimeSpan.FromMilliseconds(startMs);
                c.MediaAudio.Play();
            }
            catch { }
        }

        private static void StopProcess(Ui.Comp c)
        {
            c.MediaGeneration++;
            Process p = c.MediaProcess;
            c.MediaProcess = null;
            if (p != null)
            {
                try { if (!p.HasExited) p.Kill(); } catch { }
                try { p.Dispose(); } catch { }
            }
            try { if (c.MediaAudio != null) c.MediaAudio.Pause(); } catch { }
        }

        private static int CurrentTime(Ui.Comp c)
        {
            return Math.Max(0, c.Prop.MediaTime);
        }

        internal static void SeekTime(Ui.Comp c, int ms)
        {
            if (c.MediaImage == null || string.IsNullOrEmpty(c.MediaFile))
                return;
            ms = Math.Max(0, Math.Min(Math.Max(0, c.MediaDurationMs), ms));
            bool wasPlaying = c.MediaPlaying;
            bool wasPaused = c.MediaPaused;
            StopProcess(c);
            c.Prop.MediaTime = ms;
            c.Prop.MediaFrame = (int)Math.Round(ms * c.MediaFps / 1000.0);
            RefreshLabels(c);
            if (wasPlaying || wasPaused)
                StartAt(c, ms, !wasPlaying);
        }

        internal static void SeekFrame(Ui.Comp c, int frame)
        {
            double fps = c.MediaFps > 0 ? c.MediaFps : 25;
            int ms = (int)Math.Round(Math.Max(0, frame) * 1000.0 / fps);
            SeekTime(c, ms);
        }

        private static void Export(Ui.Comp c, int timeMs, string path)
        {
            if (string.IsNullOrEmpty(path))
                return;
            if (string.IsNullOrEmpty(c.MediaFile))
            {
                Error(c, "没有打开媒体文件");
                return;
            }
            string ff = FindFfmpeg();
            if (ff == null)
            {
                Error(c, "未找到 ffmpeg.exe");
                return;
            }
            try
            {
                string dir = Path.GetDirectoryName(path);
                if (!string.IsNullOrEmpty(dir) && !Directory.Exists(dir))
                    Directory.CreateDirectory(dir);
                string args = "-y -v error ";
                if (timeMs > 0)
                    args += "-ss " + (timeMs / 1000.0).ToString("0.###", CultureInfo.InvariantCulture) + " ";
                args += "-i \"" + c.MediaFile + "\" -frames:v 1 -pix_fmt rgba \"" + path + "\"";
                ProcessStartInfo psi = new ProcessStartInfo(ff, args);
                psi.UseShellExecute = false;
                psi.CreateNoWindow = true;
                psi.RedirectStandardError = true;
                Process p = Process.Start(psi);
                string err = p.StandardError.ReadToEnd();
                p.WaitForExit();
                if (p.ExitCode != 0)
                    Error(c, "导出失败: " + err.Trim());
            }
            catch (Exception ex)
            {
                Error(c, ex.Message);
            }
        }

        private static void ExportFrame(Ui.Comp c, int frame, string path)
        {
            if (string.IsNullOrEmpty(path) || string.IsNullOrEmpty(c.MediaFile))
            {
                Error(c, "没有打开媒体文件");
                return;
            }
            string ff = FindFfmpeg();
            if (ff == null)
            {
                Error(c, "未找到 ffmpeg.exe");
                return;
            }
            try
            {
                string dir = Path.GetDirectoryName(path);
                if (!string.IsNullOrEmpty(dir) && !Directory.Exists(dir))
                    Directory.CreateDirectory(dir);
                // 精确帧：从文件头解码到第 N 帧，避免 -ss 落在关键帧上。
                string filter = "select=eq(n\\," + Math.Max(0, frame) + ")";
                string args = "-y -v error -i \"" + c.MediaFile + "\" -vf \"" + filter +
                              "\" -vsync 0 -frames:v 1 -pix_fmt rgba \"" + path + "\"";
                ProcessStartInfo psi = new ProcessStartInfo(ff, args);
                psi.UseShellExecute = false;
                psi.CreateNoWindow = true;
                psi.RedirectStandardError = true;
                Process p = Process.Start(psi);
                string err = p.StandardError.ReadToEnd();
                p.WaitForExit();
                if (p.ExitCode != 0)
                    Error(c, "导出帧失败: " + err.Trim());
            }
            catch (Exception ex)
            {
                Error(c, ex.Message);
            }
        }

        private static Info Probe(string path)
        {
            Info info = new Info();
            string ff = FindFfmpeg();
            if (ff == null)
                return info;
            try
            {
                ProcessStartInfo psi = new ProcessStartInfo(ff, "-hide_banner -i \"" + path + "\"");
                psi.UseShellExecute = false;
                psi.CreateNoWindow = true;
                psi.RedirectStandardError = true;
                psi.RedirectStandardOutput = true;
                Process p = Process.Start(psi);
                string err = p.StandardError.ReadToEnd();
                p.WaitForExit();

                Match m = Regex.Match(err, @"(\d{2,5})x(\d{2,5})");
                if (m.Success)
                {
                    info.W = int.Parse(m.Groups[1].Value);
                    info.H = int.Parse(m.Groups[2].Value);
                }
                m = Regex.Match(err, @"([\d.]+) fps");
                if (m.Success)
                    double.TryParse(m.Groups[1].Value, NumberStyles.Float, CultureInfo.InvariantCulture, out info.Fps);
                m = Regex.Match(err, @"Duration:\s*(\d+):(\d+):([\d.]+)");
                if (m.Success)
                {
                    int hh = int.Parse(m.Groups[1].Value);
                    int mm = int.Parse(m.Groups[2].Value);
                    double ss = double.Parse(m.Groups[3].Value, CultureInfo.InvariantCulture);
                    info.DurationMs = (int)Math.Round((hh * 3600 + mm * 60 + ss) * 1000);
                }
                if (info.Fps <= 0) info.Fps = 25;
                if (info.DurationMs > 0)
                    info.Frames = (int)Math.Round(info.DurationMs * info.Fps / 1000.0);
            }
            catch { }
            return info;
        }

        private static string FindFfmpeg()
        {
            string env = Environment.GetEnvironmentVariable("ELWP_FFMPEG");
            if (!string.IsNullOrEmpty(env) && File.Exists(env))
                return env;
            string[] roots = new string[]
            {
                AppDomain.CurrentDomain.BaseDirectory,
                Path.GetDirectoryName(typeof(Media).Assembly.Location),
                Directory.GetCurrentDirectory()
            };
            foreach (string root in roots)
            {
                if (string.IsNullOrEmpty(root)) continue;
                string p = Path.Combine(root, "runtime", "ffmpeg", "ffmpeg.exe");
                if (File.Exists(p)) return p;
                p = Path.Combine(root, "ffmpeg.exe");
                if (File.Exists(p)) return p;
            }
            return "ffmpeg.exe";
        }

        private static Stretch StretchOf(int mode)
        {
            switch (mode)
            {
                case 1: return Stretch.UniformToFill;
                case 2: return Stretch.None;
                case 3: return Stretch.Fill;
                default: return Stretch.Uniform;
            }
        }

        private static Color ColorFromRef(uint c)
        {
            return Color.FromRgb((byte)(c & 0xFF), (byte)((c >> 8) & 0xFF), (byte)((c >> 16) & 0xFF));
        }

        private static string TimeText(int ms)
        {
            if (ms < 0) ms = 0;
            int s = ms / 1000;
            return (s / 60).ToString("00") + ":" + (s % 60).ToString("00");
        }

        private static void SetGlyph(Ui.Comp c, string glyph)
        {
            if (c.MediaPlayGlyph != null)
                c.MediaPlayGlyph.Text = glyph;
        }

        private static void Error(Ui.Comp c, string msg)
        {
            Bridge.Log("media: " + msg);
            Bridge.Raise(c.Id, Const.EV_MEDIA_ERR, 0, msg);
        }
    }
}
