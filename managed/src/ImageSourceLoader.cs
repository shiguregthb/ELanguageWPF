using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Text;
using System.Threading;
using System.Windows;

namespace ELanguageWPF
{
    // 本地/网络图片统一加载；网络下载在后台线程，回调回到 UI 线程。
    internal static class ImageSourceLoader
    {
        private static readonly Dictionary<string, AnimatedImage> s_cache =
            new Dictionary<string, AnimatedImage>(StringComparer.OrdinalIgnoreCase);

        static ImageSourceLoader()
        {
            // 老 .NET Framework 默认只开 TLS 1.0，很多图片 CDN 会直接拒绝。
            try
            {
                ServicePointManager.SecurityProtocol =
                    SecurityProtocolType.Tls12 | SecurityProtocolType.Tls11 | SecurityProtocolType.Tls;
                ServicePointManager.Expect100Continue = false;
            }
            catch { }
        }

        private static WebClient NewClient()
        {
            WebClient wc = new WebClient();
            wc.Headers[HttpRequestHeader.UserAgent] =
                "Mozilla/5.0 (Windows NT 10.0; Win64; x64) ELanguageWPF/1.0";
            wc.Encoding = System.Text.Encoding.UTF8;
            return wc;
        }

        public static void Load(string source, Action<AnimatedImage> done)
        {
            Load(source, done, null);
        }

        public static void Load(string source, Action<AnimatedImage> done, string animName)
        {
            if (string.IsNullOrEmpty(source))
            {
                done(null);
                return;
            }
            string cacheKey = source + "|" + (animName ?? string.Empty);
            AnimatedImage cached;
            lock (s_cache)
            {
                if (s_cache.TryGetValue(cacheKey, out cached))
                {
                    done(cached);
                    return;
                }
            }
            Uri uri;
            if (Uri.TryCreate(source, UriKind.Absolute, out uri) &&
                (uri.Scheme == Uri.UriSchemeHttp || uri.Scheme == Uri.UriSchemeHttps))
            {
                ThreadPool.QueueUserWorkItem(delegate
                {
                    AnimatedImage img = LoadRemote(uri, animName);
                    lock (s_cache) { s_cache[cacheKey] = img; }
                    if (Application.Current != null)
                        Application.Current.Dispatcher.BeginInvoke(new Action(delegate { done(img); }));
                    else
                        done(img);
                });
                return;
            }
            ThreadPool.QueueUserWorkItem(delegate
            {
                AnimatedImage local = AnimatedImage.Load(source, animName);
                lock (s_cache) { s_cache[cacheKey] = local; }
                if (Application.Current != null)
                    Application.Current.Dispatcher.BeginInvoke(new Action(delegate { done(local); }));
                else
                    done(local);
            });
        }

        private static string GetCacheRoot()
        {
            string root = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "ELanguageWPF", "imagecache");
            try
            {
                Directory.CreateDirectory(root);
                string probe = Path.Combine(root, ".write-test");
                File.WriteAllText(probe, "1");
                File.Delete(probe);
                return root;
            }
            catch
            {
                string tmp = Path.Combine(Path.GetTempPath(), "ELanguageWPF", "imagecache");
                Directory.CreateDirectory(tmp);
                return tmp;
            }
        }

        private static AnimatedImage LoadRemote(Uri uri, string animName)
        {
            string cacheDir = Path.Combine(GetCacheRoot(),
                Hash(uri.AbsoluteUri + "|" + (animName ?? string.Empty)));
            string gafCache = Path.Combine(cacheDir, "anim.gaf");
            try
            {
                if (File.Exists(gafCache))
                    return AnimatedImage.Load(gafCache, animName);
                Directory.CreateDirectory(cacheDir);
                using (WebClient wc = NewClient())
                {
                    byte[] data = wc.DownloadData(uri);
                    if (data.Length >= 3 && data[0] == (byte)'F' && data[1] == (byte)'A' &&
                        data[2] == (byte)'G')
                    {
                        File.WriteAllBytes(gafCache, data);
                        // GAF 的贴图集是独立 PNG，需要按配置里的相对路径一并下载。
                        foreach (string rel in GafDecoder.GetAtlasSources(gafCache))
                        {
                            try
                            {
                                Uri atlasUri = new Uri(uri, rel.Replace('\\', '/'));
                                byte[] atlas = wc.DownloadData(atlasUri);
                                string local = Path.Combine(cacheDir,
                                    rel.Replace('/', Path.DirectorySeparatorChar)
                                       .TrimStart(Path.DirectorySeparatorChar));
                                string dir = Path.GetDirectoryName(local);
                                if (!string.IsNullOrEmpty(dir))
                                    Directory.CreateDirectory(dir);
                                File.WriteAllBytes(local, atlas);
                            }
                            catch { }
                        }
                        return AnimatedImage.Load(gafCache, animName);
                    }

                    string ext = Path.GetExtension(uri.AbsolutePath);
                    if (string.IsNullOrEmpty(ext))
                        ext = ".png";
                    string path = Path.Combine(cacheDir, "image" + ext);
                    File.WriteAllBytes(path, data);
                    return AnimatedImage.Load(path);
                }
            }
            catch (Exception ex)
            {
                AnimatedImage bad = new AnimatedImage();
                bad.Error = ex.Message;
                return bad;
            }
        }

        private static string Hash(string s)
        {
            using (System.Security.Cryptography.SHA1 sha =
                System.Security.Cryptography.SHA1.Create())
            {
                byte[] h = sha.ComputeHash(System.Text.Encoding.UTF8.GetBytes(s));
                StringBuilder sb = new StringBuilder();
                foreach (byte b in h) sb.Append(b.ToString("x2"));
                return sb.ToString();
            }
        }
    }
}

