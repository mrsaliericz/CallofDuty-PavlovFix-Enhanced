using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;
partial class Details{
static Dictionary<string,Bitmap> hd=new Dictionary<string,Bitmap>();
static Bitmap size(Bitmap b,int w,int h){
 var dest=new Bitmap(w,h);
 using(var g=Graphics.FromImage(dest))using(var ia=new ImageAttributes()){
 ia.SetWrapMode(WrapMode.TileFlipXY);
 g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.PixelOffsetMode=PixelOffsetMode.Half;
 g.DrawImage(b,new Rectangle(0,0,w,h),0,0,b.Width,b.Height,GraphicsUnit.Pixel,ia);}
 return dest;
}
static Bitmap enhance(Bitmap b,int factor,bool soft){
 int w=b.Width*factor,h=b.Height*factor;
 Bitmap m=size(b,w,h);
 if(soft)return m;
 var bits=m.LockBits(new Rectangle(0,0,w,h),ImageLockMode.ReadWrite,PixelFormat.Format32bppArgb);
 byte[] buffer=new byte[w*h*4];System.Runtime.InteropServices.Marshal.Copy(bits.Scan0,buffer,0,buffer.Length);
 var output=(byte[])buffer.Clone();
 int r=Math.Max(1,factor/2);
 for(int y=r;y<h-r;y++)for(int x=r;x<w-r;x++){
 int p=(y*w+x)*4;
 int weight=buffer[p+3];if(weight<3)continue;
 for(int k=0;k<4;k++){
 int i=p+k;int a=buffer[i-4*r],c=buffer[i+4*r],d=buffer[i-w*4*r],e=buffer[i+w*4*r],v=buffer[i];
 int hi=Math.Max(Math.Max(a,c),Math.Max(d,e)),lo=Math.Min(Math.Min(a,c),Math.Min(d,e));
 double amount=k==3?1.38:.64;
 if(k!=3 && (buffer[p+3-4*r]<20||buffer[p+3+4*r]<20||buffer[p+3-4*r*w]<20||buffer[p+3+4*r*w]<20))continue;
 double value=v+amount*(v-(a+c+d+e)*.25);
 output[i]=(byte)byteval(Math.Min(Math.Max(v,hi),Math.Max(Math.Min(v,lo),value)));
 }}
 System.Runtime.InteropServices.Marshal.Copy(output,0,bits.Scan0,output.Length);m.UnlockBits(bits);return m;
}
static void bullet(Graphics g,float x,float y,float h){
 var state=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(1,h/23);
 using(var p=new GraphicsPath()){
 p.AddPolygon(new[]{new PointF(-2.75f,23),new PointF(-2.75f,21.5f),new PointF(-2,21.5f),new PointF(-2,8),new PointF(-1.4f,7),new PointF(1.4f,7),new PointF(2,8),new PointF(2,21.5f),new PointF(2.75f,21.5f),new PointF(2.75f,23)});
 using(var b=new LinearGradientBrush(new PointF(-2.8f,0),new PointF(2.8f,0),Color.White,Color.Gray)){
 b.InterpolationColors=new ColorBlend{Colors=new[]{hex("8E888B"),hex("ECE8E9"),Color.White,hex("898184"),hex("29242A")},Positions=new[]{0f,.18f,.45f,.68f,1f}};
 g.FillPath(b,p);
 g.FillPolygon(b,new[]{new PointF(-1.5f,6),new PointF(0,0),new PointF(1.5f,6)});}
 line(g,Color.FromArgb(195,26,22,25),.8f,-2.3f,23,2.4f,23);
 }
 g.Restore(state);
}
static void draw(Graphics g,string k,Bitmap b){
 if(k.EndsWith("stopwatchneedle.dds"))needle(g);
 else if(k.Contains("hint_")){
 bool mg=k.Contains("_MG");frame(g,mg);
 if(mg){
 line(g,Color.White,1.15f,8,53,14,51);line(g,Color.White,1.13f,14,51,30.7f,25);
 line(g,hex("B5B4B5"),.82f,30,24,46.6f,49);line(g,hex("B5B4B5"),.82f,46.6f,49,51,50);
 line(g,Color.White,1.2f,25,15,46,34);
 line(g,Color.White,2.8f,27,14,50,29);line(g,Color.White,1.4f,50,29,55,29);
 line(g,Color.White,.9f,31,9,31,15);line(g,Color.White,.8f,48,29,47,38);
 line(g,Color.White,3.8f,52,36,55,38);
 line(g,Color.White,.8f,33,14,46,21);line(g,Color.White,1.1f,47,21,55,21);
 ellipse(g,Color.White,48,22,2.6f,2.2f);line(g,Color.White,1.4f,54,18,55,22);
 }else if(k.Contains("health")){
 using(var p=new GraphicsPath()){p.FillMode=FillMode.Winding;p.AddRectangle(new RectangleF(27,17,9,29));p.AddRectangle(new RectangleF(17,27,29,9));shade(g,p);}
 }else hand(g);
 }else if(k.Contains("weaponmode")){
 if(k.Contains("full")){bullet(g,8.5f,7.5f,22.4f);bullet(g,16,1,22.5f);bullet(g,23.5f,7.5f,22.4f);}else bullet(g,16,4.5f,23.6f);
 }else if(k.Contains("arrow")){
 if(k.Contains("up_arrow")){g.TranslateTransform(32,32);g.RotateTransform(180);}
 using(var p=new GraphicsPath()){
 p.AddPolygon(new[]{new PointF(12,2),new PointF(20,2),new PointF(20,14),new PointF(26,14),new PointF(16,29),new PointF(6,14),new PointF(12,14)});
 using(var pen=new Pen(Color.FromArgb(185,8,8,8),1.5f))g.DrawPath(pen,p);
 using(var br=new LinearGradientBrush(new PointF(9,0),new PointF(23,0),Color.White,hex("D4D3D0")))g.FillPath(br,p);}
 }else if(k.EndsWith("/side_skinny.tga")){
 using(var border=new SolidBrush(Color.FromArgb(140,12,12,12)))g.FillRectangle(border,2.77f,2.8f,1.46f,4.44f);g.FillRectangle(Brushes.White,3,3,1,4);
 }else if(k.EndsWith("/stance_flash.dds")){
 using(var p=new GraphicsPath()){p.AddPolygon(new[]{new PointF(32,5.7f),new PointF(58.4f,58.9f),new PointF(5.6f,58.9f)});
 for(int i=6;i>=1;i--)using(var pen=new Pen(Color.FromArgb(49,16,16,16),i*1.1f)){pen.LineJoin=LineJoin.Round;g.DrawPath(pen,p);}
 using(var br=new SolidBrush(Color.FromArgb(255,205,206,205)))g.FillPath(br,p);}
 }
}
static void Build(){
 foreach(var item in src){
 string k=item.Key;Bitmap b=item.Value;
 if(k.EndsWith("/tank_dmgmeterback.dds")){hd[k]=TankPanel(b);continue;}
 if(k.EndsWith("/hud@objective_tank.dds") || k.EndsWith("/hud@tankbody.dds") || k.EndsWith("/hud@tankbarrel.dds")){hd[k]=TankIcon(k);continue;}
 if(k.EndsWith("/softline.dds") || k.EndsWith("/softlineh.dds")){hd[k]=ScopeLine();continue;}
 if(k.Contains("/icons/hud@ammo")){hd[k]=PickupRounds();continue;}
 if(k.Contains("/reticle/")){
     switch(System.IO.Path.GetFileName(k)){
         case "mg42_cross.tga": case "center_cross.tga": case "hud@center_ads.tga":
         case "hud@side_small_arc.tga": case "side_small_t.tga":
             hd[k]=Sight(System.IO.Path.GetFileName(k));continue;
     }
 }
 if(k.EndsWith("@fire_ready_shell.tga")){hd[k]=ReadyShell();continue;}
 if(k.EndsWith("/friendlyfire.dds")){hd[k]=FriendlyFire();continue;}
 if(k.Contains("checkbox_")){hd[k]=Check(k);continue;}
 if(k.Contains("hudadd@") && !k.Contains("clock")){hd[k]=Aircraft(k);continue;}
 if(k.Contains("hudadd@")||k.Contains("/scrollbar")||k.Contains("/slider")||k.Contains("m_bomber_hud-icon")){hd[k]=Make(k,b??new Bitmap(256,256));continue;}
 if(k.Contains("/fonts/")){continue;} if(k.Contains("cursor3")){hd[k]=pointer();continue;} if(k.EndsWith("stopwatch.tga")){hd[k]=clock();continue;}
 int dim=Math.Max(b.Width,b.Height);int factor=dim>=512?2:dim>=64?4:8;
 if(k.Contains("/icons/hud@") && !k.Contains("@ammo")){hd[k]=vector(b,false);continue;} if(k.Contains("hint_")||k.Contains("weaponmode")||k.Contains("arrow")||k.EndsWith("stopwatchneedle.dds")||k.EndsWith("/side_skinny.tga")||k.EndsWith("/stance_flash.dds")){
 using(var large=new Bitmap(b.Width*factor*2,b.Height*factor*2)){
 using(var g=Graphics.FromImage(large)){g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.Half;g.ScaleTransform(factor*2,factor*2);draw(g,k,b);}
 hd[k]=size(large,b.Width*factor,b.Height*factor);}
 }else hd[k]=enhance(b,factor,k.Contains("hit_direction")||k.Contains("colorbar")||k.Contains("weaponnameback")||k.Contains("center_dot"));
 }
 Write();}
}
