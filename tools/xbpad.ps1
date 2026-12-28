using namespace System.Drawing
Add-Type -AssemblyName System.Drawing
$b=[Bitmap]::new(512,512)
$g=[Graphics]::FromImage($b)
$g.SmoothingMode='AntiAlias'
$g.TextRenderingHint='AntiAliasGridFit'
$pen=[Pen]::new([Color]::White,7)
$pen.StartCap=$pen.EndCap='Round'
$dark=[SolidBrush]::new([Color]::FromArgb(253,16,19,23))
$font=[Font]::new('Arial',47,[FontStyle]::Bold,[GraphicsUnit]::Pixel)
$face=[Font]::new('Arial',82,[FontStyle]::Bold,[GraphicsUnit]::Pixel)
$fmt=[StringFormat]::new()
$fmt.Alignment=$fmt.LineAlignment='Center'
for($i=0;$i -lt 12;$i++){
 $g.ResetTransform()
 $g.TranslateTransform(64+128*($i%4),64+128*[math]::Floor($i/4))
 $g.FillEllipse($dark,-61,-61,122,122)
 $g.DrawEllipse([Pen]::new([Color]::White,4),-56,-56,112,112)
 if($i -lt 4){
  $ink=[SolidBrush]::new([ColorTranslator]::FromHtml(@('#75E34D','#FF574D','#44B5FF','#FFCE28')[$i]))
  $g.DrawString(@('A','B','X','Y')[$i],$face,$ink,[PointF]::new(0,2),$fmt)
 }elseif($i -lt 10){
  $g.DrawString(@('LB','RB','LT','RT','LS','RS')[$i-4],$font,[Brushes]::White,[PointF]::new(0,1),$fmt)
 }elseif($i -eq 10){
  $g.DrawRectangle($pen,-32,-25,44,33)
  $g.FillRectangle($dark,-14,-9,50,37)
  $g.DrawRectangle($pen,-12,-8,44,33)
 }else{
  foreach($y in @(-20,0,20)){$g.DrawLine($pen,-26,$y,26,$y)}
 }
}
$g.Dispose()
$raw=[byte[]]::new(512*512*4)
$d=$b.LockBits([Rectangle]::new(0,0,512,512),'ReadOnly','Format32bppArgb')
[Runtime.InteropServices.Marshal]::Copy($d.Scan0,$raw,0,$raw.Length)
$b.UnlockBits($d)
[IO.File]::WriteAllBytes("$PWD\xbox.raw",$raw)
$b.Dispose()
