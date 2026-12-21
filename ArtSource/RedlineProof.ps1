# Standalone proof art for the Redline comparison widget. Requires Windows PowerShell and installed Impact.
# Bakes two fixed English labels, no font files are copied. Panels use straight alpha and sRGB.
param([switch]$LootHeadingsOnly)
$ErrorActionPreference='Stop'
$out=Join-Path (Split-Path $PSScriptRoot) 'Plugins/PointBlankRange/Resources/Dock04/Proof'
New-Item -ItemType Directory -Force -Path $out | Out-Null
if (-not ('RedlineArt' -as [type])) {
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
public static class RedlineArt {
    static void Panel(string root,bool cash) {
        int w=cash?220:300,h=cash?145:550;
        Random rng = new Random(362);
        using (var bmp=new Bitmap(w,h)) {
            for(int y=0;y<h;y++) for(int x=0;x<w;x++) {
                double u=x/(w-1.0), v=y/(h-1.0);
                double n=(rng.NextDouble()+rng.NextDouble()-1)*3;
                double t=Math.Min(1,Math.Sqrt(2*((u-.5)*(u-.5)+(v-.5)*(v-.5))));
                double d=.435*u+.565*v;
                bool edge=x==0 || y==0 || x==w-1 || y==h-1;
                Color c;
                if(cash) {
                    double light=1-t;
                    c=edge?Color.FromArgb(119,190,150,80):
                        Color.FromArgb((int)(112-27*light),(int)(64+67*light+n),(int)(47+60*light+n),(int)(24+35*light+n));
                } else {
                    double rim=y==0?31:edge?6:0;
                    c=Color.FromArgb((int)(223-42*d),(int)(16-4*d+n+rim),(int)(21-7*d+n+rim),(int)(25-8*d+n+rim));
                }
                bmp.SetPixel(x,y,c);
            }
            bmp.Save(Path.Combine(root,cash?"CashTile.png":"Glass.png"),ImageFormat.Png);
        }
    }
    static void Heading(string root,string name,int width) {
        using(var bmp=new Bitmap(630,144))
        using(var g=Graphics.FromImage(bmp))
        using(var face=new FontFamily("Impact"))
        using(var shape=new GraphicsPath()) {
            g.ScaleTransform(3,3);
            g.SmoothingMode=SmoothingMode.AntiAlias;
            float pos=0;
            foreach(char ch in name.ToUpperInvariant()) {
                using(var glyph=new GraphicsPath()) {
                    glyph.AddString(ch.ToString(),face,0,25,PointF.Empty,StringFormat.GenericTypographic);
                    RectangleF r=glyph.GetBounds();
                    using(var offset=new Matrix(1,0,0,1,pos-r.Left,0)) glyph.Transform(offset);
                    shape.AddPath(glyph,false);
                    pos+=r.Width+2.25f;
                }
            }
            RectangleF b=shape.GetBounds();
            using(var map=new Matrix(b,new PointF[]{new PointF(15,7),new PointF(15+width,7),new PointF(10,28)})) shape.Transform(map);
            Random rand=new Random(width);
            float w=width+23;
            g.TranslateTransform(0,8);
            g.ScaleTransform(1,.82f);
            using(var brush=new LinearGradientBrush(new Point(0,30),new Point(width+25,25),Color.FromArgb(240,64,31),Color.FromArgb(198,45,22))) {
                g.FillPolygon(brush,new PointF[]{
                    new PointF(4,24),new PointF(26,22),new PointF(19,21),new PointF(w-18,19),
                    new PointF(w-21,21),new PointF(w,20),new PointF(w-9,26),new PointF(w-6,26),
                    new PointF(w-16,32),new PointF(w-12,32),new PointF(w*.68f,35),new PointF(2,38),new PointF(10,31)});
                for(int i=0;i<74;i++){
                    float x=rand.Next(6,width-2), y=(i%2==0?22:37)-x*.022f+rand.Next(-2,3);
                    using(var p=new Pen(Color.FromArgb(rand.Next(70,230),235,64,32),rand.Next(1,4)*.28f))
                        g.DrawLine(p,x,y,x+rand.Next(2,23),y-.55f);
                }
                for(int i=0;i<112;i++){
                    float x=rand.Next(12,width),y=rand.Next(23,35);
                    using(var p=new Pen(Color.FromArgb(rand.Next(8,47),94,22,12),.45f))
                        g.DrawLine(p,x,y,x+rand.Next(1,19),y-.48f);
                }
            }
            g.ResetTransform();
            g.ScaleTransform(3,3);
            g.TranslateTransform(0,1.25f);
            using(var dark=new SolidBrush(Color.FromArgb(156,13,5,1))) g.FillPath(dark,shape);
            using(var halo=new Pen(Color.FromArgb(45,15,4,2),1.65f)) g.DrawPath(halo,shape);
            g.TranslateTransform(0,-1.25f);
            using(var cream=new SolidBrush(Color.FromArgb(255,242,223))) g.FillPath(cream,shape);
            bmp.Save(Path.Combine(root,name+".png"),ImageFormat.Png);
        }
    }
    public static void Build(string root, bool lootOnly) {
        Heading(root,"Vicinity",96);
        Heading(root,"Lockbox",101);
        if (lootOnly) return;
        Heading(root,"Equipment",119);
        Heading(root,"Backpack",112);
        using(var cap=new Bitmap(240,63))
        using(var g=Graphics.FromImage(cap)) {
            g.SmoothingMode=SmoothingMode.AntiAlias;
            g.FillPolygon(Brushes.White,new Point[]{new Point(0,0),new Point(201,0),new Point(240,63),new Point(0,63)});
            cap.Save(Path.Combine(root,"Tab.png"),ImageFormat.Png);
        }
        using(var lines=new Bitmap(120,99))
        using(var g=Graphics.FromImage(lines))
        using(var pen=new Pen(Color.FromArgb(16,255,255,255),4)) {
            g.SmoothingMode=SmoothingMode.AntiAlias;
            for(int x=0;x<220;x+=14) g.DrawLine(pen,x,0,x-80,99);
            lines.Save(Path.Combine(root,"Hatch.png"),ImageFormat.Png);
        }
        Panel(root,false);
        Panel(root,true);
    }
}
"@
}
[RedlineArt]::Build($out, $LootHeadingsOnly.IsPresent)
