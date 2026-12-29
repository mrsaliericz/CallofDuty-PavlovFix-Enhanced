using System;
using System.Drawing;
using System.Drawing.Drawing2D;
partial class Details{
static int byteval(double x){return (int)Math.Max(0,Math.Min(255,x+.5));}
static Color tone(double r,double g,double b){return Color.FromArgb(byteval(r),byteval(g),byteval(b));}
static double sq(double x){return x*x;}
static Color hex(string s){return ColorTranslator.FromHtml("#"+s);}
static void ellipse(Graphics g,Color c,float x,float y,float rx,float ry){
 using(var br=new SolidBrush(c))g.FillEllipse(br,x-rx,y-ry,rx*2,ry*2);}
static void rim(Graphics g,Color c,float rad,float w){
 using(var p=new Pen(c,w))g.DrawEllipse(p,64-rad,64.2f-rad,rad*2,rad*2);}
static void line(Graphics g,Color c,float w,float x,float y,float xx,float yy){
 using(var p=new Pen(c,w)){p.StartCap=p.EndCap=LineCap.Round;g.DrawLine(p,x,y,xx,yy);}}
static GraphicsPath round(float x,float y,float w,float h,float r){
 var path=new GraphicsPath();path.AddArc(x,y,2*r,2*r,180,90);path.AddArc(x+w-2*r,y,2*r,2*r,270,90);path.AddArc(x+w-2*r,y+h-2*r,2*r,2*r,0,90);path.AddArc(x,y+h-2*r,2*r,2*r,90,90);path.CloseFigure();return path;}
static void brass(Graphics g,float x,float y,float w,float h,bool gold){
 using(var p=round(x,y,w,h,Math.Min(w,h)*.24f))
 using(var b=new LinearGradientBrush(new PointF(x,0),new PointF(x+w,0),Color.Black,Color.White)){
 b.InterpolationColors=new ColorBlend{Colors=gold?new[]{hex("351615"),hex("885428"),hex("FAC987"),hex("AA6437"),hex("401918")}:new[]{hex("230B12"),hex("7E4154"),hex("E3B2C7"),hex("734356"),hex("290F20")},Positions=new[]{0f,.26f,.58f,.73f,1f}};
 g.FillPath(b,p);using(var pen=new Pen(hex("35141C"),.45f))g.DrawPath(pen,p);}}
static Bitmap clock(){
 const int scale=8;
 using(var art=new Bitmap(128*scale,128*scale)){
 var rand=new Random(41);
 for(int j=0;j<art.Height;j++)for(int i=0;i<art.Width;i++){
 double x=(i+.5)/scale-64,y=(j+.5)/scale-64.2,r=Math.Sqrt(x*x+y*y);
 if(r>53.25)continue;
 double a=Math.Atan2(y,x),sun=Math.Cos(a+1.12),shine=Math.Exp(-sq((a+.8)/.53));
 double grain=rand.NextDouble()*4-2;
 Color c;
 if(r<47){
 double v=grain+1.7*Math.Sin(x*.42+y*.16)*Math.Cos(.32*y)+2*Math.Cos(y*.18)-9*Math.Pow(r/45,2)+sun*5+shine*42*Math.Exp(-sq((r-40)/5.5))-38*Math.Exp(-sq((r-47)/2.6))*(.8+sun*.4);
 c=tone(228+v,201+v*1.1,211+v*1.02);
 }else{
 double v=grain+43*sun+49*shine+34*Math.Exp(-sq((r-50.7)/.48))+9*Math.Cos(r*5)-44*Math.Exp(-sq((r-52.9)/.75))-35*Math.Exp(-sq((r-49.5)/.5));
 c=tone(92+v,43+v,47+v*1.15);}
 art.SetPixel(i,j,Color.FromArgb(byteval(255*Math.Min(1,53.25-r)),c));
 }
 using(var g=Graphics.FromImage(art)){
 g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.Half;g.ScaleTransform(scale,scale);
 var state=g.Save();
 g.TranslateTransform(64,64);g.RotateTransform(39);
 // Short stem and domed pusher, distinct from the straight brass hand.
 brass(g,-1.55f,-56.6f,3.1f,4.35f,true);
 ellipse(g,hex("371619"),0,-56.7f,3.1f,2.85f);
 ellipse(g,hex("86441E"),0,-56.85f,2.67f,2.49f);
 ellipse(g,hex("C87E34"),.37f,-57.42f,2.03f,1.76f);
 ellipse(g,hex("FBD690"),.89f,-58.06f,.89f,.68f);
 g.Restore(state);
 brass(g,61.5f,3,8.2f,8.7f,false);brass(g,58.4f,.42f,14.4f,4.2f,false);
 line(g,Color.FromArgb(121,242,196,217),.5f,59.6f,.95f,71,.95f);
 rim(g,Color.FromArgb(160,27,6,17),52.76f,.86f);rim(g,Color.FromArgb(104,239,169,159),50.8f,.55f);
 rim(g,Color.FromArgb(135,78,41,57),47.1f,.88f);rim(g,Color.FromArgb(80,124,80,89),44,.36f);
 for(int i=0;i<60;i++){
 double a=i*Math.PI/30;float x=(float)Math.Sin(a),y=-(float)Math.Cos(a);
 float start=i%5==0?40.6f:42.55f;
 line(g,Color.FromArgb(i%5==0?147:74,93,47,63),i%5==0?.62f:.29f,64+x*start,64.2f+y*start,64+x*44.6f,64.2f+y*44.6f);
 if(i%5!=0)continue;
 using(var path=new GraphicsPath()){
 path.AddString((i==0?60:i).ToString(),FontFamily.GenericSansSerif,(int)FontStyle.Bold,9.3f,Point.Empty,StringFormat.GenericTypographic);
 var b=path.GetBounds();state=g.Save();g.TranslateTransform(64+x*35.1f,64.2f+y*35.1f);g.ScaleTransform(.91f,1);g.TranslateTransform(-b.X-b.Width/2,-b.Y-b.Height/2);
 using(var brush=new SolidBrush(Color.FromArgb(237,73,37,56)))g.FillPath(brush,path);g.Restore(state);}
 }
 ellipse(g,hex("4B212B"),64.2f,64.45f,3.55f,3.6f);ellipse(g,hex("925F62"),64.25f,64,2.7f,2.7f);ellipse(g,hex("DFB2B0"),64.7f,63.5f,1.58f,1.58f);
 state=g.Save();g.TranslateTransform(96,32);g.RotateTransform(46);
 for(int i=16;i>0;i--)ellipse(g,Color.FromArgb(15,255,255,255),0,0,i*1.02f,i*.29f);g.Restore(state);
 }
 return size(art,512,512);}
}
static void needle(Graphics g){
 brass(g,63.2f,7,3.6f,56.9f,true);brass(g,62.4f,6.3f,5.1f,12.9f,true);
 line(g,hex("D6AA73"),.55f,65.2f,21,65.2f,61.9f);
}
static void frame(Graphics g,bool mg){
 g.Clear(Color.FromArgb(mg?68:95,mg?106:90,mg?109:93,mg?106:90));
 using(var p=round(6.6f,5.7f,52.1f,52,3.6f))using(var pen=new Pen(Color.FromArgb(mg?171:219,mg?161:218,mg?161:218,mg?161:218),2.65f))g.DrawPath(pen,p);
}
static void hand(Graphics g){
 using(var p=new GraphicsPath()){
 p.AddBezier(30,51,30.2f,44,28.5f,43,25.3f,39.6f);
 p.AddBezier(25.3f,39.6f,22,36,19.5f,31.8f,16.9f,31.3f);
 p.AddBezier(16.9f,31.3f,14.2f,31.1f,16.1f,28.3f,19.4f,29.3f);
 p.AddBezier(19.4f,29.3f,23,30.2f,24.4f,34.9f,26.8f,33.3f);
 p.AddBezier(26.8f,33.3f,28.2f,31.5f,26.7f,24.8f,24.1f,17.1f);
 p.AddBezier(24.1f,17.1f,23.2f,14.2f,25.9f,13.8f,26.8f,16.4f);
 p.AddBezier(26.8f,16.4f,28.8f,22.4f,29.5f,26.1f,30.7f,25.6f);
 p.AddBezier(30.7f,25.6f,31.4f,25.3f,31,16,31.1f,13.8f);
 p.AddBezier(31.1f,13.8f,31.1f,10.8f,34,11.3f,34,13.8f);
 p.AddBezier(34,13.8f,34.2f,18,33.6f,25.2f,34.7f,25.4f);
 p.AddBezier(34.7f,25.4f,36,25.5f,37.4f,18.3f,38.2f,15.2f);
 p.AddBezier(38.2f,15.2f,39,12.6f,41.6f,13.5f,41,16.1f);
 p.AddBezier(41,16.1f,40,20.2f,38,26.7f,39,27.1f);
 p.AddBezier(39,27.1f,40.4f,27.5f,42.4f,21.8f,43.6f,19.9f);
 p.AddBezier(43.6f,19.9f,45.1f,17.6f,46.8f,19.2f,45.9f,21.4f);
 p.AddBezier(45.9f,21.4f,43.4f,27.4f,41.3f,30.9f,41.1f,34.6f);
 p.AddBezier(41.1f,34.6f,41,39,39.1f,40.3f,41.1f,46.3f);
 p.AddLine(41.1f,46.3f,30,51);p.CloseFigure();
 shade(g,p);}
}
static void shade(Graphics g,GraphicsPath p){
 var st=g.Save();g.TranslateTransform(1.7f,1.65f);using(var b=new SolidBrush(Color.FromArgb(239,5,4,5)))g.FillPath(b,p);
 g.Restore(st);using(var b=new SolidBrush(Color.FromArgb(237,247,245,247)))g.FillPath(b,p);}
}
