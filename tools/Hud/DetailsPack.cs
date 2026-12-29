using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO.Compression;
using System.Runtime.InteropServices;
partial class Details{
static bool neutral; static int pack(Color c){if(neutral){int v=((c.R*3+c.G*6+c.B)*31+1275)/2550;return (v<<11)|((2*v+(v>=16?1:0))<<5)|v;}return ((c.R*31+127)/255<<11)|((c.G*63+127)/255<<5)|(c.B*31+127)/255;}
static int gray(int v){return (v<<11)|((2*v+(v>=16?1:0))<<5)|v;} static int dist(Color a,Color b){int r=a.R-b.R,g=a.G-b.G,d=a.B-b.B;return r*r+g*g+d*d;}
static void blocks(BinaryWriter wr,Bitmap m,bool dxt3){
 var colors=new Color[16];var palette=new Color[4];int[] al=new int[8];
 for(int y=0;y<m.Height;y+=4)for(int x=0;x<m.Width;x+=4){
 int low=255,high=0,light=-1,dark=766; int a=0,b=0;
 for(int i=0;i<16;i++){
 var c=m.GetPixel(Math.Min(m.Width-1,x+i%4),Math.Min(m.Height-1,y+i/4));colors[i]=c;
 low=Math.Min(low,c.A);high=Math.Max(high,c.A);if(c.A<8)continue;
 int l=c.R+c.G+c.B;if(l>light){light=l;a=pack(c);}if(l<dark){dark=l;b=pack(c);}
 }
 if(neutral && light-dark<=12 && light>=0){int tone=(light+dark+3)/6;int floor=Math.Min(30,tone*31/255);a=gray(floor+1);b=gray(floor);} if(a<b){int t=a;a=b;b=t;}if(!neutral&&a==b){if(a<65535)a++;else b--;}
 palette[0]=rgb(a);palette[1]=rgb(b);palette[2]=blend(palette[0],palette[1],2);palette[3]=blend(palette[0],palette[1],1);
 if(low==high){if(high<255)high++;else low--;}
 al[0]=high;al[1]=low;for(int j=1;j<=6;j++)al[j+1]=(high*(7-j)+low*j)/7;
 ulong mask=dxt3?0UL:(ulong)(high+low*256);uint ix=0;
 for(int i=0;i<16;i++){
 Color c=colors[i];int best=0,val=999999;
 for(int j=0;j<4;j++){int d=dist(c,palette[j]);if(d<val){best=j;val=d;}}
 ix|=(uint)best<<(2*i);
 if(dxt3)mask|=(ulong)((c.A+8)/17)<<(4*i);
 else {val=999;for(int j=0;j<8;j++){int d=Math.Abs(c.A-al[j]);if(d<val){best=j;val=d;}}mask|=(ulong)best<<(16+3*i);}
 }
 wr.Write(mask);wr.Write((ushort)a);wr.Write((ushort)b);wr.Write(ix);
 }}
static byte[] encode(string k,Bitmap m){
 var b=raw[k];int n=m.Width,ht=m.Height;
 using(var ms=new MemoryStream())using(var w=new BinaryWriter(ms)){
 if(k.EndsWith(".tga")){
 w.Write(b,0,2);w.Write((byte)2);w.Write(b,3,9);w.Write((ushort)n);w.Write((ushort)ht);w.Write(b,16,2);
 var bits=m.LockBits(new Rectangle(0,0,n,ht),ImageLockMode.ReadOnly,PixelFormat.Format32bppArgb);var line=new byte[n*4];
 for(int y=ht-1;y>=0;y--){Marshal.Copy(IntPtr.Add(bits.Scan0,y*bits.Stride),line,0,line.Length);w.Write(line);}
 m.UnlockBits(bits);w.Write(new byte[8]);w.Write(System.Text.Encoding.ASCII.GetBytes("TRUEVISION-XFILE.\0"));
 }else{
 var hdr=new byte[128];Array.Copy(b,hdr,128);
 int levels=BitConverter.ToInt32(b,28)>1?(int)Math.Log(Math.Max(n,ht),2)+1:1;
 BitConverter.GetBytes(m.Height).CopyTo(hdr,12);BitConverter.GetBytes(n).CopyTo(hdr,16);
 BitConverter.GetBytes(n*ht).CopyTo(hdr,20);
 if(levels>1)BitConverter.GetBytes(levels).CopyTo(hdr,28);
 w.Write(hdr);blocks(w,m,b[87]==51);
 for(int j=1;j<levels;j++)using(var small=size(m,Math.Max(1,n>>j),Math.Max(1,m.Height>>j)))blocks(w,small,b[87]==51);
 }
 return ms.ToArray();
 }}
static void Write(){
 foreach(var d in new[]{"main","uo"}){
 if(!Directory.Exists(Path.Combine(game,d)))continue; Directory.CreateDirectory(d);int count=0;
 using(var s=File.Create(d+"/zzz_PavlovDetails4K.pk3"))using(var z=new ZipArchive(s,ZipArchiveMode.Create)){
 foreach(var pair in new System.Collections.Generic.Dictionary<string,Bitmap>(hd)){
 string k=pair.Key;if(!k.StartsWith(d+"/"))continue;
 neutral=k.Contains("hudadd@");byte[] data=encode(k,pair.Value);
 using(var output=z.CreateEntry(k.Substring(d.Length+1)).Open())output.Write(data,0,data.Length);
 hd[k]=read(data);count++;
 }}
 Console.WriteLine("{0}: {1}",d,count);
 }}
}
