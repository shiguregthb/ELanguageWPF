using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Threading;

namespace ELanguageWPF
{
    // E07 WPF变换：不可见控制器，对目标组件应用静态旋转/缩放/平移/倾斜。
    internal static class Trans
    {
        internal static FrameworkElement Build(Ui.Comp c)
        {
            Border root = new Border();
            root.Background = Brushes.Transparent;
            root.IsHitTestVisible = false;

            if (c.Prop.TransAutoApply != 0)
            {
                root.Dispatcher.BeginInvoke(new Action(delegate { Apply(c); }),
                                            DispatcherPriority.Background);
            }
            return root;
        }

        internal static void Command(Ui.Comp c, int id)
        {
            if (id == 1400) Apply(c);
            else if (id == 1401) Reset(c);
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
            return g;
        }

        private static T FindOrAdd<T>(TransformGroup g) where T : Transform, new()
        {
            foreach (Transform t in g.Children)
            {
                T hit = t as T;
                if (hit != null) return hit;
            }
            T made = new T();
            g.Children.Add(made);
            return made;
        }

        private static void FindExisting<T>(TransformGroup g, Action<T> set) where T : Transform
        {
            foreach (Transform t in g.Children)
            {
                T hit = t as T;
                if (hit != null) { set(hit); return; }
            }
        }

        internal static void Apply(Ui.Comp c)
        {
            if (c.Prop.TransTarget == 0) return;
            Ui.Comp target = Ui.FindByHwnd((IntPtr)c.Prop.TransTarget);
            if (target == null || target.Element == null) return;

            FrameworkElement el = target.Element;
            TransformGroup g = EnsureGroup(el);
            el.RenderTransformOrigin = new Point(
                Math.Max(0, Math.Min(1, c.Prop.TransOriginX)),
                Math.Max(0, Math.Min(1, c.Prop.TransOriginY)));

            RotateTransform rt = FindOrAdd<RotateTransform>(g);
            rt.Angle = c.Prop.TransRotate;

            ScaleTransform st = FindOrAdd<ScaleTransform>(g);
            st.ScaleX = c.Prop.TransScaleX;
            st.ScaleY = c.Prop.TransScaleY;

            SkewTransform sk = FindOrAdd<SkewTransform>(g);
            sk.AngleX = c.Prop.TransSkewX;
            sk.AngleY = c.Prop.TransSkewY;

            TranslateTransform tr = FindOrAdd<TranslateTransform>(g);
            tr.X = c.Prop.TransTranslateX;
            tr.Y = c.Prop.TransTranslateY;
        }

        internal static void Reset(Ui.Comp c)
        {
            if (c.Prop.TransTarget == 0) return;
            Ui.Comp target = Ui.FindByHwnd((IntPtr)c.Prop.TransTarget);
            if (target == null || target.Element == null) return;

            FrameworkElement el = target.Element;
            TransformGroup g = el.RenderTransform as TransformGroup;
            if (g == null) return;

            FindExisting<RotateTransform>(g, delegate(RotateTransform t) { t.Angle = 0; });
            FindExisting<ScaleTransform>(g, delegate(ScaleTransform t) { t.ScaleX = 1; t.ScaleY = 1; });
            FindExisting<SkewTransform>(g, delegate(SkewTransform t) { t.AngleX = 0; t.AngleY = 0; });
            FindExisting<TranslateTransform>(g, delegate(TranslateTransform t) { t.X = 0; t.Y = 0; });
            el.RenderTransformOrigin = new Point(0.5, 0.5);

            c.Prop.TransRotate = 0;
            c.Prop.TransScaleX = 1;
            c.Prop.TransScaleY = 1;
            c.Prop.TransTranslateX = 0;
            c.Prop.TransTranslateY = 0;
            c.Prop.TransSkewX = 0;
            c.Prop.TransSkewY = 0;
        }
    }
}
