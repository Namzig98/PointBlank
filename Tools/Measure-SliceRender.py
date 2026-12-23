"""Read-only render comparison for two Windows slice sessions.

Use two matched -Realtime -NoCaptures sessions for timings, or two matching
fixed-step -Session passes with captures for image statistics. No dependencies
besides Python for timings. Comparing pixels uses Pillow and NumPy.
"""
from pathlib import Path
import argparse
import re
import statistics as st

ROOT = Path(__file__).resolve().parents[1] / 'Saved'
VIEWS = ['NS08_Garage', 'TrainingBrief0', 'TrainingDefense',
         'NS01_0_Van','NS01_0_Bend','NS01_0_Court','NS01_0_Receiving',
         'NS01_0_Counting','NS01_0_Before','NS01_0_StaffExit',
         'NS01_1_Staff','NS01_1_Security','NS01_1_Before']


def session(key):
    if not re.fullmatch('[a-f0-9]{12}',key):
        raise ValueError('Expected the 12-digit session id, e.g. 012345abcdef')
    tag = 'Test_Night_'+key
    log = ROOT / 'Logs' / (tag+'_0_0.log')
    body = log.read_text(errors='replace')
    if re.search('GPU crash|Error:|Fatal error:|Ensure condition failed|Failed to compile Material|Surface fallback',body):
        raise ValueError('Review errors in '+str(log))
    if 'VS01 continuous verified crew=1' not in body:
        raise ValueError('Incomplete solo session '+key)
    image_dir = ROOT/'Playtests/VS-02'/tag/'Saved/Screenshots/Windows'
    cmd = next(row for row in body.splitlines() if 'LogInit: Command Line:' in row)
    def flags():
        names = ('ResX','ResY','GuardSeed','UseFixedTimeStep','SliceNoCaptures',
                 'NightLive','NoRayTracing','nosound','SliceIOCheck','SliceLostAck','Dock04Audio')
        return tuple(re.findall(r' -('+'|'.join(names)+r')(=[^ ]+)?(?=\s|$)',cmd,re.I))
    print(key, 'stock' if '-StockRendering' in cmd else 'default',
          ' '.join(k+v for k,v in flags()))
    captures = 'Tracing Screenshot' in body or any(image_dir.glob('*.png'))
    if '-UseFixedTimeStep' not in cmd and not captures:
        # Keep the two different firefights separate. Ignore interstitial load
        # time here and report each local hold separately below.
        worlds = re.split(r'SliceReview t=[\d.]+ stage=(\w+) event=begin ',body)[1:]
        if worlds[::2] != ['garage','tutorial','garage','night','garage','night','garage']:
            raise ValueError('Missing or unexpected world in '+key)
        legs = ['entry','lesson','shopping','first','rearm','replay','return']
        for leg,stage,visit in zip(legs,worlds[::2],worlds[1::2]):
            frames = re.findall(r'stage='+stage+r' event=frames n=(\d+) fps=([\d.]+) median_ms=[\d.]+ p95_ms=([\d.]+) max_ms=([\d.]+)',visit)
            gpu = re.findall(r'SliceRender stage='+stage+r' n=(\d+) gpu_ms=([\d.]+) p95=([\d.]+) peak=([\d.]+) stream_mib=([\d.]+) nonstream_mib=([\d.]+)',visit)
            if not frames:
                if stage != 'garage':
                    raise ValueError('No complete real-time interval in '+leg)
                print(' ',stage,leg,'under 10s, no full window')
                continue
            cols = [list(map(float,c)) for c in zip(*frames)]
            print(' ',stage,leg, int(sum(cols[0])), 'frames, median window FPS', st.median(cols[1]),
                  'worst window p95', max(cols[2]), 'max',max(cols[3]),'ms')
            if gpu:
                gcols = [list(map(float,c)) for c in zip(*gpu)]
                print('  GPU median of windows', round(st.median(gcols[1]),2),
                      'worst p95', max(gcols[2]), 'peak', max(gcols[3]),'ms',
                      'peak tracked texture MiB',round(max(a+b for a,b in zip(*gcols[4:])),1))
            else:
                print('  No GPU samples available.')
        holds = re.findall(r'DockLoad release stage=(\w+) host=1 age=([\d.]+)',body)
        if holds:
            if [stage for stage,_ in holds]!=worlds[::2]:
                raise ValueError('Mismatched gate release in '+key)
            print('  Post-spawn hold in seconds (map IO excluded)', ' '.join(leg+'='+value for leg,(_,value) in zip(legs,holds)))
        if 'DockLoad warmup limit' in body:
            raise ValueError('A render warmup reached its safety limit in '+key)
    elif not captures:
        raise ValueError('Fixed-step without images cannot establish render performance')
    return flags(), image_dir, captures


def metrics(path):
    import numpy as np
    from PIL import Image
    with Image.open(path) as image:
        rgb = np.asarray(image.convert('RGB'),dtype=np.float32)
    # Display-referred luma in the middle 68 percent vertically. Excludes
    # corner HUD strips. Some prompts and foreground weapon pixels remain.
    h = rgb.shape[0]
    y = rgb[int(.16*h):int(.84*h)] @ np.array([.2126,.7152,.0722],dtype=np.float32)
    return rgb.shape, (float(np.median(y)),100*float((y<8).mean()),100*float((y>=250).mean()))


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ids',nargs='+')
    samples = [session(key) for key in parser.parse_args().ids]
    if len(set(s[0] for s in samples))>1:
        raise ValueError('Match the scene, render and timing flags for a comparison.')
    if all(s[2] for s in samples):
        print('Scene                     Median   <8 %  >=250 %     (same columns per session)')
        for view in VIEWS:
            data = [metrics(s[1]/(view+'.png')) for s in samples]
            if len(set(shape for shape,_ in data))!=1:
                raise ValueError('Resolution mismatch in '+view)
            print('%-23s'%view, '   '.join('%7.1f %6.2f %7.2f'%values for _,values in data))
