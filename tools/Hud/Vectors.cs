using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Collections.Generic;
partial class Details {
 static Bitmap pointer(){
 var m=new Bitmap(512,512);
 using(var g=Graphics.FromImage(m)){
 g.ScaleTransform(8,8);g.SmoothingMode=SmoothingMode.AntiAlias;
 using(var p=new Pen(hex("392512"),3.5f))g.DrawLine(p,40,40,60,60);
 using(var p=new Pen(hex("b78d52"),2.6f))g.DrawLine(p,40,40,60,60);
 using(var p=new Pen(hex("ffe4a0"),.8f))g.DrawLine(p,41,40,61,60);
 var tip=new PointF(30,30);var l=new PointF(37.6f,49.5f);var r=new PointF(49.5f,37.6f);var mid=new PointF(40.9f,40.9f);
 using(var br=new LinearGradientBrush(tip,mid,hex("e1c085"),hex("714a21")))g.FillPolygon(br,new[]{tip,l,r});
 using(var br=new LinearGradientBrush(tip,r,hex("fff3c5"),hex("bf8634")))g.FillPolygon(br,new[]{tip,mid,r});
 using(var p=new Pen(hex("f4d893"),.64f))g.DrawLine(p,tip,r);
 using(var p=new Pen(hex("4d3114"),.55f))g.DrawLines(p,new[]{tip,l,mid,r});
 }return m;}
 static void reduce(List<PointF> pts,int lo,int hi,float tol,List<PointF> result){
 var p=pts[lo];var q=pts[hi];float dx=q.X-p.X,dy=q.Y-p.Y;
 int cut=-1;float best=tol*tol;
 for(int i=lo+1;i<hi;i++){
 float x=pts[i].X-p.X,y=pts[i].Y-p.Y,t=Math.Max(0,Math.Min(1,(x*dx+y*dy)/(dx*dx+dy*dy+.000001f)));
 x-=t*dx;y-=t*dy;if(x*x+y*y>best){best=x*x+y*y;cut=i;}}
 if(cut<0){result.Add(p);return;}reduce(pts,lo,cut,tol,result);reduce(pts,cut,hi,tol,result);}
 static GraphicsPath trace(float[,] field,float level,float tol){
 var path=new GraphicsPath(FillMode.Alternate);
 var next=new Dictionary<PointF,PointF>();
 for(int y=0;y<field.GetLength(1)-1;y++)for(int x=0;x<field.GetLength(0)-1;x++){
 var v=new[]{field[x,y],field[x+1,y],field[x+1,y+1],field[x,y+1]};
 var dx=new[]{0,1,1,0};var dy=new[]{0,0,1,1};
 for(int i=0;i<4;i++){
 int j=(i+1)%4;if(v[i]>=level||v[j]<level)continue;
 PointF[] ends=new PointF[2];int id=0;
 for(int t=i;t<i+4;t++){
 int a=t%4,b=(a+1)%4;if((v[a]<level)==(v[b]<level))continue;
 if(a>1){int tmp=a;a=b;b=tmp;}
 float f=(level-v[a])/(v[b]-v[a]);
 ends[id++]=new PointF(x-.5f+dx[a]+(dx[b]-dx[a])*f,y-.5f+dy[a]+(dy[b]-dy[a])*f);
 if(id==2)break;}
 next[ends[0]]=ends[1];}}
 foreach(var start in new List<PointF>(next.Keys)){
 if(!next.ContainsKey(start))continue;
 var ring=new List<PointF>();PointF cur=start,other;
 while(next.TryGetValue(cur,out other)){ring.Add(cur);next.Remove(cur);cur=other;}
 if(cur!=start||ring.Count<3)continue;
 ring.Add(start);var points=new List<PointF>();reduce(ring,0,ring.Count-1,tol,points);
 if(points.Count>=3)path.AddPolygon(points.ToArray());}
 return path;}
 static Bitmap vector(Bitmap b,bool font){
 int w=b.Width,h=b.Height;
 var alpha=new float[w+2,h+2];var inside=new float[w+2,h+2];int peak=0;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
 var c=b.GetPixel(x,y);alpha[x+1,y+1]=c.A;inside[x+1,y+1]=Math.Min(c.A,c.G);peak=Math.Max(peak,(int)c.A);}
 int cap=font||peak>180?255:128;
 int scale=font?4:8;
 var m=new Bitmap(w*scale,h*scale);
 using(var g=Graphics.FromImage(m))using(var outline=trace(alpha,.4653f*cap,font?.095f:.56f)){
 g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.Half;g.ScaleTransform(scale,scale);
 if(font)g.FillPath(Brushes.White,outline);
 else{
 using(var body=new LinearGradientBrush(new Point(0,0),new Point(0,h),hex("b2b2b2"),hex("636363")))g.FillPath(body,outline);
 using(var pen=new Pen(hex("151515"),1.05f)){pen.LineJoin=LineJoin.Round;g.DrawPath(pen,outline);}
 g.SetClip(outline);
 using(var rim=new Pen(hex("505050"),2.2f)){
 rim.LineJoin=LineJoin.Round;g.DrawPath(rim,outline);}
 using(var pen=new Pen(hex("151515"),1.1f)){pen.LineJoin=LineJoin.Round;g.DrawPath(pen,outline);}
 }} if(cap==128)for(int y=0;y<m.Height;y++)for(int x=0;x<m.Width;x++){var c=m.GetPixel(x,y);if(c.A>0)m.SetPixel(x,y,Color.FromArgb(c.A/2,c));}
 return m;}
}
