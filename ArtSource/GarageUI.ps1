# Regenerate the Split Signal garage title with Windows PowerShell.
$folder=Join-Path $PSScriptRoot '../Plugins/PointBlankRange/Resources/Dock04/Garage'
[void][System.IO.Directory]::CreateDirectory($folder)
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
public static class GarageSignal {
    static PointF Pt(float x,float y) { return new PointF(x,y); }
    static void Word(Graphics g, string text, float start, float width, Brush face, Brush shadow) {
        using (var path=new GraphicsPath())
        using (var family=new FontFamily("Impact")) {
            path.AddString(text,family,0,120,Point.Empty,StringFormat.GenericTypographic);
            var b=path.GetBounds();
            float sx=width/b.Width, sy=102/b.Height;
            using(var m=new Matrix(sx,0,-.1f*sy,sy,start-b.X*sx+.1f*b.Y*sy,24-b.Y*sy))
                path.Transform(m);
            g.TranslateTransform(5,6);
            g.FillPath(shadow,path);
            g.TranslateTransform(-5,-6);
            g.FillPath(face,path);
        }
    }
    public static void Draw(string file) {
        using(var b=new Bitmap(1620,450))
        using(var g=Graphics.FromImage(b))
        using(var cream=new SolidBrush(Color.FromArgb(255,240,214)))
        using(var dark=new SolidBrush(Color.FromArgb(223,20,14,12)))
        using(var flame=new SolidBrush(Color.FromArgb(255,86,44))) {
            g.ScaleTransform(3,3);
            g.SmoothingMode=SmoothingMode.AntiAlias;
            Word(g,"RIFT",14,203,cream,dark);
            Word(g,"HEIST",267,269,cream,dark);
            var stroke=new[]{Pt(197,148),Pt(235,33),Pt(251,9),Pt(250,14),Pt(268,0),Pt(231,82),Pt(208,142),Pt(211,126)};
            g.TranslateTransform(5,4);
            g.FillPolygon(dark,stroke);
            g.TranslateTransform(-5,-4);
            g.FillPolygon(flame,stroke);
            g.FillPolygon(flame,new[]{Pt(222,136),Pt(270,10),Pt(244,95),Pt(244,89)});
            b.Save(file,ImageFormat.Png);
        }
    }
}
"@
[GarageSignal]::Draw((Join-Path $folder 'Signal.png'))
