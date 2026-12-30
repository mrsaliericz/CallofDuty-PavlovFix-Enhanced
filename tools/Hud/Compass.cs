using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO.Compression;
using System.Collections.Generic;
partial class Compass{
static Dictionary<string,Bitmap> hd=new Dictionary<string,Bitmap>();
static Bitmap render(string k){
 var b=src[k];int w=b.Width,n=w==256?1024:256;
 if(k.Contains("highlight"))return size(b,n);
 int scale=k.Contains("/hud/objective")?4:2;
 using(var super=new Bitmap(n*scale,n*scale)){
 using(var g=Graphics.FromImage(super)){
 g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.Half;g.ScaleTransform((float)scale*n/w,(float)scale*n/w);
 if(k.Contains("compassface"))dial(g);
 else if(k.Contains("compassback"))circ(g,gray(117,47),127,128,71.3f);
 else if(k.Contains("compass_arrow"))pointer(g);
 else if(k.Contains("stance")){
 bool man=k.Contains("_man"),uo=k.StartsWith("uo/");
 if(!man){
 bool deep=k.Contains("prone")||k.Contains("sprint");
 var tri=pts(32,5.7f,58.4f,58.9f,5.6f,58.9f);
 for(int j=6;j>=1;j--)using(var p=new Pen(gray(deep?31:9,22),1.2f+j*1.1f)){p.LineJoin=LineJoin.Round;g.DrawPolygon(p,tri);}
 using(var br=new SolidBrush(gray(91,79)))g.FillPolygon(br,tri);
 using(var p=new Pen(gray(214,k.Contains("sprint")?237:209),1.25f)){p.LineJoin=LineJoin.Round;g.DrawPolygon(p,tri);}
 }
 using(var person=new Bitmap(n*2,n*2)){
 using(var fg=Graphics.FromImage(person)){fg.SmoothingMode=SmoothingMode.AntiAlias;fg.PixelOffsetMode=PixelOffsetMode.Half;fg.ScaleTransform((float)scale*n/w,(float)scale*n/w);soldier(fg,k);}
 g.ResetTransform();
 using(var ia=new ImageAttributes()){
 float col=man?.98f:.926f;
 var cm=new ColorMatrix();cm.Matrix00=col;cm.Matrix11=col;cm.Matrix22=col;cm.Matrix33=man?.99f:uo?.48f:.91f;ia.SetColorMatrix(cm);
 g.DrawImage(person,new Rectangle(0,0,n*2,n*2),0,0,n*2,n*2,GraphicsUnit.Pixel,ia);}
 }}
 else objective(g,k);
 }
 return size(super,n);}
}
static partial void Build(){
 foreach(var item in src){
 var k=item.Key;
 if(k.Contains("objectivegoal")||k.Contains("_yellow")||k.Contains("_ring")||k.Contains("flash"))continue;
 hd[k]=render(k);}
 Write();
}
static partial void Write();
}
