"""Paint the things the interface is made of: the logo slash, the torn screen edge, and lit props.

python ArtSource/HUD/props.py     Needs Pillow, numpy and opencv-python.
Props are small height maps with real shading, so they sit in the scene instead of on top of it.
Grid positions match DockPack.inl: cells are 77 units, drawn here at two pixels a unit.
"""
from pathlib import Path
import math, random
import cv2, numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
HERE = Path(__file__).resolve().parent
OUT = HERE.parents[1]/'Plugins/PointBlankRange/Resources/Dock04/HUD'; OUT.mkdir(parents=True, exist_ok=True)
CREAM, RIFT, COAL = (255, 240, 217), (255, 90, 51), (61, 56, 56)

# ---------------------------------------------------------------- logo and slashes
# Outline traced from logo.png. Every meter, bullet and tear in the game is cut from this shape.
MAIN = [(1222,88),(1149,139),(1143,123),(1090,209),(934,679),(955,653),(993,596),(983,648),(1061,499),(1059,502),(1072,470)]
STRAND = [(1245,112),(1215,157),(1214,149),(1184,218),(1043,620),(1068,568),(1060,599),(1122,453),(1186,268)]

def poly(size, polys, ss=4, fill=(255, 255, 255, 255)):
    im = Image.new('RGBA', (size[0]*ss, size[1]*ss), (*fill[:3], 0)); d = ImageDraw.Draw(im)
    for p in polys: d.polygon([(x*ss, y*ss) for x, y in p], fill=fill)
    return im.resize(size, Image.LANCZOS)

def logo():
    im = Image.open(HERE/'logo.png').convert('RGBA'); im = im.crop(im.getbbox())
    im.resize((900, round(900*im.height/im.width)), Image.LANCZOS).save(OUT/'Logo.png')
    k = .5; fit = lambda P: [((x-930)*k, (y-84)*k) for x, y in P]
    poly((160, 300), [fit(MAIN), fit(STRAND)]).save(OUT/'Slash.png')
    # One cut from the same hand, for meters. Drawn small, so the points stay blunt.
    poly((26, 72), [[(24.5,1),(16,7),(15,5),(1.5,71),(8,64),(11,66),(20,30)]]).save(OUT/'Sliver.png')

# Longer cuts in the same hand: straight runs, a sudden notch, a spiked end.
RIP = [(0,58),(26,30),(34,41),(96,14),(640,9),(652,18),(1030,12),(1160,0),(1096,33),(1130,38),(1010,70),(1019,80),(900,106),(420,112),(404,103),(60,118),(84,99),(14,104),(30,80)]
RIP_STRAND = [(300,124),(760,116),(1085,90),(790,125)]
OPEN = [(0,92),(210,69),(226,79),(430,40),(646,29),(662,45),(824,13),(1012,33),(1030,24),(1240,63),(1500,83),(1288,99),(1268,90),(1060,133),(892,128),(868,146),(690,159),(480,128),(464,140),(250,105)]
OPEN_STRAND = [[(300,30),(520,14),(700,8),(540,22)],[(860,166),(1100,152),(1300,122),(1120,160)],[(60,70),(180,54),(300,48),(190,62)]]

