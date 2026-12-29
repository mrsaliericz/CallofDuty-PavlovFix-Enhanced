using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.IO.Compression;
partial class Details{
static Bitmap Check(string k){var m=new Bitmap(256,256);
 bool green=k.Contains("checked"),red=k.Contains("fail");
 var colors=green?new[]{"58cb38","227116","103509","021802"}:red?new[]{"ff8689","a43d44","69292d","280f11"}:new[]{"ffffff","a3b2bb","768089","3c4146"};
 for(int i=16;i<240;i++)for(int j=16;j<240;j++){
 double u=(i-16)/224.0,v=(j-16)/224.0;
 double d=Math.Sqrt(Math.Pow(u-.18,2)+Math.Pow(v-.18,2));
 double t=Math.Min(2.999,Math.Max(0,d*2.35+.24*(v+u)));
 int a=(int)t;Color l=hex(colors[a]),r=hex(colors[a+1]);double f=t-a;
 double shine=(!green&&!red?32:6)*Math.Exp(-Math.Pow((u+v-.99)*6,2));
 int[] c={(int)(l.R*(1-f)+r.R*f+shine),(int)(l.G*(1-f)+r.G*f+shine),(int)(l.B*(1-f)+r.B*f+shine)};
 m.SetPixel(i,j,Color.FromArgb(Math.Min(255,c[0]),Math.Min(255,c[1]),Math.Min(255,c[2])));}
 using(var h=Graphics.FromImage(m)){
 h.SmoothingMode=SmoothingMode.AntiAlias;h.ScaleTransform(16,16);
 using(var br=new LinearGradientBrush(new Point(1,1),new Point(15,15),hex("efcf8a"),hex("412b18"))){
 br.InterpolationColors=new ColorBlend{Colors=new[]{hex("ffe194"),hex("8b7651"),hex("af8a50"),hex("46331c"),hex("977545")},Positions=new[]{0f,.24f,.49f,.82f,1f}};
 using(var pen=new Pen(br,.96f))h.DrawRectangle(pen,1.48f,1.48f,13.04f,13.04f);}
 using(var p=new Pen(Color.FromArgb(120,34,19,5),.18f))h.DrawRectangle(p,2,2,12,12);
 if(green){
 var pts=new[]{new PointF(2.15f,9.3f),new PointF(6.78f,11.1f),new PointF(13.45f,2.3f),new PointF(13.84f,2.6f),new PointF(7.46f,13.27f),new PointF(6.31f,13.35f),new PointF(2.1f,10.22f)};
 using(var pen=new Pen(Color.FromArgb(100,26,38,5),.55f)){pen.LineJoin=LineJoin.Round;h.DrawPolygon(pen,pts);}
 using(var br=new LinearGradientBrush(new Point(2,2),new Point(11,14),hex("fffbb4"),hex("bace7d")))h.FillPolygon(br,pts);}
 }
return m;}}
