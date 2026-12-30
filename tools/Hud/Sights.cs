using System;
using System.Drawing;
using System.Drawing.Drawing2D;

partial class Details {
    // CoD draws both axes in three-pixel strips. Use the full strip
    // without modifying the scope mask, post position or horizontal gap.
    static Bitmap ScopeLine() {
        var line = new Bitmap(8,8);
        using (var g = Graphics.FromImage(line)) g.Clear(Color.White);
        return line;
    }

    static Bitmap Sight(string name) {
        var result = new Bitmap(256,256);
        using (var g = Graphics.FromImage(result))
        using (var shade = new SolidBrush(Color.FromArgb(150,0,0,0))) {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.Half;
            g.ScaleTransform(8,8);
            g.TranslateTransform(16,16);
            if (name == "mg42_cross.tga") {
                using (var marks = new GraphicsPath(FillMode.Winding)) {
                    marks.AddRectangle(new RectangleF(-1,-15,2,7));
                    marks.AddRectangle(new RectangleF(-1,0,2,5));
                    marks.AddRectangle(new RectangleF(-15,0,30,1));
                    for (int i=0;i<4;i++) marks.AddRectangle(new RectangleF(-1,8+i*2,2,1));
                    foreach (int side in new[]{-1,1}) {
                        marks.AddRectangle(new RectangleF(side*14.35f-.65f,-1,1.3f,2));
                        marks.AddRectangle(new RectangleF(side*6.9f-1.1f,-1,2.2f,2));
                    }
                    using (var rim = new Pen(Color.FromArgb(100,255,255,255),.58f))
                        g.DrawPath(rim,marks);
                    g.FillPath(Brushes.Black,marks);
                    foreach (int side in new[]{-1,1})
                        g.FillEllipse(Brushes.White,side*4.8f-.8f,-1.3f,1.6f,1.3f);
                }
            } else if (name == "hud@side_small_arc.tga") {
                using (var pen = new Pen(shade, 4))
                using (var line = new Pen(Color.White, 2.9f)) {
                    pen.StartCap = pen.EndCap = line.StartCap = line.EndCap = LineCap.Round;
                    g.DrawArc(pen,-21,-12,42,42,231,78);
                    g.DrawArc(line,-21,-12,42,42,231,78);
                }
            } else {
                int count = name == "center_cross.tga" ? 4 : 1;
                for (int i=0;i<count;i++) {
                    if (name == "hud@center_ads.tga") {
                        g.FillRectangle(shade,-4.8f,-.8f,9.6f,1.6f);
                        g.FillRectangle(shade,-.8f,0,1.6f,4);
                        g.FillRectangle(Brushes.White,-4.5f,-.5f,9,1);
                        g.FillRectangle(Brushes.White,-.5f,0,1,3.7f);
                    } else {
                        float y = count == 4 ? -15.75f : -14;
                        float length = count == 4 ? 5 : 12;
                        float width = count == 4 ? 1 : 3;
                        g.FillRectangle(shade,-width/2-.25f,y-.25f,width+.5f,length+.5f);
                        g.FillRectangle(Brushes.White,-width/2,y,width,length);
                    }
                    g.RotateTransform(90);
                }
            }
        }
        return result;
    }

    static Bitmap PickupRounds() {
        var result = new Bitmap(512,512);
        using (var g = Graphics.FromImage(result))
        using (var metal = new LinearGradientBrush(new PointF(0,-4),new PointF(0,4),Color.White,Color.Gray))
        using (var outline = new Pen(Color.Black,1.3f))
        using (var groove = new Pen(Color.FromArgb(175,22,22,22),.65f))
        using (var round = new GraphicsPath()) {
            metal.InterpolationColors = new ColorBlend {
                Positions = new[]{0f,.23f,.38f,.76f,1f},
                Colors = new[]{Color.Gray,Color.White,Color.WhiteSmoke,Color.DarkGray,Color.Silver}
            };
            round.AddLines(new[]{new PointF(0,-4),new PointF(35,-3.6f),new PointF(38,-2.6f),new PointF(42,-2.6f)});
            round.AddBezier(42,-2.6f,48,-2.6f,54,-1.2f,56,0);
            round.AddBezier(56,0,54,1.2f,48,2.6f,42,2.6f);
            round.AddLines(new[]{new PointF(42,2.6f),new PointF(38,2.6f),new PointF(35,3.6f),new PointF(0,4)});
            round.CloseFigure();
            outline.LineJoin = LineJoin.Round;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.ScaleTransform(8,8);
            for (int i=0;i<5;i++) {
                var state = g.Save();
                g.TranslateTransform(4,i==0 ? 15 : 17+9*i);
                if (i==0) g.RotateTransform(-5);
                g.FillPath(metal,round);
                g.DrawPath(outline,round);
                g.DrawLine(groove,2,-4,2,4);
                g.DrawLine(groove,40,-2.6f,40,2.6f);
                g.Restore(state);
            }
        }
        return result;
    }
}
