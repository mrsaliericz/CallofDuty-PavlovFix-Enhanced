using System;
using System.IO;
using System.IO.Compression;
using System.Drawing;
using System.Drawing.Drawing2D;
partial class Details{
static Bitmap Make(string key,Bitmap b){
 if(key.Contains("_0.dds")) return enhance(b,4,false);
 if(key.Contains("thumb")||key.EndsWith("scrollbar.tga"))return enhance(b,8,false);
 int f=b.Width==256?4:8;
 var m=new Bitmap(b.Width*f,b.Height*f);
 using(var g=Graphics.FromImage(m)){
 g.ScaleTransform(f,f);g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.Half;
 if(key.Contains("clock")){
 g.Clear(Color.Black);g.TranslateTransform(128,128);
 using(var p=new GraphicsPath()){
 p.AddEllipse(-125,-125,250,250);
 using(var br=new PathGradientBrush(p)){br.CenterColor=hex("292829");br.SurroundColors=new[]{Color.Black};
 br.Blend=new Blend{Positions=new[]{0f,.19f,.45f,1f},Factors=new[]{0f,.58f,1f,1f}};g.FillPath(br,p);}}
 foreach(int r in new[]{125,119,114,103})using(var pen=new Pen(hex(r==125?"988f87":"796f66"),r==125?1.12f:.65f))g.DrawEllipse(pen,-r,-r,r*2,r*2);
 using(var pen=new Pen(hex("292829"),5))g.DrawEllipse(pen,-122,-122,244,244);
 for(int i=0;i<24;i++){
 if(i%6!=0){
 using(var pen=new Pen(hex("292829"),10))g.DrawArc(pen,-108,-108,216,216,-97.55f,15.1f);
 using(var pen=new Pen(hex("c1b6a9"),i%2==0?1.45f:1f))g.DrawLine(pen,0,-116,0,i%2==0?-105:-111);}
 g.RotateTransform(15);}
 g.ResetTransform();g.ScaleTransform(f,f);
 using(var font=new Font("Arial",17,FontStyle.Bold,GraphicsUnit.Pixel))
 using(var fmt=new StringFormat{Alignment=StringAlignment.Center,LineAlignment=StringAlignment.Center})
 using(var br=new SolidBrush(hex("d4cec6"))){
 g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAlias;
 g.DrawString("12",font,br,128,17,fmt);g.DrawString("3",font,br,240,128,fmt);
 g.DrawString("9",font,br,17,128,fmt);g.DrawString("6",font,br,128,240,fmt);
 using(var p=new Pen(br,1.9f)){g.DrawLine(p,12,137.5f,22,137.5f);g.DrawLine(p,123,229.9f,133,229.9f);}}
 }else if(key.Contains("bomber")){
 g.TranslateTransform(16,16);
 using(var path=new GraphicsPath()){
 for(int i=0;i<4;i++){path.AddLine(-10,-14.5f,10,-14.5f);path.AddBezier(10,-14.5f,6,-11,3.8f,-8,3.2f,-3.2f);path.AddBezier(3.2f,-3.2f,8,-3.8f,11,-6,14.5f,-10);
 using(var tr=new Matrix()){tr.Rotate(-90);path.Transform(tr);}}
 path.CloseFigure();g.FillPath(Brushes.Black,path);
 using(var p=new Pen(Brushes.White,1.31f)){p.LineJoin=LineJoin.Round;g.DrawPath(p,path);}}
 }else if(key.Contains("arrow")){
 g.TranslateTransform(8,8);g.RotateTransform(key.Contains("left")?90:key.Contains("right")?-90:key.Contains("up")?180:0);
 using(var br=new SolidBrush(Color.FromArgb(224,222,222,222)))g.FillPolygon(br,new[]{new PointF(-8,-8),new PointF(8,-8),new PointF(0,8)});
 }else if(key.Contains("sliderbutt")){
 using(var br=new SolidBrush(hex("bdbdbd")))g.FillEllipse(br,1,9,14,14);
 using(var pen=new Pen(hex("efefef"),.87f))g.DrawArc(pen,1,9,14,14,150,180);
 }else{
 using(var p=new GraphicsPath()){p.AddArc(1,1,10,10,180,90);p.AddArc(117,1,10,10,270,90);p.AddArc(117,5,10,10,0,90);p.AddArc(1,5,10,10,90,90);p.CloseFigure();
 using(var br=new SolidBrush(Color.FromArgb(79,81,81,81)))g.FillPath(br,p);
 using(var pen=new Pen(Color.FromArgb(165,200,200,200),.9f))g.DrawPath(pen,p);}}
 }return m;}
}
