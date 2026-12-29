using System.Drawing;
using System.Drawing.Drawing2D;
partial class Details{
 static Bitmap FriendlyFire(){
 var m=new Bitmap(512,512);
 using(var g=Graphics.FromImage(m)){
 g.ScaleTransform(2,2);g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.Half;
 using(var arrow=new SolidBrush(Color.FromArgb(211,165,165,165))){
 foreach(int sign in new[]{1,-1}){
 var state=g.Save();g.TranslateTransform(128,134);g.ScaleTransform(sign,1);
 g.FillPolygon(arrow,new[]{new Point(-121,0),new Point(-89,-29),new Point(-84,-29),new Point(-84,29),new Point(-89,29)});
 g.Restore(state);}}
 using(var p=new GraphicsPath()){
 p.AddBezier(119,79,119,61,144,58,146,78);
 p.AddLine(146,78,148,82);p.AddLine(148,82,143,83);
 p.AddLines(new[]{new Point(143,83),new Point(142,90),new Point(151,95),new Point(157,111),new Point(151,122),new Point(149,119),new Point(160,134),new Point(164,132),new Point(168,138),new Point(165,141),new Point(173,151),new Point(170,154),new Point(160,144),new Point(156,147),new Point(145,133),new Point(149,152),new Point(153,172),new Point(162,178),new Point(162,183),new Point(142,183),new Point(140,167),new Point(134,148),new Point(130,148),new Point(129,172),new Point(135,178),new Point(135,183),new Point(116,183),new Point(117,150),new Point(115,136),new Point(117,119),new Point(107,107),new Point(111,98),new Point(124,89),new Point(124,83),new Point(117,83)});
 p.CloseFigure();
 using(var pen=new Pen(Color.FromArgb(146,30,51,22),2.2f)){pen.LineJoin=LineJoin.Round;g.DrawPath(pen,p);}
 using(var brush=new SolidBrush(Color.FromArgb(183,125,166,96)))g.FillPath(brush,p);}
 }return m;}
}
