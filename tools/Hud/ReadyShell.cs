using System.Drawing;
using System.Drawing.Drawing2D;

partial class Details {
    // Shared by the Flak 88 and tank reload display. Keep the original
    // 64-unit canvas and centre line so the ready effect stays registered.
    static Bitmap ReadyShell() {
        using (var large = new Bitmap(1024,1024))
        using (var g = Graphics.FromImage(large))
        using (var profile = new GraphicsPath())
        using (var metal = new LinearGradientBrush(new PointF(24,0),new PointF(37,0),Color.Black,Color.White))
        using (var edge = new Pen(Color.FromArgb(95,18,19,21),.48f))
        using (var light = new Pen(Color.FromArgb(95,255,255,255),.34f)) {
            g.ScaleTransform(16,16);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            profile.AddBezier(30.5f,.45f,26.8f,5.6f,24.9f,11.4f,24.9f,20.2f);
            profile.AddLines(new PointF[]{new PointF(24.9f,20.2f),new PointF(24.5f,21),new PointF(24.5f,57.7f),
                new PointF(25.3f,58.4f),new PointF(25.3f,59.2f),new PointF(24.3f,59.6f),new PointF(24.3f,61),
                new PointF(36.7f,61),new PointF(36.7f,59.6f),new PointF(35.7f,59.2f),new PointF(35.7f,58.4f),
                new PointF(36.5f,57.7f),new PointF(36.5f,21),new PointF(36.1f,20.2f)});
            profile.AddBezier(36.1f,20.2f,36.1f,11.4f,34.2f,5.6f,30.5f,.45f);
            profile.CloseFigure();
            var blend = new ColorBlend();
            blend.Positions = new float[]{0,.10f,.18f,.31f,.55f,.71f,.86f,.91f,1};
            blend.Colors = System.Array.ConvertAll(new int[]{48,190,124,83,166,130,220,251,73},
                delegate(int c){return Color.FromArgb(150,c,c,c);});
            metal.InterpolationColors = blend;
            g.FillPath(metal,profile);
            g.DrawPath(edge,profile);
            g.SetClip(profile);
            using (var shine=new SolidBrush(Color.FromArgb(63,255,255,255))) {
                g.FillRectangle(shine,24,0,13,7);
                g.FillRectangle(shine,24,52,13,3.2f);
            }
            foreach (float y in new float[]{7,20.4f,22,52,55.2f,58,59.4f}) {
                g.DrawLine(edge,24,y,37,y);
                g.DrawLine(light,24,y+.46f,37,y+.46f);
            }
            g.ResetClip();
            return size(large,512,512);
        }
    }
}
