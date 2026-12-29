using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;
partial class Meters{
static Dictionary<string,Bitmap> hd=new Dictionary<string,Bitmap>();
static Bitmap size(Bitmap b,int w,int h){
 var dest=new Bitmap(w,h);
 using(var g=Graphics.FromImage(dest))using(var ia=new ImageAttributes()){
 ia.SetWrapMode(WrapMode.TileFlipXY);
 g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.PixelOffsetMode=PixelOffsetMode.Half;
 g.DrawImage(b,new Rectangle(0,0,w,h),0,0,b.Width,b.Height,GraphicsUnit.Pixel,ia);}
 return dest;
}
static double box(double x,double y,double w,double h,double r){
 double dx=Math.Abs(x)-w+r,dy=Math.Abs(y)-h+r;
 return Math.Min(Math.Max(dx,dy),0)+Math.Sqrt(Math.Max(dx,0)*Math.Max(dx,0)+Math.Max(dy,0)*Math.Max(dy,0))-r;
}
static double ramp(double x){return Math.Max(0,Math.Min(1,x+.5));}
static Color pixel(string name,double x,double y,double scale){
 if(name.Contains("_ring")){
 double r=Math.Sqrt((x-16)*(x-16)+(y-16)*(y-16));
 return Color.FromArgb((int)(255*ramp((1.45-Math.Abs(r-14.4))*scale*.53)),255,242,148);
 }
 if(name.Contains("_cross")){
 double a=Math.Min(box(x-8,y-8,2,7,.13),box(x-8,y-8,7,2,.13));
 return Color.FromArgb((int)(225*ramp(-scale*a)),230,226,230);
 }
 double u=Math.Abs(x-64);
 if(name.Contains("health_bar")){
 int col=(int)(255-65*Math.Pow(u/64,2.38));
 return Color.FromArgb((int)(159*ramp(-scale*box(x-64,y-4,64,4,1.35))),col,col,col);
 }
 bool ammo=name.Contains("ammo");
 double d;
 if(ammo)d=box(x-64,y-31.75,54.45,18.75,9.8);
 else if(name.Contains("_back"))d=box(x-64,y-4,64,4,1.65);
 else{
 d=box(x-64,y-27,64,5,1.75);
 if(name.Contains("vehicle"))d=Math.Min(d,Math.Min(box(x-64,y-3,64,3,1.6),box(x-64,y-14,64,5,1.75)));
 }
 double fill=ammo?86-.88*u:name.Contains("_back")?90:85;
 double outer=ramp(-d*scale),inner=ramp((-d-(ammo?1.95:1))*scale);
 double line=(outer-inner)*219,inside=inner*fill,alpha=line+inside;
 int color=alpha>0?(int)(((ammo?216:221)*line+(ammo?91:98)*inside)/alpha):220;
 return Color.FromArgb((int)alpha,color,color,color);
}
static void Build(){
 foreach(var item in src){
 var b=item.Value;int s=b.Width==128?4:8;
 var h=new Bitmap(b.Width*s,b.Height*s);
 for(int y=0;y<h.Height;y++)for(int x=0;x<h.Width;x++)
 h.SetPixel(x,y,pixel(item.Key,(x+.5)/s,(y+.5)/s,s));
 hd[item.Key]=h;
 }
 Write();
}}
