# PB08. Standalone Redline combat artwork. Windows PowerShell and local Impact.
# No font files shipped. The six English phase labels are fixed painted assets.
$ErrorActionPreference = 'Stop'
$out = Join-Path (Split-Path $PSScriptRoot) 'Plugins/PointBlankRange/Resources/Dock04/Combat'
New-Item -ItemType Directory -Force -Path $out | Out-Null
if (-not ('RedlineCombatArt' -as [type])) {
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
public static class RedlineCombatArt {
    static void Layer(string root, string name, int w, int h, Action<Graphics> paint) {
        using (var bmp = new Bitmap(3*w,3*h,PixelFormat.Format32bppArgb))
        using (var g = Graphics.FromImage(bmp)) {
            g.ScaleTransform(3,3);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            paint(g);
            bmp.Save(Path.Combine(root,name+".png"),ImageFormat.Png);
        }
    }
    static void Heading(string root,string id,string text,int width) {
        Layer(root,id,264,32,g => {
            using (var face = new FontFamily("Impact"))
            using (var shape = new GraphicsPath()) {
                float pos = 0;
                foreach (char c in text) {
                    if (c==' ') { pos+=5.5f; continue; }
                    using (var glyph = new GraphicsPath()) {
                        glyph.AddString(c.ToString(),face,0,25,PointF.Empty,StringFormat.GenericTypographic);
                        var r = glyph.GetBounds();
                        using (var shift = new Matrix(1,0,0,1,pos-r.Left,0)) glyph.Transform(shift);
                        shape.AddPath(glyph,false);
                        pos += r.Width+2.15f;
                    }
                }
                using (var map = new Matrix(shape.GetBounds(),new PointF[] {
                    new PointF(7,4),new PointF(width+2,4),new PointF(2,25)
                })) shape.Transform(map);
                g.TranslateTransform(0,1.5f);
                using (var shadow = new SolidBrush(Color.FromArgb(180,10,6,4))) g.FillPath(shadow,shape);
                for (int r=5;r>=1;r-=2)
                    using (var shade = new Pen(Color.FromArgb(24,0,0,0),r) { LineJoin=LineJoin.Round }) g.DrawPath(shade,shape);
                g.TranslateTransform(0,-1.5f);
                using (var ink = new SolidBrush(Color.FromArgb(255,242,223))) g.FillPath(ink,shape);
            }
        });
    }
    public static void Build(string root) {
        Heading(root,"Secure","SECURE THE SHIPMENT",248);
        Heading(root,"Load","LOAD THE SHIPMENT",224);
        Heading(root,"Escort","ESCORT THE CARRIER",236);
        Heading(root,"Extract","EXTRACT THE CREW",210);
        Heading(root,"Board","BOARD THE VAN",172);
        Heading(root,"Stay","STAY ON BOARD",168);
        Layer(root,"Tick",20,12,g => g.FillPolygon(Brushes.White,new Point[] {
            new Point(4,0),new Point(20,0),new Point(16,12),new Point(0,12)
        }));
        Layer(root,"Swash",248,13,g => {
            var rand = new Random(407);
            using (var brush = new LinearGradientBrush(new Point(0,0),new Point(248,0),
                Color.FromArgb(255,78,38),Color.FromArgb(205,45,24))) {
                g.FillPolygon(brush,new PointF[] {
                    new PointF(0,4),new PointF(172,1),new PointF(207,1.3f),new PointF(243,.9f),
                    new PointF(241,2),new PointF(248,3),new PointF(236,5),new PointF(244,5.4f),
                    new PointF(213,7),new PointF(42,11.2f),new PointF(4,11.7f),new PointF(6,10),new PointF(1,8)
                });
            }
            for (int i=0;i<140;i++) {
                float x=rand.Next(3,226), y=(i%2==0?4:11)-x*.018f+rand.Next(-2,3)*.46f;
                using (var stroke = new Pen(Color.FromArgb(rand.Next(60,195),244,67,32),rand.Next(1,4)*.22f))
                    g.DrawLine(stroke,x,y,x+rand.Next(3,22),y-.35f);
            }
            for (int i=0;i<110;i++) {
                float x=rand.Next(2,217), y=rand.Next(5,11)-x*.018f;
                using (var stroke = new Pen(Color.FromArgb(rand.Next(10,58),100,23,5),.36f))
                    g.DrawLine(stroke,x,y,x+rand.Next(2,29),y-.39f);
            }
        });
        using (var plate = new Bitmap(310,96,PixelFormat.Format32bppArgb)) {
            for (int x=0;x<310;x++) {
                double u=x/309.0;
                int a=(int)Math.Round(204*(1-u*u*(3-2*u)));
                for (int y=0;y<96;y++) plate.SetPixel(x,y,Color.FromArgb(a,7,8,10));
            }
            plate.Save(Path.Combine(root,"Plate.png"),ImageFormat.Png);
        }
        using (var img = new Bitmap(384,224,PixelFormat.Format32bppArgb)) {
            for (int y=0;y<224;y++)
            for (int x=0;x<384;x++) {
                double t=Math.Min(1,Math.Sqrt(x*x/(383.0*383)+y*y/(223.0*223)));
                img.SetPixel(x,y,Color.FromArgb((int)Math.Round(211*(1-t*t*(3-2*t))),3,4,6));
            }
            img.Save(Path.Combine(root,"Corner.png"),ImageFormat.Png);
        }
    }
}
"@
}
[RedlineCombatArt]::Build($out)
