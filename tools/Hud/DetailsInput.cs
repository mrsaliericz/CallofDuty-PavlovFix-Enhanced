using System;
using System.IO;
using System.IO.Compression;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;
using System.Text.RegularExpressions;
partial class Details{
static string game{get{return Installer.Source;}}
static Dictionary<string,Bitmap> src=new Dictionary<string,Bitmap>();
static Dictionary<string,byte[]> raw=new Dictionary<string,byte[]>();
static Color rgb(int v){return Color.FromArgb((v>>11)*255/31,(v>>5&63)*255/63,(v&31)*255/31);}
static Color blend(Color a,Color b,int wa){return Color.FromArgb((a.R*wa+b.R*(3-wa))/3,(a.G*wa+b.G*(3-wa))/3,(a.B*wa+b.B*(3-wa))/3);}
static Bitmap read(byte[] b){
 bool d=b[0]==68; int n=BitConverter.ToUInt16(b,d?16:12);
 int ht=BitConverter.ToUInt16(b,d?12:14);var m=new Bitmap(n,ht);
  if(!d){
 int pos=18,rem=0;bool run=false;Color px=Color.Transparent;
 for(int i=0;i<n*ht;i++){
 if(b[2]==10&&rem==0){run=(b[pos]&128)!=0;rem=(b[pos++]&127)+1;if(run){px=Color.FromArgb(BitConverter.ToInt32(b,pos));pos+=4;}}
 if(!run){px=Color.FromArgb(BitConverter.ToInt32(b,pos));pos+=4;}
 m.SetPixel(i%n,ht-1-i/n,px);rem--;}
 return m;}
 int o=128;
 for(int y=0;y<ht;y+=4)for(int x=0;x<n;x+=4,o+=16){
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
 if(!Regex.IsMatch(e.FullName,@"^(ui/assets/(checkbox_(checked|clear|fail)|scrollbar.*|slider.*)\.tga|gfx/hud/hudadd@(clock|cockpit_0|[lr](tail|waist|wing)_0|radio_0)\.dds)$") && !Regex.IsMatch(e.FullName,@"^(ui/assets/3_cursor3.tga|fonts/fontImage_\d+_(24|30|32).dds)$") && !Regex.IsMatch(e.FullName,@"^gfx/(icons/[^/]+|reticle/(?!scope)[^/]+|misc/timer_hand|hud/(?:hud@)?(?:softlineh?|stopwatch.*|weapon.*|tank.*|jeep.*|hit_direction|down_arrow|up_arrow|fire_ready.*|friendlyfire|field_radio|little.*|page.*|stance_flash|colorbar|1.*|m_bomber.*|hudadd@clock|objective_tank|objective_flak_88|objective_jeep|bombplanted.*|friendlyback|disconnected|talkballoon|voicechat|objective_friendly_chat))\.(dds|tga)$"))continue;
 using(var ms=new MemoryStream()){using(var s=e.Open())s.CopyTo(ms);string k=folder+"/"+e.FullName;var data=ms.ToArray();if(k.Contains("hudadd@")){raw[k]=data;data[87]=53;src[k]=null;continue;}if(data[0]==68 && data[87]!=51 && data[87]!=53 || data[0]==0 && ((data[2]!=2 && data[2]!=10) || data[16]!=32)){Console.WriteLine("skip "+k);continue;}raw[k]=data;src[k]=read(data);}
 }}
 LoadFonts();Build();}}
