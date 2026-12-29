using System;
using System.IO;
using System.IO.Compression;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Text;
using System.Collections.Generic;
partial class Details{
static byte[] get(ZipArchive z,string k){
 using(var ms=new MemoryStream()){using(var s=z.GetEntry(k).Open())s.CopyTo(ms);return ms.ToArray();}}
static string page(byte[] dat,int i){return Encoding.ASCII.GetString(dat,80*i+48,32).TrimEnd('\0').Replace(".tga",".dds");}
static Rectangle cell(byte[] dat,int i,int f){
 int o=80*i;
 return new Rectangle((int)(BitConverter.ToSingle(dat,o+28)*256*f),(int)(BitConverter.ToSingle(dat,o+32)*256*f),BitConverter.ToInt32(dat,o+20)*f,BitConverter.ToInt32(dat,o+24)*f);}
static Bitmap render(string k,byte[] dat,FontFamily family){
 Bitmap b=src["main/"+k],m=size(b,1024,1024);
 using(var g=Graphics.FromImage(m)){
 g.PixelOffsetMode=PixelOffsetMode.Half;g.SmoothingMode=SmoothingMode.AntiAlias;
 for(int i=33;i<255;i++){
 if(i>=127&&i<192||page(dat,i)!=k)continue;
 var r=cell(dat,i,1);int l=r.Right,t=r.Bottom,a=r.Left,d=r.Top;
 for(int y=r.Top;y<r.Bottom;y++)for(int x=r.Left;x<r.Right;x++)if(b.GetPixel(x,y).A>55){l=Math.Min(l,x);t=Math.Min(t,y);a=Math.Max(a,x);d=Math.Max(d,y);}
 if(a<l||d<t)continue;
 using(var path=new GraphicsPath()){
 path.AddString(((char)i).ToString(),family,0,180,new PointF(0,0),StringFormat.GenericTypographic);
 if(path.PointCount==0)continue;
 var bounds=path.GetBounds();
 float sx=(a-l+.77f)*4/bounds.Width,sy=(d-t+.77f)*4/bounds.Height;
 using(var mat=new Matrix(sx,0,0,sy,l*4+.46f-bounds.Left*sx,t*4+.46f-bounds.Top*sy))path.Transform(mat);
 g.CompositingMode=CompositingMode.SourceCopy;g.FillRectangle(Brushes.Transparent,cell(dat,i,4));g.CompositingMode=CompositingMode.SourceOver;
 g.FillPath(Brushes.White,path);}
 }}
 return m;}

static void LoadFonts(){
 using(var z=ZipFile.OpenRead(Path.Combine(game,"main/pak5.pk3")))
 using(var family=new FontFamily("Georgia"))
 foreach(int n in new[]{24,30,32}){
 var data=get(z,"fonts/fontImage_"+n+".dat");
 foreach(var e in z.Entries)if(e.FullName.EndsWith("_"+n+".dds")&&e.FullName.StartsWith("fonts/"))
 hd["main/"+e.FullName]=render(e.FullName,data,family);
 }
}
}
