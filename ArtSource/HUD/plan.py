"""Draw the Night Shift map and its three marker routes from the level's own blocks.

Run from anywhere after a layout change:  python ArtSource/HUD/plan.py
Room names, route notes and the paper itself are baked in. Needs Pillow, numpy and opencv-python. World units are centimetres, +X east, +Y south.
"""
import heapq, re, random
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
import props

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT/'Plugins/PointBlankRange/Source/PointBlankRange/DockFruitCo.inl'
OUT = ROOT/'Plugins/PointBlankRange/Resources/Dock04/HUD'
X0, Y0, SPAN_X, SPAN_Y = -5250, -2250, 8050, 5000
W, H, SS = 1380, 857, 2
K = W/SPAN_X
MX, MY, PW, PH = 50, 46, 1480, 1000      # print margins and the whole sheet
FONTS = OUT.parent/'Fonts'
face = lambda n, s: ImageFont.truetype(str(n), s)

def blocks():
    name = ''
    for line in SRC.read_text(encoding='utf-8-sig').splitlines():
        m = re.match(r'\s*// (.*)', line)
        if m: name = m.group(1)
        m = re.match(r'\s*\{([^}]*)\}', line)
        if m:
            p = [v.strip() for v in m.group(1).split(',')]
            yield (name, *[float(v.rstrip('f')) for v in p[:6]])

B = list(blocks())
px = lambda x, y, s=1: ((x-X0)*K*s, (y-Y0)*K*s)

def sheet():
    im = Image.new('RGB', (W*SS, H*SS), (214, 212, 199)); d = ImageDraw.Draw(im)
    for i in range(0, 8100, 500):                       # five metre survey grid
        d.line([px(X0+i, Y0, SS), px(X0+i, Y0+SPAN_Y, SS)], fill=(200, 200, 189), width=SS)
        d.line([px(X0, Y0+i, SS), px(X0+SPAN_X, Y0+i, SS)], fill=(200, 200, 189), width=SS)
    for n, x, y, z, w, dd, h in sorted(B, key=lambda b: b[3]+b[6]/2):
        top, bot = z+h/2, z-h/2
        if bot > 200 or top < -90: continue
        if n.startswith('Floor'): c = (231, 230, 220)
        elif n.startswith('Wall') and h > 150: c = (30, 48, 52)
        elif n.startswith('Neighbour'): c = (176, 181, 172)
        elif n.startswith('YardWall'): c = (84, 102, 104)
        elif h > 100: c = (178, 186, 179)
        else: c = (205, 207, 198)
        a = px(x-w/2, y-dd/2, SS); b = px(x+w/2, y+dd/2, SS)
        d.rectangle([*a, *b], fill=c)
    # The van, backed into the blind lane.
    a = px(-3040, 2262, SS); b = px(-2560, 2478, SS)
    d.rectangle([*a, *b], fill=(250, 250, 245), outline=(30, 48, 52), width=2*SS)
    # Folds, then a little paper tooth.
    shade = Image.new('L', im.size, 0); s = ImageDraw.Draw(shade)
    for f in (1/3, 2/3): s.line([(im.width*f, 0), (im.width*f, im.height)], fill=70, width=3*SS)
    s.line([(0, im.height/2), (im.width, im.height/2)], fill=70, width=3*SS)
    im.paste((150, 150, 138), mask=shade.filter(ImageFilter.GaussianBlur(3*SS)))
    im = im.resize((W, H), Image.LANCZOS); d = ImageDraw.Draw(im); f = face(FONTS/'BarlowCondensed-Bold.ttf', 36)
    for x, y, name in ROOMS:
        q = px(x, y); w = d.textlength(name, font=f)
        d.rounded_rectangle([q[0]-w/2-7, q[1]-20, q[0]+w/2+7, q[1]+20], 6, fill=(231, 230, 220)); d.text(q, name, font=f, fill=(24, 42, 46), anchor='mm')
    page = Image.new('RGB', (PW, PH), (214, 212, 199)); page.paste(im, (MX, MY)); d = ImageDraw.Draw(page)
    ring = Image.new('L', (PW, PH), 0); q = ImageDraw.Draw(ring)       # somebody put a mug down on it
    q.ellipse([60, 640, 262, 842], outline=95, width=9); q.arc([66, 646, 256, 836], 200, 330, fill=150, width=6)
    page.paste((120, 82, 48), mask=ring.filter(ImageFilter.GaussianBlur(1.6)))
    # Real folds, a torn edge and a contact shadow.
    y, x = np.mgrid[0:PH+40, 0:PW+40].astype(np.float32); n = props.noise
    e = np.minimum(np.minimum(x-16, PW+6-x), np.minimum(y-14, PH+2-y))+n(PH+40, PW+40, 5)*5+n(PH+40, PW+40, 40)*7
    ht = n(PH+40, PW+40, 80)*16+n(PH+40, PW+40, 1.2)*.4
    for i, c in enumerate((PW/3+10, PW*2/3+10)): ht += (7 if i else -7)*np.exp(-np.abs(x-c)/11)+np.abs(x-c)*.012
    ht += 7*np.exp(-np.abs(y-PH*.5)/11)
    col = np.full((PH+40, PW+40, 3), 214, np.float32); col[10:10+PH, 10:10+PW] = np.asarray(page)
    out = Image.fromarray(props.drop(props.light(ht, col, np.clip(e, 0, 1), .02, 10, .3, (1, 1, .97)), 12, 20, 14, .6))
    for cx, cy, r in ((120, 24, -7), (PW-110, 26, 6)):                  # masking tape
        t = Image.new('RGBA', (190, 54), (226, 196, 112, 205)); td = ImageDraw.Draw(t)
        for i in range(0, 54, 6): td.polygon([(0, i), (5, i+3), (0, i+6)], fill=(0, 0, 0, 0)); td.polygon([(190, i), (185, i+3), (190, i+6)], fill=(0, 0, 0, 0))
        t = t.rotate(r, expand=True, resample=Image.BICUBIC); out.alpha_composite(t, (int(cx-t.width/2)+10, max(0, int(cy-t.height/2))))
    out.save(OUT/'Plan.png')

