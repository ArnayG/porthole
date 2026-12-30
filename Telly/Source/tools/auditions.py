"""Render five-second, offline voice cards for Telly. Same model and decoder as the toy."""
import argparse,os,hashlib,audioop
from pathlib import Path
import numpy as np
from scipy.signal import butter, sosfilt, resample_poly, correlate,find_peaks
from scipy.io import wavfile
from kokoro_onnx import Kokoro
import onnxruntime as ort
p=argparse.ArgumentParser()
p.add_argument("models",type=Path)
p.add_argument("out",type=Path)
p.add_argument("names",nargs="*")
args=p.parse_args()
args.out.mkdir(exist_ok=True,parents=True)
model=args.models/"kokoro-v1.0.onnx"
voices=args.models/"voices-v1.0.bin"
assert hashlib.sha256(model.read_bytes()).hexdigest()=="7d5df8ecf7d4b1878015a32686053fd0eebe2bc377234608764cc0ef3636a6c5"
assert hashlib.sha256(voices.read_bytes()).hexdigest()=="bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d"
options=ort.SessionOptions()
options.intra_op_num_threads=3
options.inter_op_num_threads=1
options.log_severity_level=3
session=ort.InferenceSession(str(model),sess_options=options,providers=["CPUExecutionProvider"])
k=Kokoro.from_session(session,str(voices))
script="Hi, I'm Telly! Is it morning already? Just... five more minutes, please?"
import parselmouth
from parselmouth.praat import call
# Roughly the inner and outer pitch range of a small cartoon cub.
styles=[
("Cubby",{"am_puck":.56,"am_liam":.23,"af_heart":.21},"en-us",.8,116,185,1.04),
("Kit",{"am_echo":.44,"am_puck":.45,"af_sky":.11},"en-us",.81,120,211,.9),
("Sunny",{"am_fenrir":.62,"am_puck":.21,"af_bella":.17},"en-us",.81,124,218,1.05),
("Roo",{"bm_fable":.73,"bf_isabella":.27},"en-gb",.8,117,194,1.13),
("Tuck",{"am_fenrir":.40,"am_echo":.4,"af_heart":.20},"en-us",.79,121,189,.84)]
def stats(name,x):
    x=x.astype(float)/32768
    db=20*np.log10(np.sqrt(np.mean(x*x)))
    f=[];r=[]
    for i in range(0,len(x)-768,160):
        a=x[i:i+768]
        if a.std()<.042:continue
        b=(a-a.mean())*np.hanning(len(a))
        p=correlate(b,b,method="fft")[767:];p/=max(p[0],1e-7)
        pp=find_peaks(p[:198])[0];pp=pp[pp>=38]
        if not len(pp):continue
        nn=pp[np.argmax(p[pp])];r.append(p[nn])
        if p[nn]>.44:
            nn=pp[np.argmax(p[pp]>.92*p[nn])]
            f.append(16000/nn)
    print(name,"%4.2fs %.1fdB"%(len(x)/16000,db),"F0",np.percentile(f,[20,50,85]).round().astype(int),"periodicity %.2f"%np.median(r),flush=True)
prior=args.models/"five-friends"/"Biscuit.wav"
if prior.exists():stats("Biscuit",wavfile.read(prior)[1])
for name,mix,locale,tempo,scale,pitch,span in styles:
    if args.names and name not in args.names:continue
    style=sum(k.get_voice_style(v)*q for v,q in mix.items())
    for j in range(4):
        speech,r=k.create(script,voice=style,speed=tempo,lang=locale)
        assert r==24000 and np.isfinite(speech).all()
        x=resample_poly(speech,200,3*scale)
        x=sosfilt(butter(2,92,btype="highpass",fs=16000,output="sos"),x)
        x=sosfilt(butter(3,5800,btype="lowpass",fs=16000,output="sos"),x)
        good=np.flatnonzero(abs(x)>max(abs(x))*.006)
        x=x[max(0,good[0]-340):good[-1]+500]
        if 63200<=len(x)<=75000:break
        tempo=max(.61,min(1.02,tempo*len(x)/70500))
    assert 51000<len(x)<77200
    # Independent pitch range and median, preserving consonants and pacing.
    sound=parselmouth.Sound(x,sampling_frequency=16000)
    voiced=call(sound, "Change gender", 85,420,1.0,pitch,span,1.0)
    x=voiced.values[0].copy()
    x[:80]*=np.linspace(0,1,80);x[-80:]*=np.linspace(1,0,80)
    x=.937*np.tanh(x*(.169/np.sqrt(np.mean(x*x))))
    gap=min(2500,(80000-len(x))//2)
    print(name,round(tempo,4),round(len(x)/16000,2),end=" ")
    x=np.pad(x,(gap,80000-len(x)-gap))
    pcm=np.int16(np.rint(x*32767))
    encoded,_=audioop.lin2adpcm(pcm.tobytes(),2,None)
    (args.out/(name+".ima")).write_bytes(encoded)
    buf=audioop.adpcm2lin(encoded,2,None)[0]
    decoded=np.frombuffer(buf,dtype="<i2")
    assert len(decoded)==80000 and np.abs(decoded.astype(np.int32)).max()<32767
    wavfile.write(args.out/(name+".wav"),16000,decoded)
    stats(name,decoded)
