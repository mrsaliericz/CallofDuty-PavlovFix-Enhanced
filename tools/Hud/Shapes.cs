using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO.Compression;
using System.Collections.Generic;
partial class Compass{
static Color gray(int a,int v){return Color.FromArgb(a,v,v,v);}
static PointF[] pts(params float[] xy){var p=new PointF[xy.Length/2];for(int i=0;i<p.Length;i++)p[i]=new PointF(xy[2*i],xy[2*i+1]);return p;}
static void poly(Graphics g,Color c,params float[] xy){using(var br=new SolidBrush(c))g.FillPolygon(br,pts(xy));}
static void circ(Graphics g,Color c,float x,float y,float r){using(var br=new SolidBrush(c))g.FillEllipse(br,x-r,y-r,2*r,2*r);}
static void edge(Graphics g,Color c,float w,params float[] xy){using(var p=new Pen(c,w)){p.LineJoin=LineJoin.Round;p.StartCap=p.EndCap=LineCap.Round;g.DrawLines(p,pts(xy));}}
static Bitmap size(Bitmap b,int n){
 var m=new Bitmap(n,n);using(var g=Graphics.FromImage(m)){g.CompositingMode=CompositingMode.SourceCopy;g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.PixelOffsetMode=PixelOffsetMode.Half;g.DrawImage(b,new Rectangle(0,0,n,n),0,0,b.Width,b.Height,GraphicsUnit.Pixel);}return m;
}
static void text(Graphics g,string label,float em,float y,FontStyle style,float squeeze){
 using(var path=new GraphicsPath()){
 path.AddString(label,FontFamily.GenericSansSerif,(int)style,em,PointF.Empty,StringFormat.GenericTypographic);
 var r=path.GetBounds();var st=g.Save();g.TranslateTransform(0,y);g.ScaleTransform(squeeze,1);g.TranslateTransform(-r.X-r.Width/2,-r.Y-r.Height/2);
 using(var br=new SolidBrush(gray(211,238)))g.FillPath(br,path);g.Restore(st);}
}
static void dial(Graphics g){
 g.TranslateTransform(128,128);
 for(int i=0;i<8;i++){
 float length=i%2==0?37.5f:26f, w=i%2==0?2.45f:1.75f;
 var st=g.Save();g.RotateTransform(i*45);
 using(var br=new LinearGradientBrush(new PointF(0,-length-1),new PointF(0,1),gray(4,215),gray(122,215))){
 br.InterpolationColors=new ColorBlend{Colors=new[]{gray(0,215),gray(120,215),gray(122,215)},Positions=new[]{0f,.59f,1f}};
 g.FillPolygon(br,pts(-w,-1,0,-length,w,-1,0,1));}
 g.Restore(st);}
 circ(g,gray(116,214),0,0,3.8f);
 for(int i=0;i<360;i+=5){
 var st=g.Save();g.RotateTransform(i);
 bool big=i%20==0,mid=i%10==0;
 float len=big?6.8f:mid?4.7f:2.1f;
 if(i%90==0)len=3.1f;
 using(var br=new SolidBrush(gray(big?210:188,236)))g.FillRectangle(br,-.61f,-42.9f-len,1.22f,len);
 if(i%90==0)text(g,"NESW"[i/90].ToString(),13.2f,-57.3f,FontStyle.Bold,.95f);
 else if(big){if(i==260||i==280||i==100||i==80)g.RotateTransform(i==260||i==80?-2.25f:2.25f);text(g,i.ToString(),7.1f,-54.1f,FontStyle.Regular,.84f);}
 g.Restore(st);}
}
static void pointer(Graphics g){
 for(int i=0;i<2;i++){
 var st=g.Save();if(i==0)g.TranslateTransform(1,1);
 using(var b=new GraphicsPath()){
 b.AddPolygon(pts(28.5f,18,35.5f,18,32,10.6f));
 b.AddBezier(31,17.92f,31,22,28.6f,46,28.6f,49.5f);
 b.AddBezier(28.6f,49.5f,28.6f,54.2f,35.3f,54.2f,35.3f,49.5f);
 b.AddBezier(35.3f,49.5f,35.3f,46,33,22,33,17.92f);b.CloseFigure();b.FillMode=FillMode.Winding;
 using(var br=new LinearGradientBrush(new PointF(0,9),new PointF(0,54),Color.White,Color.White)){
 br.InterpolationColors=new ColorBlend{Colors=new[]{gray(224,255),gray(224,244),gray(224,157),gray(224,255),gray(224,246)},Positions=new[]{0f,.16f,.21f,.54f,1f}};
 if(i==0){using(var sh=new SolidBrush(gray(96,33)))g.FillPath(sh,b);}else g.FillPath(br,b);}}
 g.Restore(st);}
}
static Color hexGold(int v){return Color.FromArgb(255,v>>16,(v>>8)&255,v&255);}
static void objective(Graphics g,string name){
 if(name.Contains("_friendly")){
 poly(g,Color.FromArgb(242,130,207,118),4.3f,10.8f,7.6f,4.6f,10.8f,10.8f);return;}
   const float hole=4.72f, tip=5.26f, waist=2.24f;
   using(var metal=new LinearGradientBrush(new PointF(10.9f,10.6f),new PointF(21.1f,21.4f),Color.Gold,Color.Brown)){
    metal.InterpolationColors=new ColorBlend{
     Positions=new[]{0f,.26f,.43f,.61f,.72f,.88f,1f},
     Colors=new[]{hexGold(0xb38236),hexGold(0xe4b144),hexGold(0xebbd55),hexGold(0xe9ccab),hexGold(0xe8c7a2),hexGold(0xd9a74f),hexGold(0x925727)}};
    g.FillEllipse(metal,9.37f,9.37f,13.26f,13.26f);
     using(var p=new Pen(Color.FromArgb(119,255,242,196),.19f))g.DrawArc(p,9.52f,9.52f,12.96f,12.96f,144,177);
     using(var p=new Pen(Color.FromArgb(120,95,52,15),.19f))g.DrawArc(p,9.45f,9.45f,13.1f,13.1f,-8,144);
    circ(g,gray(255,12),16,16,hole);
    var pts=new PointF[10];
    for(int i=0;i<10;i++){
     double r=i%2==0?tip:waist,a=i*Math.PI/5;
     pts[i]=new PointF(16+(float)(r*Math.Sin(a)),16.12f-(float)(r*Math.Cos(a)));
    }
    g.FillPolygon(metal,pts);
    for(int i=0;i<10;i++)
     using(var br=new SolidBrush(i%2==0?Color.FromArgb(48,96,55,18):Color.FromArgb(53,255,244,185)))
      g.FillPolygon(br,new[]{new PointF(16,16.12f),pts[i],pts[(i+1)%10]});
   }
   if(name.Contains("_up"))poly(g,gray(255,255),11.7f,7.8f,16,1.2f,20.3f,7.8f);
 if(name.Contains("_down"))poly(g,gray(255,255),11.7f,24.2f,16,30.8f,20.3f,24.2f);
}
static void soldier(Graphics g,string key){
 var c=Color.White;g.SmoothingMode=SmoothingMode.AntiAlias;
 if(key.Contains("stand")){
 poly(g,c,30.1f,21,34,21,34,22.7f,36.8f,24.2f,37.9f,25.2f,40.3f,30,40.3f,31.4f,37,35,36,38,37,44,37.5f,47,38.5f,50,38.6f,54,41,56,40,57,37.2f,56,36.5f,50,35,49,32.7f,43,31,43,30.6f,53,31,55,29.3f,54.4f,28.9f,50,27,48,27,43,26.2f,40,27.2f,34,22.6f,31.7f,22.5f,30.6f,24.5f,28.5f,28,24.2f,30,23);
 circ(g,c,32,19.5f,2.4f);poly(g,c,29,19.5f,29.7f,17.1f,31.5f,15.9f,33,16.2f,34.4f,17.7f,35,19.5f);
 edge(g,c,1.4f,34,34,41,38);edge(g,c,.91f,41,38,45,41);edge(g,c,.58f,45,41,51.2f,46);
 }else if(key.Contains("crouch")){
 poly(g,c,26,30,31,27,33.4f,30.5f,32,32,33.5f,38.4f,36,40,34,41.4f,29,40,30,42,34.3f,43,35.8f,45,36,47.2f,35,49,35.2f,53,38,55,37,56,33,55,33,48,29,46,25,46,23,50,20.6f,52,20,56,19,56,18.3f,50,19,45,18,42,19.8f,40,18,37,21,33,23,32);
 circ(g,c,30.3f,29.1f,2.8f);edge(g,c,1.65f,32,40,43,40);edge(g,c,.77f,42,40,49.2f,41);
 }else if(key.Contains("prone")){
 poly(g,c,10.4f,53.7f,14.4f,46,17,45,20,46,21.5f,44.5f,26,44,28.4f,42.4f,31,44,35,48,38,48,36,51,31,53.2f,27.7f,56.9f,25.5f,56.9f,23,53.5f);
 circ(g,c,30,44.6f,3.1f);
 edge(g,c,2,33,48,41,47.6f);edge(g,c,.9f,40,47.5f,48.6f,47.6f);
 g.CompositingMode=CompositingMode.SourceCopy;poly(g,Color.Transparent,26,53,29.6f,50,30,51.5f,27,54);g.CompositingMode=CompositingMode.SourceOver;
 }else{
 poly(g,c,32,27,35,28.5f,34,32,31,35.4f,31.7f,37,29.4f,40,31.7f,43,32.5f,44,32,46.6f,25,47,24,51,20.7f,50,18,54,17,58.4f,14.2f,57,13.3f,55.8f,13.8f,54.1f,17,51,21.7f,45,23,41,21,39.6f,23.5f,35.2f,20,34.3f,22,31.7f,28,27,31,27);
 circ(g,c,37.5f,26.9f,2.7f);edge(g,c,4,36,28,33,31);
 edge(g,c,2,27,35.7f,39,38);edge(g,c,1.1f,37.5f,37.6f,46,41);
 g.CompositingMode=CompositingMode.SourceCopy;poly(g,Color.Transparent,25,32,29.4f,29.2f,30.5f,30.5f,26.4f,33.1f);poly(g,Color.Transparent,25,46,28.5f,41.8f,29,44.5f);g.CompositingMode=CompositingMode.SourceOver;
 }}
}