ROOMS = [(-2795, 2370, 'Van'), (-3300, 930, 'Staff'), (-3220, -330, 'Loading'), (-3390, -1480, 'Reefer'), (-2230, 1370, 'Lockers'), (-1210, 1390, 'Canteen'),
    (780, 1660, 'Dispatch'), (-60, 400, 'Packing'), (-900, -940, 'Rack hall'), (1800, -1290, 'Cold store'), (2280, 950, 'Bonded'), (2180, 40, 'Payroll')]

CELL = 40
NX, NY = SPAN_X//CELL, SPAN_Y//CELL
def solid_grid():
    g = [[0]*NX for _ in range(NY)]
    for n, x, y, z, w, dd, h in B:
        yard = x < -2700
        lo, hi = (-100, 60) if yard else (30, 170)
        if n.startswith('Floor') or 'Ramp' in n or 'Steps' in n or 'Landing' in n or 'Turnstile' in n: continue
        if z-h/2 > hi or z+h/2 < lo: continue
        r = 45
        for j in range(max(0, int((y-dd/2-r-Y0)//CELL)), min(NY, int((y+dd/2+r-Y0)//CELL)+1)):
            for i in range(max(0, int((x-w/2-r-X0)//CELL)), min(NX, int((x+w/2+r-X0)//CELL)+1)):
                cx, cy = X0+(i+.5)*CELL, Y0+(j+.5)*CELL
                if abs(cx-x) < w/2+r and abs(cy-y) < dd/2+r: g[j][i] = 1
    return g

def path(g, a, b):
    c = lambda p: (int((p[0]-X0)//CELL), int((p[1]-Y0)//CELL))
    s, e = c(a), c(b); q = [(0, s)]; best = {s: 0}; prev = {}
    while q:
        _, u = heapq.heappop(q)
        if u == e: break
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                v = (u[0]+dx, u[1]+dy)
                if not (dx or dy) or not (0 <= v[0] < NX and 0 <= v[1] < NY): continue
                hit = g[v[1]][v[0]] and v != e
                cost = best[u]+(dx*dx+dy*dy)**.5*(60 if hit else 1)
                if cost < best.get(v, 1e9):
                    best[v] = cost; prev[v] = u
                    heapq.heappush(q, (cost+((v[0]-e[0])**2+(v[1]-e[1])**2)**.5, v))
    out = [e]
    while out[-1] != s: out.append(prev[out[-1]])
    blocked = sum(g[j][i] for i, j in out[1:-1])
    pts = [(X0+(i+.5)*CELL, Y0+(j+.5)*CELL) for i, j in reversed(out)]
    return pts, blocked

def smooth(p, n=3):
    for _ in range(n):
        p = [p[0]]+[tuple(.25*p[i-1][k]+.5*p[i][k]+.25*p[i+1][k] for k in (0, 1)) for i in range(1, len(p)-1)]+[p[-1]]
    return p

def marker(name, runs, stops):
    """runs = [(points, dashed)]. Drawn like a felt pen over the print."""
    im = Image.new('RGBA', (W*SS, H*SS), (205, 38, 26, 0)); d = ImageDraw.Draw(im); ink = (205, 38, 26, 235)
    r = 3.3*SS
    for pts, dashed in runs:
        p = [px(*q, SS) for q in smooth(pts)]
        run = 0
        for a, b in zip(p, p[1:]):
            L = ((a[0]-b[0])**2+(a[1]-b[1])**2)**.5; steps = max(1, int(L/SS))
            for i in range(steps):
                run += L/steps
                if dashed and run % (20*SS) > 12*SS: continue
                t = i/steps; x, y = a[0]+(b[0]-a[0])*t, a[1]+(b[1]-a[1])*t
                d.ellipse([x-r, y-r, x+r, y+r], fill=ink)
    # Circle the score, twice round, the way you would by hand.
    cx, cy = px(2470, -330, SS)
    for q, (rx, ry) in enumerate([(62, 46), (57, 50)]):
        d.arc([cx-rx*SS+q*4, cy-ry*SS, cx+rx*SS, cy+ry*SS+q*3], 20+q*30, 372+q*20, fill=ink, width=int(4.4*SS))
    im = im.resize((W, H), Image.LANCZOS)
    page = Image.new('RGBA', (PW+40, PH+40), (205, 38, 26, 0)); page.paste(im, (MX+10, MY+10)); d = ImageDraw.Draw(page)
    hand = props.HERE/'Fonts/CaveatBrush-Regular.ttf'; big, note = face(hand, 58), face(hand, 47)
    for i, (sx, sy, dx, dy, text) in enumerate(stops):
        q = px(sx, sy); q = (q[0]+MX+10+dx, q[1]+MY+10+dy)
        d.text(q, str(i+1), font=big, fill=(205, 38, 26, 255), anchor='mm', stroke_width=9, stroke_fill=(228, 227, 216, 235)); d.text(q, str(i+1), font=big, fill=(205, 38, 26, 255), anchor='mm', stroke_width=1, stroke_fill=(205, 38, 26, 255))
        y = PH-168+i*51; d.text((MX+620, y), f'{i+1}  {text}', font=note, fill=(205, 38, 26, 255))
    page.save(OUT/f'Route{name}.png')

if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    sheet(); g = solid_grid()
    van, pay = (-3140, 2370), (2400, -360)
    def leg(*stops):
        out = []; bad = 0
        for a, b in zip(stops, stops[1:]):
            p, n = path(g, a, b); out += p if not out else p[1:]; bad += n
        print('  through solids:', bad); return out
    print('Staff');   marker('Staff', [(leg(van, (-4700, 1700), (-2640, 850), (-1800, 980), pay), False)],
        [(-4620, 1660, 34, -26, 'Ring the intercom. Staff clear out for 3 min'), (-1730, 960, 34, 12, 'Cut the panel. Beams, camera, shutters dead'), (2510, -390, -96, -34, 'Pick the safe, pack it, walk out')])
    print('Loading'); marker('Loading', [(leg(van, (-4700, 1500), (-4000, -200), (-2640, -200), (1980, -620), (1980, -440), pay), False)],
        [(-2740, -200, 34, -34, 'Beams trip the alarm. 12 sec to lockdown'), (1990, -500, -34, -30, 'Get through before this one drops'), (2510, -390, 62, 52, 'Drill 22 sec. Hold the room')])
    print('Reefer')
    ground = leg(van, (-4700, 1500), (-4420, -500), (-3770, -940))
    inside = leg((-2620, -1250), (560, -1250), (720, -1900))
    marker('Reefer', [(ground, False), ([(-3770, -940), (-3770, -1170), (-3690, -1250), (-3300, -1250), (-2620, -1250)], False), (inside, False),
                      ([(720, -1900), (810, -1165), (1150, -1000), (2010, 160)], True), (leg((2010, 210), (2080, 20), pay), False)],
        [(-3775, -1040, 0, 40, 'Side steps, through the trailer'), (750, -1800, -44, 0, 'North stair up to the roof'), (2010, 210, -34, 14, 'Drop the hatch. No way back up')])
