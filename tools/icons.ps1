using namespace System.Drawing
Add-Type -AssemblyName System.Drawing
$b=[Bitmap]::new(512,512)
$g=[Graphics]::FromImage($b)
$g.SmoothingMode='AntiAlias'
$g.TextRenderingHint='AntiAliasGridFit'
$pen=[Pen]::new([Color]::White,8)
$pen.StartCap=$pen.EndCap='Round'
$dark=[SolidBrush]::new([Color]::FromArgb(245,22,25,33))
$font=[Font]::new('Arial',49,[FontStyle]::Bold,[GraphicsUnit]::Pixel)
$fmt=[StringFormat]::new()
$fmt.Alignment=$fmt.LineAlignment='Center'
for($i=0;$i -lt 15;$i++){
$g.ResetTransform()
$g.TranslateTransform(64+128*($i%4),64+128*[math]::Floor($i/4))
$g.FillEllipse($dark,-61,-61,122,122)
$g.DrawEllipse([Pen]::new([Color]::White,4),-56,-56,112,112)
switch($i){
0 {$g.DrawLine($pen,-24,-24,24,24);$g.DrawLine($pen,-24,24,24,-24)}
1 {$g.DrawEllipse($pen,-31,-31,62,62)}
2 {$g.DrawRectangle($pen,-26,-26,52,52)}
3 {$g.DrawPolygon($pen,[Point[]]@([Point]::new(0,-34),[Point]::new(34,25),[Point]::new(-34,25)))}
14 {
    # DualSense Share / Create button and its three rays.
    $g.DrawLine($pen,-24,-14,-36,-29)
    $g.DrawLine($pen,0,-23,0,-41)
    $g.DrawLine($pen,24,-14,36,-29)
    $g.DrawEllipse($pen,-14,-4,28,43)
}
default {if($i -lt 10){$g.DrawString(@('L1','R1','L2','R2','L3','R3')[$i-4],$font,[Brushes]::White,[PointF]::new(0,1),$fmt)}
else{$g.RotateTransform(@(0,180,-90,90)[$i-10]);$g.DrawLine($pen,0,-30,0,31);$g.DrawLine($pen,0,-30,-26,-4);$g.DrawLine($pen,0,-30,26,-4)}}
}
}
$g.Dispose()
$b.Save("$PWD\buttons.bmp",[Imaging.ImageFormat]::Bmp)
$raw=[byte[]]::new(512*512*4)
$d=$b.LockBits([Rectangle]::new(0,0,512,512),'ReadOnly','Format32bppArgb')
[Runtime.InteropServices.Marshal]::Copy($d.Scan0,$raw,0,$raw.Length)
$b.UnlockBits($d)
[IO.File]::WriteAllBytes("$PWD\buttons.raw",$raw)
