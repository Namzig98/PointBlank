"""Original periodic material signals for the Rift Heist slice.

Run with the workstation's regular Python. The editor import reads only the
generated maps under Saved. All dimensions in this authoring step are texels.
R = surface value (midgray is neutral), G = roughness offset, B = local wear.
No photographs or licensed texture packs required.
"""
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates

folder = Path(__file__).resolve().parents[2] / 'Saved' / 'Art' / 'Surfaces'
folder.mkdir(parents=True, exist_ok=True)


def field(name, size, seed):
    rng = np.random.default_rng(seed)
    y, x = np.indices((size, size), dtype=np.float32)
    def unit(v):
        return (v - v.mean()) / max(v.std(), 1.e-6)
    def clip(v):
        return np.clip(v, 0., 1.)
    def blur(v, s):
        return gaussian_filter(v, s, mode='wrap')
    def noise(s):
        return unit(blur(rng.standard_normal(x.shape, dtype=np.float32), s))
    def marks(count, min_len, max_len, width, vertical=1., bias=0.):
        # Scatter thin tapered, worn grooves. Wrap on both axes.
        img = np.zeros_like(x)
        for _ in range(count):
            angle = rng.uniform(-vertical, vertical) + bias
            t = np.arange(0, rng.uniform(min_len, max_len), .55)
            sy, sx = rng.uniform(0, size, 2)
            cy = (sy+t*np.sin(angle)).astype(int) % size
            cx = (sx+t*np.cos(angle)).astype(int) % size
            img[cy, cx] += rng.uniform(.4,1.) * np.sin(np.linspace(0,np.pi,len(t)))
        return clip(blur(img,width)*2.5)
    # Frequency bands share phase across normal, value and specular response.
    coarse, mid, grit, fine = (noise(s) for s in [size/9, size/29, 2.4, .36])
    if name == 'Mineral':
        pits = clip((noise(.75) + .46*grit - 1.96)*1.5)
        tracks = marks(410,4,105,.72,1.6)
        drag = noise((1.5,35))
        height = .67*grit+.42*fine+mid+.21*drag-3.4*pits-1.3*tracks
        stain = clip(.34*mid+.22*coarse-.05)
        value = .49+.10*mid+.08*grit+.065*fine+.10*coarse-.45*pits-.31*tracks
        rough = .53+.06*grit+.05*fine-.36*stain+.12*pits+.11*tracks
        wear, gain = pits, .21
    elif name == 'Enamel':
        scratch = marks(200,3,61,.54,1.45)
        scuff = marks(440,6,88,.6,.19)
        chip = clip((.64*grit+.29*mid+.21*fine-1.21)*3)
        wear = clip(.83*scratch+.56*scuff+chip)
        height = .35*fine+.34*grit-3.2*wear
        value = .52+.067*mid+.06*coarse+.051*fine-.23*chip+.18*scratch
        rough = .50+.11*coarse+.07*mid+.054*grit+.045*fine+.15*chip-.21*scuff
        gain = .13
    elif name == 'Timber':
        bend = mid*3.+coarse*6.+grit*.26
        grain = noise((1.2,42))
        knots = np.zeros_like(x)
        for _ in range(5):
            ax, ay = rng.random(2)*size
            dx, dy = ((v-a+size*.5)%size-size*.5 for v,a in [(x,ax),(y,ay)])
            d = np.sqrt((dx*.42)**2+dy**2)
            bend -= 18*np.sign(dy)*np.exp(-d/14.)*clip(abs(dy)*.15)
            knots += np.exp(-d/8.)
        rings = map_coordinates(grain, [y+bend, x], order=1, mode='grid-wrap')
        lines = noise((.47,16))
        wear = clip(-1.5-rings)
        height = .45*fine+.8*lines+rings-2.*knots
        value = .51+.12*rings+.044*mid+.059*lines+.072*coarse-.64*knots-.26*wear
        rough = .53+.08*grit+.071*lines-.07*rings
        gain = .17
    elif name == 'Alloy':
        scratch = marks(160,4,84,.46,1.5)
        machining = noise((.32,23))
        height = .16*fine+.21*machining-1.6*scratch
        value = .51+.045*mid+.035*machining+.029*fine+.28*scratch
        rough = .50+.049*grit+.048*machining+.071*mid+.074*coarse-.18*scratch
        wear, gain = scratch, .095
    elif name == 'Weave':
        # A small diagonal twill, with slight fibre-height irregularity.
        warp = np.sin((x+y+mid*.18)*2*np.pi/8)
        weft = np.sin((x-y+mid*.09)*2*np.pi/8)
        strands = warp*np.cos(y*np.pi/8)+weft*np.sin(y*np.pi/8)
        height = strands+.30*fine+.18*grit
        value = .51+.078*strands+.048*fine+.043*mid
        rough = .49+.069*strands+.07*mid+.041*grit
        wear, gain = 0.*x, .18
    elif name == 'Skin':
        # Fine pores only. Material follows the existing UVs and color bake.
        pits = clip((noise(.67)-1.4)*1.5)
        height = .44*grit+.29*fine-1.1*pits
        value = .5+.018*mid-.08*pits
        rough = .5+.048*mid+.044*grit+.08*pits
        wear, gain = pits, .081
    else:
        raise ValueError(name)
    def slope(axis):
        return gain*(np.roll(height,1,axis)-np.roll(height,-1,axis))*.5
    normal = np.dstack([slope(1),slope(0),np.ones_like(height)])
    normal /= np.linalg.norm(normal,axis=2,keepdims=True)
    masks = np.dstack([value,rough,wear])
    for suffix, data in [('N',normal*.5+.5),('Masks',masks)]:
        assert np.isfinite(data).all()
        path = folder/('T_PB_'+name+'_'+suffix+'.png')
        Image.fromarray(np.round(255*clip(data)).astype('uint8')).save(path)
    print(name, size, 'normal RMS', round(float(normal[:,:,:2].std()),3),
          'G range', np.round(np.percentile(clip(rough),[5,95]),2))


if __name__ == '__main__':
    for i, kind in enumerate(['Mineral','Enamel','Timber','Alloy','Weave','Skin']):
        field(kind,1024 if kind=='Mineral' else 512,11940+i)
