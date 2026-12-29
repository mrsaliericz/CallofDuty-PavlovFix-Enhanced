using System;
using System.Drawing;
using System.Drawing.Drawing2D;
partial class Details{
static Color grayC(int v){return Color.FromArgb(v,v,v);}
static Bitmap Aircraft(string k){
 var m=new Bitmap(1024,1024);
 using(var g=Graphics.FromImage(m))using(var path=new GraphicsPath())
 using(var line=new Pen(grayC(170),3.7f))using(var seam=new Pen(grayC(79),2.3f))
 using(var detail=new Pen(grayC(53),1.9f))using(var body=new SolidBrush(grayC(34))){
 g.Clear(Color.Black);g.SmoothingMode=SmoothingMode.AntiAlias;line.LineJoin=LineJoin.Round;line.StartCap=line.EndCap=LineCap.Round;
 if(k.Contains("@r")&&!k.Contains("radio")){g.TranslateTransform(1028,0);g.ScaleTransform(-1,1);}
 if(k.Contains("wing")){
 path.AddLine(486,368,457,372);
 path.AddLine(457,372,454,327);path.AddLine(454,327,442,327);path.AddLine(442,327,438,310);path.AddLine(438,310,434,327);path.AddLine(434,327,420,327);path.AddLine(420,327,420,378);
 path.AddLine(420,378,367,386);path.AddLine(367,386,366,344);path.AddLine(366,344,354,344);path.AddLine(354,344,350,329);path.AddLine(350,329,346,344);path.AddLine(346,344,335,344);path.AddLine(335,344,334,391);
 path.AddLine(334,391,145,420);path.AddBezier(145,420,101,426,105,477,145,483);
 path.AddLine(145,483,484,516);path.CloseFigure();
 g.FillPath(body,path);g.DrawPath(line,path);
 g.DrawLine(detail,146,431,332,403);g.DrawLine(detail,149,466,473,463);
 g.DrawLine(detail,150,475,472,504);
 for(int x=151;x<327;x+=22)g.DrawLine(detail,x,434-(x-151)*.15f,x,463);
 foreach(int x in new[]{350,438}){
 int y=x==350?350:334;
 g.DrawLine(seam,x-13,y+5,x+13,y+5);
 g.DrawBezier(seam,x-15,y+35,x-12,450,x+12,450,x+15,y+35);
 g.DrawLine(detail,x-9,y+15,x+9,y+15);g.DrawLine(detail,x,444,x,465);}
 g.DrawLine(detail,290,400,290,493);g.DrawLine(detail,391,386,391,501);
 g.DrawLine(seam,463,474,463,484);
 }else if(k.Contains("cockpit")){
 path.AddBezier(490,446,481,356,481,248,514,248);
 path.AddBezier(514,248,547,248,547,356,538,446);path.CloseFigure();
 g.FillPath(body,path);g.DrawPath(line,path);
 g.DrawArc(seam,495,254,38,53,205,130);g.DrawEllipse(detail,506,286,16,19);
 g.DrawArc(seam,490,320,48,38,190,160);g.DrawLine(detail,514,320,514,349);
 g.DrawEllipse(detail,499,357,30,30);g.DrawRectangle(detail,503,398,22,32);
 g.DrawLine(line,493,275,486,260);g.DrawLine(line,536,285,544,274);
 }else if(k.Contains("radio")){
 g.FillRectangle(body,484,446,60,64);g.DrawRectangle(line,484,446,60,64);
 g.DrawRectangle(detail,503,455,22,45);g.DrawLine(detail,503,477,525,477);
 }else if(k.Contains("waist")){
 path.AddLine(487,510,514,510);path.AddLine(514,510,514,626);path.AddLine(514,626,491,626);path.CloseFigure();
 g.FillPath(body,path);g.DrawLines(line,new[]{new Point(514,510),new Point(487,510),new Point(491,626),new Point(514,626)});
 g.DrawLine(detail,510,517,510,619);
 int pos=k.Contains("@l")?596:562;g.DrawLine(line,490,pos,478,pos+11);
 }else{
 path.AddLine(514,626,493,626);path.AddLine(493,626,495,684);path.AddLine(495,684,365,716);
 path.AddBezier(365,716,344,721,344,747,365,751);path.AddLine(365,751,502,761);
 path.AddLine(502,761,503,803);path.AddLine(503,803,514,813);path.CloseFigure();
 g.FillPath(body,path);g.DrawPath(detail,path);
 var pts=path.PathPoints;
 g.DrawLine(line,514,626,493,626);g.DrawLine(line,493,626,495,684);g.DrawLine(line,495,684,365,716);
 g.DrawBezier(line,365,716,344,721,344,747,365,751);g.DrawLine(line,365,751,502,761);
 g.DrawLines(line,new[]{new Point(502,761),new Point(503,803),new Point(514,813)});
 g.DrawLine(line,510,811,510,828);g.DrawLine(detail,369,730,497,730);g.DrawLine(seam,505,646,509,751);
 for(int x=374;x<497;x+=13)g.DrawLine(detail,x,732,x,744);
 }
 }return m;}
}
