using System;
using System.IO;
using System.IO.Compression;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;
using System.Text.RegularExpressions;
partial class Compass{
static string game{get{return Installer.Source;}}
static Dictionary<string,Bitmap> src=new Dictionary<string,Bitmap>();
static Dictionary<string,byte[]> raw=new Dictionary<string,byte[]>();
static Color rgb(int v){return Color.FromArgb((v>>11)*255/31,(v>>5&63)*255/63,(v&31)*255/31);}
static Color blend(Color a,Color b,int wa){return Color.FromArgb((a.R*wa+b.R*(3-wa))/3,(a.G*wa+b.G*(3-wa))/3,(a.B*wa+b.B*(3-wa))/3);}
static Bitmap read(byte[] b){
 bool d=b[0]==68; int n=BitConverter.ToUInt16(b,d?16:12);
 var m=new Bitmap(n,n);
 if(!d){for(int i=0;i<n*n;i++)m.SetPixel(i%n,n-1-i/n,Color.FromArgb(BitConverter.ToInt32(b,18+i*4)));return m;}
 int o=128;
 for(int y=0;y<n;y+=4)for(int x=0;x<n;x+=4,o+=16){
 var a=rgb(BitConverter.ToUInt16(b,o+8));var c=rgb(BitConverter.ToUInt16(b,o+10));
 var p=new[]{a,c,blend(a,c,2),blend(a,c,1)};
 ulong mask=BitConverter.ToUInt64(b,o);uint idx=BitConverter.ToUInt32(b,o+12);
 int h=b[o],l=b[o+1];int[] al={h,l,0,0,0,0,0,255};
 int den=h>l?7:5;
 for(int j=1;j<den;j++)al[j+1]=(h*(den-j)+l*j)/den;
 for(int i=0;i<16;i++){
 int alpha=b[87]==51?(int)(mask>>(4*i)&15)*17:al[mask>>(16+3*i)&7];
 m.SetPixel(x+i%4,y+i/4,Color.FromArgb(alpha,p[idx>>(2*i)&3]));
 }}
 return m;
}
public static void Generate(){
 foreach(string folder in new[]{"main","uo"}){
 if(!Directory.Exists(Path.Combine(game,folder)))continue; var files=Directory.GetFiles(Path.Combine(game,folder),"pak*.pk3");Array.Sort(files);
 foreach(var f in files)using(var z=ZipFile.OpenRead(f))foreach(var e in z.Entries){
 if(!Regex.IsMatch(e.FullName,@"^gfx/hud/(hud@compass.*|stance_.*|objective(led|_yellow|_yellow_up|_up|_down|_ring)?|hud@objective(goal.*|_friendly))\.(dds|tga)$"))continue;
 using(var ms=new MemoryStream()){using(var s=e.Open())s.CopyTo(ms);string k=folder+"/"+e.FullName;raw[k]=ms.ToArray();src[k]=read(raw[k]);}
 }}
 Build();}
static partial void Build();
}
