"""Encode self-contained Biscuit phrases and the 32 s rain loop. No network."""
from pathlib import Path
import argparse, audioop,struct
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

root=Path(__file__).resolve().parents[1]
main=root/"main"
ap=argparse.ArgumentParser()
ap.add_argument("cache",type=Path)
args=ap.parse_args()
R=16000
def read(name):
    rate,s=wavfile.read(args.cache/(name+".wav"))
    assert rate==16000 and s.ndim==1
    # Leave unvoiced consonants and a tiny breathing space at word joins.
    s=sosfilt(butter(2,78,btype="highpass",fs=rate,output="sos"),s)
    peak=np.max(abs(s))
    ix=np.nonzero(abs(s)>peak*.006)[0]
    s=s[max(0,ix[0]-240):ix[-1]+480]
    n=min(80,len(s)//3)
    s[:n]*=np.linspace(0,1,n)
    s[-n:]*=np.linspace(1,0,n)
    # Match the loudness of each phrase, with soft peak limiting.
    ref=np.sqrt(np.mean(s**2))
    return np.tanh(s*(.195/ref))*.92

bank=bytearray();rows=[];names=[]
def write(x,rate,init=None):
    pcm=np.int16(np.rint(np.clip(x,-.97,.97)*32767))
    if len(pcm)%2:pcm=np.concatenate([pcm,np.zeros(1,'<i2')])
    data,_=audioop.lin2adpcm(pcm.tobytes(),2,init)
    assert len(data)*2==len(pcm) and 0<len(data)<500000
    assert rate==16000
    span=(len(bank),len(data))
    bank.extend(data)
    return span
def clip(name,rate):
    rows.append(write(read(name),rate));names.append(name)
for label in ("ready welcome hello clock weather noon midnight startNow offline done started fiveSec cancel waiting already none dream noNote muted louder softer clear cloudy wet snow fog thunder minus more study pauseTea studyDone backToIt howLong repeatTime tooLong").split():
    clip(label,16000)
for i in range(1,13):clip(f"clock{i}",16000)
for prefix,start,end in [("timeAM",0,60),("timePM",0,60),("hours",1,25),("minutes",1,60),("seconds",1,60),("degrees",0,111)]:
    before=len(bank)
    for i in range(start,end):clip(f"{prefix}{i}",R)
    print(prefix,len(bank)-before)
rate,rain=wavfile.read(root/"art"/"rain.wav")
assert rate==16000 and len(rain)==512000
_,seed=audioop.lin2adpcm(rain.tobytes(),2,None)
ambient=write(np.float64(rain)/32767.,rate,seed)
dec=struct.unpack('<256h',audioop.ulaw2lin(bytes(range(256)),2))
assert len(names)==len(set(names))
(main/'words.bin').write_bytes(bank)
(main/'words.hpp').write_text(
    '#pragma once\n#include <stdint.h>\nnamespace words {\n'
    +'enum Word : uint16_t { '+','.join(names)+',count };\n'
    +'struct Span {uint32_t offset,length;};\ninline constexpr Span table[]={\n'
    +',\n'.join('{%s,%s}'%r for r in rows)+'};\n'
    +'inline constexpr int rainSeed=%d,rainIndex=%d;\n'%seed
    +'inline constexpr Span ambient={%s,%s};\n'%ambient
    +'// The two silent recognition probes use mu-law. Playback uses IMA ADPCM.\n'
    +'inline constexpr int16_t decode[]={'+','.join(map(str,dec))+'};\n'
    +'inline constexpr unsigned bytes='+str(len(bank))+';\n}\n')
print(len(rows),'complete or paired replies,',round(sum(2*n/R for o,n in rows),2),'s. Total bank',len(bank),'bytes.')
