"""Paint the flat HUD parts: pegboard, shutter hazard strip, floor-line stripe and white icons.

python ArtSource/HUD/parts.py    Needs Pillow. All shapes are drawn here; nothing is traced or imported.
"""
import random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
OUT = Path(__file__).resolve().parents[2]/'Plugins/PointBlankRange/Resources/Dock04/HUD'
OUT.mkdir(parents=True, exist_ok=True)
random.seed(4)

def pegboard(name, w, h, pitch=34, r=3.2, s=2):
    im = Image.new('RGBA', (w*s, h*s), (23, 58, 60, 255)); d = ImageDraw.Draw(im)
    for y in range(pitch//2, h, pitch):
        for x in range(pitch//2, w, pitch):
            d.ellipse([(x-r)*s, (y-r+1)*s, (x+r)*s, (y+r+1)*s], fill=(44, 84, 85))
            d.ellipse([(x-r)*s, (y-r)*s, (x+r)*s, (y+r)*s], fill=(10, 30, 32))
    im.resize((w, h), Image.LANCZOS).save(OUT/name)

def worn(im, amount, seed):
    """Chip small flecks out of the alpha, heavier along the edges."""
    rnd = random.Random(seed); w, h = im.size; a = im.getchannel('A'); d = ImageDraw.Draw(a)
    for _ in range(int(w*h*amount/900)):
        x = rnd.randrange(w); y = rnd.choice([rnd.randrange(h), int(h*rnd.random()**4), h-1-int(h*rnd.random()**4)])
        q = rnd.random()*3.2+.5; d.ellipse([x-q*2, y-q*.6, x+q*2, y+q*.6], fill=rnd.randrange(30, 170))
    im.putalpha(a); return im

def stripe(name, w, h):
    s = 2; im = Image.new('RGBA', (w*s, h*s), (255, 255, 255, 0)); d = ImageDraw.Draw(im); rnd = random.Random(9)
    top = [(x, rnd.uniform(0, 1.6)*s) for x in range(0, w*s+1, 9*s)]; bot = [(x, (h-rnd.uniform(0, 1.6))*s) for x in range(w*s, -1, -9*s)]
    d.polygon(top+bot, fill=(255, 255, 255, 255)); worn(im, .35, 2).resize((w, h), Image.LANCZOS).save(OUT/name)

def hazard(name='Hazard.png', w=1040, h=36, pitch=52):
    s = 2; im = Image.new('RGBA', (w*s, h*s), (24, 26, 27, 255)); d = ImageDraw.Draw(im); p = pitch*s
    for x in range(-h*s-p, w*s+p, p): d.polygon([(x, h*s), (x+p/2, h*s), (x+p/2+h*s, 0), (x+h*s, 0)], fill=(240, 166, 43, 255))
    f = Image.new('L', im.size, 0); q = ImageDraw.Draw(f); rnd = random.Random(5)
    for _ in range(420):
        x, y, r = rnd.randrange(w*s), rnd.randrange(h*s), rnd.random()*3+.6; q.ellipse([x-r*2, y-r*.7, x+r*2, y+r*.7], fill=rnd.randrange(60, 170))
    im.paste((58, 60, 58, 255), mask=f); im.resize((w, h), Image.LANCZOS).save(OUT/name)

S = 4  # icons live on a 48 grid
def icon(name, draw):
    im = Image.new('RGBA', (96*S, 96*S), (255, 255, 255, 0)); k = 2*S; d = ImageDraw.Draw(im)
    on, off = (255, 255, 255, 255), (255, 255, 255, 0)
    P = lambda pts, f=on: d.polygon([(x*k, y*k) for x, y in pts], fill=f)
    R = lambda a, b, c, e, f=on, r=0: d.rounded_rectangle([a*k, b*k, c*k, e*k], r*k, fill=f)
    C = lambda x, y, r, f=on: d.ellipse([(x-r)*k, (y-r)*k, (x+r)*k, (y+r)*k], fill=f)
    L = lambda pts, w, f=on: d.line([(x*k, y*k) for x, y in pts], fill=f, width=int(w*k), joint='curve')
    draw(P, R, C, L, off); im.resize((96, 96), Image.LANCZOS).save(OUT/f'Icon{name}.png')

def van(P, R, C, L, o): P([(3,12),(31,12),(41,22),(45,25),(45,35),(3,35)]); P([(32,16),(38,23),(32,23)], o); C(12,36,6.5,o); C(36,36,6.5,o); C(12,36,4.6); C(36,36,4.6)
def bag(P, R, C, L, o): R(5,17,43,39,r=4); L([(16,18),(16,11),(32,11),(32,18)],3.2); R(14,17,17,39,o); R(31,17,34,39,o)
def vest(P, R, C, L, o): P([(12,6),(18,6),(20,13),(28,13),(30,6),(36,6),(38,17),(41,21),(41,42),(7,42),(7,21),(10,17)]); R(12,25,22,28,o); R(26,25,36,28,o); R(12,33,22,36,o); R(26,33,36,36,o)
def cross(P, R, C, L, o): R(5,11,43,40,r=4); R(17,6,31,12,r=2); R(20.5,8.5,27.5,12,o); R(21,17,27,35,o); R(15,23,33,29,o)
def syringe(P, R, C, L, o): L([(6,42),(15,33)],2.6); L([(14,34),(31,17)],10); L([(31,17),(38,10)],3.4); L([(33,5),(43,15)],4); L([(20,28),(24,32)],2,o); L([(25,23),(29,27)],2,o)
def pick(P, R, C, L, o): L([(5,40),(30,15),(36,14),(40,8)],4.2); L([(8,43),(38,43),(38,37)],4)
def ammo(P, R, C, L, o):
    for x in (9,21,33): R(x,18,x+8,41); P([(x,17),(x+1.4,10),(x+4,6),(x+6.6,10),(x+8,17)]); R(x,34,x+8,35.8,o)
def eye(P, R, C, L, o): P([(3,24),(12,15),(24,11),(36,15),(45,24),(36,33),(24,37),(12,33)]); C(24,24,9,o); C(24,24,5)
def eyeoff(P, R, C, L, o): eye(P,R,C,L,o); L([(8,42),(42,6)],7,o); L([(6,42),(40,6)],3.4)
def down(P, R, C, L, o): C(9,31,5); L([(15,33),(29,33),(43,35)],7); L([(21,31),(27,22),(33,23)],4.2)
def skull(P, R, C, L, o): C(24,20,15); R(15,28,33,41,r=2); C(18,21,4,o); C(30,21,4,o); P([(24,26),(27,31),(21,31)],o); R(20,36,21.6,42,o); R(26.4,36,28,42,o)
def drill(P, R, C, L, o): R(5,11,29,24,r=3); P([(11,24),(21,24),(18,41),(8,41)]); R(29,14,35,21); P([(35,16),(46,17.5),(35,19)])
def case(P, R, C, L, o): R(4,15,44,40,r=3); L([(17,15),(17,9),(31,9),(31,15)],3); R(4,25,44,27,o); R(21,23,27,30)

if __name__ == '__main__':
    pegboard('Pegboard.png', 1336, 830); stripe('Stripe.png', 950, 92); hazard(); hazard('HazardThin.png', 2272, 20, 40)
    for n, f in dict(Van=van, Bag=bag, Vest=vest, Trauma=cross, Injector=syringe, Pick=pick, Ammo=ammo, Seen=eye, Hidden=eyeoff, Down=down, Dead=skull, Drill=drill, Payroll=case).items(): icon(n, f)
