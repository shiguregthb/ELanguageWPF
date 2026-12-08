using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Windows;

namespace ELanguageWPF
{
    // 本地/网络图片统一加载；网络下载在后台线程，回调回到 UI 线程。
    internal static class ImageSourceLoader
    {
        private static readonly Dictionary<string, AnimatedImage> s_cache =
            new Dictionary<string, AnimatedImage>(StringComparer.OrdinalIgnoreCase);

        public static void Load(string source, Action<AnimatedImage> done)
        {
            if (string.IsNullOrEmpty(source))
            {
                done(null);
                return;
            }
            AnimatedImage cached;
            lock (s_cache)
            {
                if (s_cache.TryGetValue(source, out cached))
                {
                    done(cached);
                    return;
                }
            }
            Uri uri;
            if (Uri.TryCreate(source, UriKind.Absolute, out uri) &&
                (uri.Scheme == Uri.UriSchemeHttp || uri.Scheme == Uri.UriSchemeHttps))
            {
                string ext = Path.GetExtension(uri.AbsolutePath);
                if (string.IsNullOrEmpty(ext))
                    ext = ".png";
                if (ext.Equals(".gaf", StringComparison.OrdinalIgnoreCase))
                {
                    AnimatedImage bad = new AnimatedImage();
                    bad.Error = "远程 GAF 需要连同图集一起下载，请使用本地 .gaf";
                    done(bad);
                    return;
                }
                WebClient wc = new WebClient();
                wc.DownloadDataCompleted += delegate(object s, DownloadDataCompletedEventArgs e)
                {
                    AnimatedImage img;
                    if (e.Error != null)
                    {
                        img = new AnimatedImage();
                        img.Error = e.Error.Message;
                    }
                    else
                    {
                        string tmp = Path.Combine(Path.GetTempPath(),
                            "elwp-" + Guid.NewGuid().ToString("N") + ext);
                        try
                        {
                            File.WriteAllBytes(tmp, e.Result);
                            img = AnimatedImage.Load(tmp);
                        }
                        catch (Exception ex)
                        {
                            img = new AnimatedImage();
                            img.Error = ex.Message;
                        }
                        finally
                        {
                            try { File.Delete(tmp); } catch { }
                        }
                    }
                    lock (s_cache) { s_cache[source] = img; }
                    if (Application.Current != null)
                        Application.Current.Dispatcher.BeginInvoke(new Action(delegate { done(img); }));
                    else
                        done(img);
                };
                try
                {
                    wc.DownloadDataAsync(uri);
                }
                catch (Exception ex)
                {
                    AnimatedImage bad = new AnimatedImage();
                    bad.Error = ex.Message;
                    done(bad);
                }
                return;
            }
            AnimatedImage local = AnimatedImage.Load(source);
            lock (s_cache) { s_cache[source] = local; }
            done(local);
        }
    }
}
