"""Lean Anton seven degrees so headlines match the Rift Heist logo.  python ArtSource/HUD/lean.py Anton-Regular.ttf
Needs fonttools. The result is renamed, as the SIL Open Font License asks of modified versions."""
import math, sys
from pathlib import Path
from fontTools.ttLib import TTFont
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
f = TTFont(sys.argv[1]); gs = f.getGlyphSet(); k = math.tan(math.radians(7)); out = {}
mid = f['OS/2'].sCapHeight/2
for n in f.getGlyphOrder():
    rec = DecomposingRecordingPen(gs); gs[n].draw(rec); pen = TTGlyphPen(None)
    rec.replay(TransformPen(pen, (1, 0, k, 1, -k*mid, 0))); out[n] = pen.glyph()
for n, g in out.items():
    f['glyf'][n] = g; g.recalcBounds(f['glyf']); f['hmtx'][n] = (f['hmtx'][n][0], getattr(g, 'xMin', 0) or 0)
for t in ('fpgm', 'prep', 'cvt ', 'gasp', 'DSIG'):
    if t in f: del f[t]
for r in f['name'].names:
    if r.nameID in (1, 3, 4, 6, 16): r.string = 'RiftHeadline' if r.nameID == 6 else 'Rift Headline'
f.save(Path(__file__).resolve().parents[2]/'Plugins/PointBlankRange/Resources/Dock04/Fonts/RiftHeadline.ttf')
