using System.Drawing;
using System.Drawing.Drawing2D;

partial class Details {
    static Bitmap TankPanel(Bitmap source) {
        // Keep the original painted metal and the exact 16 x 106 opening.
        var panel = size(source,256,1024);
        using (var g = Graphics.FromImage(panel)) {
            g.ScaleTransform(8,8);
            g.PixelOffsetMode = PixelOffsetMode.Half;
            using (var light = new Pen(Color.FromArgb(115,167,183,145),.55f))
            using (var dark = new Pen(Color.FromArgb(165,24,30,21),.65f)) {
                g.DrawLines(light,new[]{new PointF(4,121),new PointF(4,5),new PointF(28,5)});
                g.DrawLines(dark,new[]{new PointF(4,121),new PointF(28,121),new PointF(28,5)});
                g.DrawLines(light,new[]{new PointF(7,116.6f),new PointF(24.6f,116.6f),new PointF(24.6f,9)});
                g.DrawRectangle(dark,7.6f,9.6f,16.8f,106.8f);
            }
            g.CompositingMode = CompositingMode.SourceCopy;
            using (var lip = new SolidBrush(Color.FromArgb(43,48,39))) g.FillRectangle(lip,7.625f,9.625f,16.75f,106.75f);
            g.FillRectangle(Brushes.Transparent,8,10,16,106);
        }
        return panel;
    }

    static Bitmap TankIcon(string name) {
        var icon = new Bitmap(512,512);
        using (var g = Graphics.FromImage(icon))
        using (var edge = new Pen(Color.FromArgb(235,238,238,236),.85f))
        using (var detail = new Pen(Color.FromArgb(178,208,208,206),.53f))
        using (var shadow = new Pen(Color.FromArgb(195,28,28,28),1.45f))
        using (var steel = new SolidBrush(Color.FromArgb(220,56,56,55))) {
            g.ScaleTransform(8,8);
            g.PixelOffsetMode = PixelOffsetMode.Half;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            shadow.LineJoin = edge.LineJoin = LineJoin.Round;
            if (name.EndsWith("objective_tank.dds")) {
                // Compact compass silhouette, including the barrel at twelve o'clock.
                var hull = new[]{new Point(14,17),new Point(20,17),new Point(20,24),
                    new Point(44,24),new Point(44,17),new Point(50,17),new Point(50,61),
                    new Point(44,61),new Point(44,56),new Point(20,56),new Point(20,61),new Point(14,61)};
                using (var metal = new LinearGradientBrush(new Point(14,0),new Point(50,0),Color.Gainsboro,Color.Gray)) {
                    g.FillPolygon(metal,hull);
                    g.DrawPolygon(shadow,hull);
                }
                foreach(int x in new[]{15,45}) g.FillRectangle(Brushes.LightGray,x,18,4,42);
                g.DrawRectangle(shadow,30,-1,4,39);
                g.FillRectangle(Brushes.LightGray,30,0,4,38);
                g.FillEllipse(Brushes.Gray,25,35,14,13);
                g.DrawEllipse(shadow,25,35,14,13);
                using(var ring=new Pen(Color.LightGray,2)) g.DrawEllipse(ring,26,36,12,11);
            } else if (name.EndsWith("tankbody.dds")) {
                g.FillPolygon(Brushes.White,new[]{new Point(27,5),new Point(32,0),new Point(37,5)});
                var body = new[]{new Point(17,6),new Point(22,6),new Point(23,9),new Point(41,9),
                    new Point(42,6),new Point(48,6),new Point(48,62),new Point(42,62),
                    new Point(41,61),new Point(23,61),new Point(22,62),new Point(17,62)};
                using(var fill=new SolidBrush(Color.FromArgb(75,55,55,55))) g.FillPolygon(fill,body);
                g.DrawPolygon(shadow,body);
                g.DrawPolygon(edge,body);
                foreach(int x in new[]{18,43}) {
                    g.DrawRectangle(detail,x,10,4,50);
                    for(int y=12;y<60;y+=3) g.DrawLine(detail,x,y,x+4,y);
                    g.DrawEllipse(edge,x+.8f,56,2.4f,2.4f);
                }
                g.DrawRectangle(detail,23,10,18,4);
                for(int x=24;x<=40;x+=2) g.DrawLine(detail,x,10,x,14);
                g.DrawRectangle(detail,23,15,18,11);
                g.DrawRectangle(detail,23,26,18,9);
                g.DrawRectangle(edge,25,36,14,15);
                g.DrawEllipse(detail,27,37,10,10);
                for(int y=48;y<=50;y++) g.DrawLine(detail,26,y,38,y);
                g.DrawRectangle(detail,23,53,18,7);
                foreach(int x in new[]{25,35}) g.DrawEllipse(detail,x,54,4,4);
            } else {
                // The turret rotates independently. Its pivot is below the tile centre.
                using(var barrel=new LinearGradientBrush(new PointF(29.5f,0),new PointF(33.5f,0),Color.FromArgb(80,87,83),Color.White))
                    g.FillRectangle(barrel,30,1,3,33);
                g.DrawRectangle(detail,30,1,3,33);
                g.FillRectangle(Brushes.White,30,1,3,1);
                var turret=new[]{new Point(30,31),new Point(33,31),new Point(34,35),new Point(38,35),
                    new Point(40,37),new Point(42,48),new Point(41,55),new Point(37,62),
                    new Point(26,62),new Point(22,55),new Point(21,48),new Point(24,36),new Point(29,35)};
                g.FillPolygon(steel,turret);
                g.DrawPolygon(shadow,turret);
                g.DrawPolygon(edge,turret);
                g.DrawRectangle(edge,27,37,9,3);
                g.DrawLine(detail,28,38.5f,35,38.5f);
                g.DrawRectangle(detail,25,42,13,8);
                g.DrawEllipse(edge,32,46,7,7);
                g.DrawEllipse(detail,24,46,6,6);
                g.DrawLine(edge,23,50,32,50);
                g.DrawLine(edge,25,54,38,54);
                foreach(int x in new[]{27,32}) g.DrawEllipse(edge,x,55,4,5);
            }
        }
        return icon;
    }
}
