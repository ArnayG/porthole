"""Measure the real C++ detector on held-out computer voices. No microphone."""
import argparse,ctypes as ct,json
from pathlib import Path
import numpy as np
ap=argparse.ArgumentParser()
ap.add_argument("corpus",type=Path)
ap.add_argument("lib",type=Path)
ap.add_argument("--fold",choices=["fit","validation","test","all"],default="validation")
ap.add_argument("--mix",type=float,default=0.)
ap.add_argument("--verbose",action="store_true")
ap.add_argument("--seed",type=int,default=130)
ap.add_argument("--voice",type=int)
ap.add_argument("--confusions",type=Path)
args=ap.parse_args()
lib=ct.CDLL(str(args.lib.absolute()))
lib.scores.argtypes=(ct.c_void_p,ct.c_int,ct.c_int,ct.c_void_p)
lib.scores.restype=None
cases=json.loads((args.corpus/'index.json').read_text())
def pcm(it):
    return np.fromfile(args.corpus/it['file'],dtype='<i2').astype('f')
other=[pcm(it) for it in cases if it["label"]==0 and (it["fold"]==args.fold or args.fold=="all")]
r=np.random.default_rng(args.seed)
stats={}
def test(x):
    a=int(r.integers(6300,16000))
    x=np.pad(x,(a,16000))
    if args.mix:
        for d,amt in [(31,.22),(581,.14),(927,-.11)]:
            x[d:]+=x[:-d]*amt
        off=int(r.integers(6000))
        x+=np.resize(other[r.integers(len(other))],len(x)+off)[off:]*args.mix
        x+=r.normal(0,550*args.mix,len(x))
    buf=np.ascontiguousarray(np.clip(x,-32000,32000),dtype='i2')
    y=np.empty((len(x)//160,3),dtype='f')
    lib.scores(buf.ctypes.data,len(y),1,y.ctypes.data)
    z=y[7::8,:2]
    score=np.minimum(z[1:],z[:-1]).max(axis=0)
    wake=np.nonzero(y[:,2]==1)[0]
    stops=np.nonzero(y[:,2]==2)[0]
    success=any(t>=wake[0]+20 for t in stops) if wake.size else False
    complete=bool(np.any(y[:,2]==3))
    return [bool(wake.size) or complete,bool(stops.size) or complete,success or complete],score
if args.confusions:
    cases=json.loads((args.confusions/'index.json').read_text())
    args.corpus=args.confusions
for it in cases:
    if it['fold']!=args.fold and args.fold!="all":continue
    speaker,i=map(int,it['file'][:-4].split('-'))
    if args.voice is not None and speaker!=args.voice:continue
    key="similar" if args.confusions else "connect" if 26<=i<30 else ["other","wake","stop","similar"][it['label']]
    bucket=stats.setdefault(key,np.zeros(4,'i'))
    x=pcm(it)
    hit,margin=test(x)
    bucket+=[1]+hit
    if args.verbose and (hit!=dict(connect=[1,1,1],wake=[1,0,0],stop=[0,1,0],other=[0,0,0],similar=[1,0,0])[key]):
        print(it['file'],it['text'],np.round(margin,2))
print(args.fold,args.mix,"samples/wake/stop/both",*(f"{name}={list(map(int,a))}" for name,a in stats.items()))
