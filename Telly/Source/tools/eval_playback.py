"""Evaluate time-ordered radio actions on synthetic speech at several offsets.
This is a keyword-only test of the device code, without WakeNet, AEC or a mic.
The competing voice represents sound remaining after imperfect cancellation.
"""
import argparse, ctypes, json
from pathlib import Path
import numpy as np
ap=argparse.ArgumentParser()
ap.add_argument("corpus",type=Path)
ap.add_argument("lib",type=Path)
ap.add_argument("--fold",choices=["validation","test"],default="test")
args=ap.parse_args()
lib=ctypes.CDLL(str(args.lib.absolute()))
lib.scores.argtypes=(ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.c_void_p)
lib.scores.restype=None
rows=[item for item in json.loads((args.corpus/"index.json").read_text()) if item["fold"]==args.fold]
def audio(item):
    return np.fromfile(args.corpus/item['file'],dtype='<i2').astype('f')
others=[audio(x) for x in rows if x["label"]==0]
assert len(others)==64
rng=np.random.default_rng(4143)
def commands(samples,strength):
    pcm=np.ascontiguousarray(np.clip(samples,-32760,32760),dtype='i2')
    ticks=len(pcm)//160
    out=np.empty((ticks,3),dtype='f')
    lib.scores(pcm.ctypes.data,ticks,strength,out.ctypes.data)
    first=-500
    opened=[]
    stops=[]
    for i in np.flatnonzero(out[:,2]):
        word=int(out[i,2])
        if word==1 and i-first>=440:
            first=i
            opened.append(i)
        if word==3 or (word==2 and 20<=i-first<440):
            if not stops or i-stops[-1]>150:stops.append(i)
            first=-500
    return opened,stops
# Long background runs include difficult phrases like "stop the timer".
bed=np.concatenate([np.concatenate((x,np.zeros(2400,'f'))) for x in others])
for level in [0,1,2]:
    opens,stops=commands(bed,level)
    print(args.fold,'sequence',int(len(bed)/16000),'s','sensitivity',level,'wake windows',len(opens),'unwanted stops',len(stops))
for gain in (0,.17,.30):
    counts=np.zeros(4,int)
    for item in rows:
        if item['label']!=3:continue
        n=int(item['file'][3:5])
        voice=audio(item)
        for phase in range(8):
            # 10 ms offsets cover all eight steps of the 80 ms classifier.
            x=np.pad(voice,((82+phase)*160,16000))
            for pos,amp in ((60,.25),(191,-.12),(531,.18)):
                x[pos:]+=x[:-pos]*amp
            i=int(rng.integers(len(bed)-len(x)))
            ref=bed[i:i+len(x)]*gain
            noise=rng.normal(0,42,len(x))
            before=commands(x+ref+noise,1)[0]
            if before:
                # Allow 80 ms for the device to react, then simulate the
                # mixer ramp from full level to one twelfth in 25 ms.
                u=np.clip((np.arange(len(x))-(before[0]+8)*160)/400.,0,1)
                ref=ref*(1-u*11/12)
            _,stops=commands(x+ref+noise,1)
            ix=0 if n<30 else 2
            counts[ix]+=bool(stops)
            counts[ix+1]+=1
    hits,total,bad,neg=counts
    print(args.fold,'competing level',gain,'stop requests',f'{hits}/{total}','other requests stopped',f'{bad}/{neg}')
