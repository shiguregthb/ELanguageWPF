using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Animation;
using System.Windows.Threading;

namespace ELanguageWPF
{
    // E06 WPF动画：一个不可见的控制器，把目标组件的某个属性从 A 动到 B。
    // 支持透明度 / 左边 / 顶边 / 宽度 / 高度 / 旋转 / 缩放X / 缩放Y。
    internal static class Animation
    {
        internal static FrameworkElement Build(Ui.Comp c)
        {
            Border root = new Border();
            root.Background = Brushes.Transparent;
            root.IsHitTestVisible = false;

            if (c.Prop.AnimAutoStart != 0)
            {
                root.Dispatcher.BeginInvoke(new Action(delegate { Start(c); }),
                                            DispatcherPriority.Background);
            }
            return root;
        }

        internal static void Command(Ui.Comp c, int id)
        {
            switch (id)
            {
                case 1300: Start(c); break;
                case 1301: Pause(c); break;
                case 1302: Resume(c); break;
                case 1303: Stop(c); break;
            }
        }

        internal static void Pause(Ui.Comp c)
        {
            FrameworkElement fe = c.AnimTargetObj as FrameworkElement;
            if (c.AnimStoryboard == null || fe == null) return;
            try { c.AnimStoryboard.Pause(fe); } catch { }
        }

        internal static void Resume(Ui.Comp c)
        {
            FrameworkElement fe = c.AnimTargetObj as FrameworkElement;
            if (c.AnimStoryboard == null || fe == null) return;
            try { c.AnimStoryboard.Resume(fe); } catch { }
        }

        internal static void Stop(Ui.Comp c)
        {
            FrameworkElement fe = c.AnimTargetObj as FrameworkElement;
            if (c.AnimStoryboard != null && fe != null)
            {
                try { c.AnimStoryboard.Stop(fe); } catch { }
            }
            c.AnimStoryboard = null;
            c.AnimTargetObj = null;
            c.AnimPlaying = false;
        }

        private static IEasingFunction Ease(int kind)
        {
            switch (kind)
            {
                case 1: return new QuadraticEase { EasingMode = EasingMode.EaseIn };
                case 2: return new QuadraticEase { EasingMode = EasingMode.EaseOut };
                case 3: return new QuadraticEase { EasingMode = EasingMode.EaseInOut };
                case 4: return new BackEase { EasingMode = EasingMode.EaseOut, Amplitude = 0.3 };
                default: return null;
            }
        }

        private static TransformGroup EnsureGroup(FrameworkElement el)
        {
            TransformGroup g = el.RenderTransform as TransformGroup;
            if (g == null)
            {
                g = new TransformGroup();
                if (el.RenderTransform != null)
                    g.Children.Add(el.RenderTransform);
                el.RenderTransform = g;
            }
            el.RenderTransformOrigin = new Point(0.5, 0.5);
            return g;
        }

        private static RotateTransform EnsureRotate(FrameworkElement el)
        {
            TransformGroup g = EnsureGroup(el);
            foreach (Transform t in g.Children)
            {
                RotateTransform r = t as RotateTransform;
                if (r != null) return r;
            }
            RotateTransform rt = new RotateTransform(0);
            g.Children.Add(rt);
            return rt;
        }

        private static ScaleTransform EnsureScale(FrameworkElement el)
        {
            TransformGroup g = EnsureGroup(el);
            foreach (Transform t in g.Children)
            {
                ScaleTransform s = t as ScaleTransform;
                if (s != null) return s;
            }
            ScaleTransform st = new ScaleTransform(1, 1);
            g.Children.Add(st);
            return st;
        }

        internal static void Start(Ui.Comp c)
        {
            Stop(c);
            if (c.Prop.AnimTarget == 0) return;

            Ui.Comp target = Ui.FindByHwnd((IntPtr)c.Prop.AnimTarget);
            if (target == null || target.Element == null) return;

            FrameworkElement el = target.Element;
            string path;

            switch (c.Prop.AnimProp)
            {
                case 1: path = "(Canvas.Left)"; break;
                case 2: path = "(Canvas.Top)"; break;
                case 3: path = "Width"; break;
                case 4: path = "Height"; break;
                case 5:
                {
                    RotateTransform rt = EnsureRotate(el);
                    TransformGroup g = (TransformGroup)el.RenderTransform;
                    path = "(UIElement.RenderTransform).(TransformGroup.Children)[" +
                           g.Children.IndexOf(rt) + "].(RotateTransform.Angle)";
                    break;
                }
                case 6:
                {
                    ScaleTransform st = EnsureScale(el);
                    TransformGroup g = (TransformGroup)el.RenderTransform;
                    path = "(UIElement.RenderTransform).(TransformGroup.Children)[" +
                           g.Children.IndexOf(st) + "].(ScaleTransform.ScaleX)";
                    break;
                }
                case 7:
                {
                    ScaleTransform st = EnsureScale(el);
                    TransformGroup g = (TransformGroup)el.RenderTransform;
                    path = "(UIElement.RenderTransform).(TransformGroup.Children)[" +
                           g.Children.IndexOf(st) + "].(ScaleTransform.ScaleY)";
                    break;
                }
                default: path = "Opacity"; break;
            }

            DoubleAnimation da = new DoubleAnimation();
            da.From = c.Prop.AnimFrom;
            da.To = c.Prop.AnimTo;
            da.Duration = new Duration(TimeSpan.FromMilliseconds(Math.Max(1, c.Prop.AnimDuration)));
            da.BeginTime = TimeSpan.FromMilliseconds(Math.Max(0, c.Prop.AnimDelay));
            da.AutoReverse = c.Prop.AnimAutoReverse != 0;
            da.RepeatBehavior = c.Prop.AnimLoop != 0
                ? RepeatBehavior.Forever
                : new RepeatBehavior(1);
            da.EasingFunction = Ease(c.Prop.AnimEasing);

            Storyboard sb = new Storyboard();
            sb.Children.Add(da);
            Storyboard.SetTarget(da, el);
            Storyboard.SetTargetProperty(da, new PropertyPath(path));
            sb.Completed += delegate
            {
                if (c.AnimStoryboard == sb)
                {
                    c.AnimPlaying = false;
                    Bridge.Raise(c.Id, Const.EV_ANIM_DONE, 0, "");
                }
            };

            c.AnimStoryboard = sb;
            c.AnimTargetObj = el;
            c.AnimPlaying = true;
            try
            {
                sb.Begin(el, true);
            }
            catch (Exception ex)
            {
                Bridge.Log("anim start: " + ex.Message);
                Stop(c);
            }
        }
    }
}