def edge():
    """The torn edge that splits a menu from the garage behind it. 260 x 720 units."""
    W, H, s = 520, 1440, 2
    line = lambda y: 430-(y/H)*250
    def tear(off, knots):
        """knots = (y, jump): the cut runs straight, then snaps sideways."""
        pts = [(line(-10)+off, -10)]; j = 0
        for y, k in knots: pts += [(line(y)+off+j, y), (line(y+16)+off+k, y+16)]; j = k*.35
        return pts+[(line(H+20)+off+j, H+20)]
    im = Image.new('RGBA', (W*s, H*s), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    S = lambda P: [(x*s, y*s) for x, y in P]
    a = tear(30, [(170, 26), (420, -12), (690, 20), (980, 30), (1210, -8)]); b = tear(0, [(90, -14), (330, 12), (560, -16), (860, 10), (1120, -18), (1330, 8)])
    d.polygon(S([(x+13, y+17) for x, y in a]+[(0, H+20), (0, -10)]), fill=(20, 17, 18, 235))
    d.polygon(S(a+[(0, H+20), (0, -10)]), fill=(*RIFT, 255))
    d.polygon(S(b+[(0, H+20), (0, -10)]), fill=(13, 22, 25, 255))
    # Strands that did not quite come away.
    for y0, L, o in ((150, 420, 58), (760, 330, 50), (1130, 240, 44), (60, 160, 72)):
        P = [(line(y0)+o, y0), (line(y0+L*.3)+o+7, y0+L*.3), (line(y0+L)+o-5, y0+L), (line(y0+L*.6)+o-3, y0+L*.6)]
        d.polygon(S([(x+9, y+12) for x, y in P]), fill=(20, 17, 18, 235)); d.polygon(S(P), fill=(*RIFT, 255))
    im.resize((W, H), Image.LANCZOS).save(OUT/'Edge.png')

def key(name, w, h=60):
    s = 4; im = Image.new('RGBA', (w*s, h*s), (0, 0, 0, 0)); L = 7
    def cap(dx, dy, c):
        m = Image.new('L', im.size, 0); ImageDraw.Draw(m).rounded_rectangle([(L+3+dx)*s, (3+dy)*s, (w-L-7+dx)*s, (h-9+dy)*s], 9*s, fill=255)
        k = math.tan(math.radians(7)); m = m.transform(im.size, Image.AFFINE, (1, k, -k*h*s/2, 0, 1, 0), Image.BICUBIC)
        im.paste(c, mask=m)
    cap(3, 5, (*COAL, 255)); cap(0, 0, (*CREAM, 255)); im.resize((w, h), Image.LANCZOS).save(OUT/f'{name}.png')

# ---------------------------------------------------------------- lit props
rng = np.random.default_rng(7)
blur = lambda a, s: cv2.GaussianBlur(a, (0, 0), s)
def noise(h, w, s): n = blur(rng.standard_normal((h, w)).astype(np.float32), s); return n/(np.abs(n).max()+1e-6)
def rbox(h, w, x0, y0, x1, y1, r):
    """Signed distance to a rounded box, negative inside."""
    y, x = np.mgrid[0:h, 0:w].astype(np.float32); cx, cy = (x0+x1)/2, (y0+y1)/2
    dx, dy = np.abs(x-cx)-(x1-x0)/2+r, np.abs(y-cy)-(y1-y0)/2+r
    return np.hypot(np.maximum(dx, 0), np.maximum(dy, 0))+np.minimum(np.maximum(dx, dy), 0)-r
step = lambda d, s=1.2: np.clip(.5-d/s, 0, 1)
def light(height, albedo, alpha, gloss=.15, power=18, deep=1.0, warm=(1.06, 1.0, .9)):
    gx, gy = cv2.Sobel(height, cv2.CV_32F, 1, 0, scale=.125), cv2.Sobel(height, cv2.CV_32F, 0, 1, scale=.125)
    n = np.dstack([-gx, -gy, np.ones_like(gx)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
    key = np.array([-.45, -.68, .58]); key /= np.linalg.norm(key); fill = np.array([.6, .3, .74]); fill /= np.linalg.norm(fill)
    kd, fd = np.clip(n@key, 0, 1), np.clip(n@fill, 0, 1); half = key+np.array([0, 0, 1]); half /= np.linalg.norm(half)
    ao = np.clip(1+(height-blur(height, 22))*.028*deep, .35, 1.12)
    c = albedo*((.24+.95*kd[..., None]*np.array(warm)+.22*fd[..., None]*np.array([.75, .95, 1.1]))*ao[..., None])
    c += gloss*(np.clip(n@half, 0, 1)**power)[..., None]*255
    return np.dstack([np.clip(c, 0, 255), np.clip(alpha, 0, 1)*255]).astype(np.uint8)
def drop(rgba, dx=8, dy=14, s=13, a=.62):
    """Bake a soft contact shadow under the prop."""
    A = rgba[..., 3].astype(np.float32)/255; sh = blur(np.roll(A, (dy, dx), (0, 1)), s)*a
    out = A+sh*(1-A); rgb = rgba[..., :3]*(A/np.maximum(out, 1e-4))[..., None]
    return np.dstack([rgb, out*255]).clip(0, 255).astype(np.uint8)
save = lambda a, n: Image.fromarray(a).save(OUT/f'{n}.png')
def weave(h, w, p=5): y, x = np.mgrid[0:h, 0:w]; return (np.sin(x*2*np.pi/p)*np.sin(y*2*np.pi/p)).astype(np.float32)
def flat(h, w, c): return np.ones((h, w, 3), np.float32)*np.array(c, np.float32)
def stitch(d, along, w=2.0, dash=15, gap=8): return step(np.abs(d)-w, 1.4)*((along % (dash+gap)) < dash)

def duffel(name, rows):
    """Open duffel seen from above. Origin sits 32 units outside the grid on every side, 60 above it."""
    cell = 154; gw, gh = 4*cell, rows*cell; ox, oy = 64, 120
    W, H = gw+2*ox-6, gh+oy+84; y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    wob = noise(H, W, 60)*9
    outer = rbox(H, W, 16, 52, W-18, H-26, 74)+wob; inner = rbox(H, W, ox-13, oy-13, ox+gw+7, oy+gh+7, 26)
    alpha = step(outer, 2); h = np.clip(-outer, 0, 34)/34; h = np.sqrt(np.clip(1-(1-h)**2, 0, 1))*30
    rim = np.clip(-outer, 0, None); h += noise(H, W, 24)*5*step(-inner, 30)+noise(H, W, 9)*1.6
    # Rolled mouth, zipper tape, then the drop into the lining.
    h += 9*np.exp(-((inner-17)/9)**2); wall = np.clip(-inner/16, 0, 1); h = h*(1-wall)+(-30+noise(H, W, 40)*4)*wall
    col = flat(H, W, (52, 56, 58)); col += (noise(H, W, 30)*7)[..., None]
    lin = step(inner+10, 14); col = col*(1-lin[..., None])+flat(H, W, (31, 62, 64))*lin[..., None]
    h += weave(H, W, 6)*.35*(1-lin)+weave(H, W, 8)*.22*lin
    teeth = step(np.abs(inner-3)-4.4, 1.5)*(((np.where(np.abs(x-W/2)/gw > np.abs(y-(oy+gh/2))/gh, y, x)) % 11) < 6)
    h += teeth*4; col = col*(1-teeth[..., None])+flat(H, W, (196, 160, 92))*teeth[..., None]
    st = stitch(inner-31, x+y); h -= st*1.6; col = col*(1-.75*st[..., None])+flat(H, W, (190, 176, 140))*.75*st[..., None]
    # Cells are sewn into the lining.
    for i in range(1, 4): q = stitch(x-(ox+i*cell-3), y, 1.2, 11, 9)*lin; col = col*(1-.5*q[..., None])+flat(H, W, (134, 178, 172))*.5*q[..., None]; h -= q
    for i in range(1, rows): q = stitch(y-(oy+i*cell-3), x, 1.2, 11, 9)*lin; col = col*(1-.5*q[..., None])+flat(H, W, (134, 178, 172))*.5*q[..., None]; h -= q
    # Two webbing straps run over the rim, and a grab handle at the head.
    for sx in (.24, .76):
        c = ox+gw*sx; m = step(np.abs(x-c)-17, 2)*step(-(inner-12), 3)*alpha; h = h*(1-m)+(h+6+weave(H, W, 7)*.8)*m
        col = col*(1-m[..., None])+flat(H, W, (92, 86, 66))*m[..., None]
    img = light(h, col, alpha, .10, 22, 1.25)
    hd = np.zeros((H, W), np.float32); cv2.ellipse(hd, (W//2, 56), (112, 38), 0, 180, 360, 1, 21, cv2.LINE_AA); hh = blur(hd, 3)*13
    handle = light(hh+weave(H, W, 6)*.5, flat(H, W, (92, 86, 66)), hd, .1)
    base = Image.fromarray(img); base.alpha_composite(Image.fromarray(handle)); save(drop(np.asarray(base)), name)

def case():
    """Aluminium transit case with cut foam, like the one in the van. Origin 28 units outside a 4 x 4 grid."""
    cell = 154; g = 4*cell; o = 56; W = H = g+2*o-6; y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    outer = rbox(H, W, 12, 12, W-16, H-20, 20); inner = rbox(H, W, o-10, o-10, o+g+4, o+g+4, 12); alpha = step(outer, 2)
    h = np.clip(-outer, 0, 9)*1.7; h += 5*np.exp(-((inner-13)/4)**2)
    brush = cv2.blur(rng.standard_normal((H, W)).astype(np.float32), (91, 1))*7; h += brush*.28
    wall = np.clip(-inner/8, 0, 1); h = h*(1-wall)+(-38)*wall
    col = flat(H, W, (150, 156, 158))+brush[..., None]*7+(noise(H, W, 26)*13)[..., None]
    foam = step(inner+6, 8); pores = noise(H, W, .8); h += pores*.8*foam; col = col*(1-foam[..., None])+flat(H, W, (43, 49, 52))*foam[..., None]
    for i in range(1, 4):
        for d in (x-(o+i*cell-3), y-(o+i*cell-3)): h -= 5*np.exp(-(d/2.6)**2)*foam
    for cx, cy in ((44, 44), (W-48, 44), (44, H-52), (W-48, H-52)):     # corner plates and rivets
        m = step(rbox(H, W, cx-32, cy-32, cx+32, cy+32, 14), 2)*step(-(inner-7), 2)*alpha; h += 5*m; col = col*(1-.35*m[..., None])+flat(H, W, (186, 190, 190))*.35*m[..., None]
        h += 7*np.exp(-((x-cx+(10 if cx < W/2 else -10))**2+(y-cy+(10 if cy < H/2 else -10))**2)/30)*m
    for lx in (W*.28, W*.72):                                           # latches on the near edge
        m = step(rbox(H, W, lx-34, H-52, lx+34, H-14, 7), 2); h = h*(1-m)+(h+11)*m; col = col*(1-m[..., None])+flat(H, W, (96, 100, 102))*m[..., None]; alpha = np.maximum(alpha, m)
    save(drop(light(h, col, alpha, .42, 26, 1.1)), 'Case')

def mat():
    """Canvas kit roll, 318 x 540 units, for whatever you are wearing and carrying."""
    W, H = 668, 1100; y, x = np.mgrid[0:H, 0:W].astype(np.float32); wob = noise(H, W, 48)*11+noise(H, W, 14)*2.4
    d = rbox(H, W, 24, 22, W-28, H-32, 20)+wob; alpha = step(d, 2); h = np.clip(-d, 0, 12)*.9+noise(H, W, 38)*17+noise(H, W, 15)*3+weave(H, W, 6)*.5
    col = flat(H, W, (104, 94, 68))+(noise(H, W, 44)*12)[..., None]+(noise(H, W, 2)*8)[..., None]
    b = step(np.abs(d+15)-11, 2); h += 3.5*b; col = col*(1-b[..., None])+flat(H, W, (70, 66, 50))*b[..., None]
    s = stitch(d+15, x+y, 1.3, 10, 7); col = col*(1-.6*s[..., None])+flat(H, W, (178, 166, 124))*.6*s[..., None]
    for yy in (268, 520, 780):                                          # webbing the kit is tucked under
        m = step(np.abs(y-yy+noise(H, W, 60)*5)-11, 2)*step(d+22, 3); h += 5*m; col = col*(1-m[..., None])+flat(H, W, (76, 70, 50))*m[..., None]
    save(drop(light(h, col, alpha, .04, 12, .9)), 'Mat')

def bundle():
    W = H = 150; y, x = np.mgrid[0:H, 0:W].astype(np.float32); d = rbox(H, W, 24, 26, 126, 122, 9)+noise(H, W, 10)*2.5
    h = np.sqrt(np.clip(np.clip(-d, 0, 18)/18, 0, 1))*17+np.abs(noise(H, W, 7))*7; col = flat(H, W, (158, 118, 74))+(noise(H, W, 5)*14)[..., None]
    for q in (x-76-noise(H, W, 20)*2, y-72-noise(H, W, 20)*2):
        m = step(np.abs(q)-2.4, 1.4); h += 6*m; col = col*(1-m[..., None])+flat(H, W, (222, 204, 164))*m[..., None]
    save(drop(light(h, col, step(d, 1.6), .05, 12, 1.0), 4, 7, 6), 'Bundle')

def receipt(name, w, h):
    """Till roll, torn off along the bottom."""
    W, H = w*2+60, h*2+70; y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    zig = np.abs(((x+3) % 22)-11)*.95; d = np.maximum(np.maximum(26-x+noise(H, W, 90)*3, x-(W-34)+noise(H, W, 90)*3), np.maximum(20+zig*.6-y, y-(H-44-zig)))
    ht = np.sin(y/H*math.pi*2.2+.4)*13+noise(H, W, 60)*9+noise(H, W, 1.1)*.35; col = flat(H, W, (238, 234, 222))+(noise(H, W, 50)*5)[..., None]
    for f in (.34, .68): ht += 5*np.exp(-((y-H*f)/15)**2)
    rgba = light(ht, col, step(d, 1.6), .02, 10, .35, (1.0, 1.0, .97)); rgba[..., :3] = np.clip(rgba[..., :3]*1.02+6, 0, 250); save(drop(rgba, 10, 18, 15, .6), name)

def stamp():
    f = ImageFont.truetype(str(OUT.parent/'Fonts/RiftHeadline.ttf'), 116); im = Image.new('L', (560, 190), 0); d = ImageDraw.Draw(im)
    d.rounded_rectangle([10, 10, 549, 179], 20, outline=255, width=10); d.text((280, 92), 'NO ALARM', font=f, fill=255, anchor='mm')
    a = np.asarray(im).astype(np.float32)/255; n = noise(190, 560, 1.6)+noise(190, 560, 12)*.9; a *= np.clip(1.1-np.clip(n-.42, 0, 1)*3.2, .12, 1)
    save(np.dstack([np.full((190, 560, 3), 255, np.uint8), (a*235).astype(np.uint8)]), 'Stamp')

def glow():
    n = 256; y, x = np.mgrid[0:n, 0:n].astype(np.float32); d = rbox(n, n, 40, 40, n-40, n-40, 34); a = np.clip(1-(d+26)/62, 0, 1); a = a*a*(3-2*a)
    save(np.dstack([np.full((n, n, 3), 255, np.uint8), (a*255).astype(np.uint8)]), 'Glow')

if __name__ == '__main__':
    logo(); poly((1160, 128), [RIP, RIP_STRAND]).save(OUT/'Rip.png'); poly((1500, 170), [OPEN, *OPEN_STRAND]).save(OUT/'RiftOpen.png'); poly((1500, 170), [OPEN]).save(OUT/'RiftInside.png'); edge(); key('Key', 62); key('KeyWide', 170)
    duffel('Duffel3', 3); duffel('Duffel4', 4); case(); mat(); bundle(); receipt('ReceiptLong', 400, 500); receipt('ReceiptShort', 400, 290); stamp(); glow()
