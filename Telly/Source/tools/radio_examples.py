"""Local synthetic inputs. Two short keywords plus confusable phrases and
independent connected-speech checks. Never opens a recording device.
Use Python 3.12 with the same local dependencies and models as biscuit.py.
"""
from pathlib import Path
import argparse, hashlib, json, os
os.environ.setdefault("OMP_NUM_THREADS","2")
import numpy as np
from scipy.signal import resample_poly
from kokoro_onnx import Kokoro
import onnxruntime as ort

ap=argparse.ArgumentParser()
ap.add_argument("models",type=Path)
ap.add_argument("out",type=Path)
ap.add_argument("--part",type=int,default=0)
ap.add_argument("--parts",type=int,default=1)
ap.add_argument("--context",action="store_true")
ap.add_argument("--host",action="store_true")
ap.add_argument("--confusions",action="store_true")
ap.add_argument("--dial",action="store_true")
args=ap.parse_args()
m=args.models
out=args.out
out.mkdir(exist_ok=True,parents=True)
f,v=m/'kokoro-v1.0.onnx',m/'voices-v1.0.bin'
assert hashlib.sha256(f.read_bytes()).hexdigest()=="7d5df8ecf7d4b1878015a32686053fd0eebe2bc377234608764cc0ef3636a6c5"
assert hashlib.sha256(v.read_bytes()).hexdigest()=="bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d"
opt=ort.SessionOptions()
opt.intra_op_num_threads=2
opt.inter_op_num_threads=1
opt.log_severity_level=3
k=Kokoro.from_session(ort.InferenceSession(str(f),sess_options=opt,providers=['CPUExecutionProvider']),str(v))
voices=("af_heart am_michael af_alloy am_adam af_nova am_fenrir bf_emma bm_george "
        "af_aoede af_bella af_kore am_eric am_liam af_nicole am_santa bf_isabella "
        "bm_daniel am_onyx af_river af_sarah "
        "af_sky am_echo bm_fable bf_lily "
        "af_jessica am_puck bf_alice bm_lewis").split()
positives=[
  (1,"Hey Telly."),(1,"Hey, Telly!"),(1,"Hi Telly!"),(1,"Hey Telly?"),(1,"Hey, Telly."),
  (2,"Stop radio."),(2,"Stop the radio."),(2,"Stop radio!"),(2,"Stop the radio!"),(2,"Stop radio?")]
# Class three is reserved for complete utterance tests, not training.
sentences=["Hey Telly stop radio.","Hey Telly, stop radio!","Hi Telly, stop the radio.",
           "Hey Telly, stop the radio.","Hey Telly stop rain.","Hey Telly, next station.",
           "Hey Telly, volume down.","Hey Telly stop timer.","Hey, Telly. Play radio.",
           "Hey Telly! What's the weather?"]
neg=("Play radio.|The radio.|Turn the radio on.|On the radio.|Start the radio.|Radio.|"
     "Stop rain.|Stop the timer.|Stop right there.|Stop breathing.|Stop.|"
     "Turn up the radio.|Stop reading.|Don't stop.|Pause radio.|My radio.|"
     "Hey there.|Hey.|Tell me.|Telly.|Hello.|What did he say?|He told me.|"
     "Hey Siri.|Stop the music.|Stop the rain.|Thank you.|Hi there.|"
     "The news this morning.|Stay with us.|We're back in a minute.|"
     "Stay tuned to public radio.|Stop worrying about it.|Coming up next.|"
     "You're listening to the news.|Let's stop right here.|The next station.|"
     "They tell you.|Wait a minute.|Bring me a book.|Hi everyone.|"
     "It's two thirty.|Play the radio.|Next station.|Volume down.|"
     "Stop the recording.|From the studio.|Check the brakes.|Turn the volume up.|"
     "A daily show.|Talk radio.|How are you?|Time to go home.|It's television.|"
     "Somebody tell me.|Turn off the lights.|Kaylee.|That was a great radio show.|"
     "Hey, Billy!|My belly.|Daily radio.|Let's all get ready.|This is our story.|Open the radio.").split('|')
items=[]
for j,name in enumerate(voices):
    fold=["fit","validation","test"][0 if j<20 else 1 if j<24 else 2]
    cases=positives+[(0,neg[(j*5+z*11)%len(neg)]) for z in range(16)]+[(3,s) for s in sentences]
    if args.host:
        if fold!="fit":continue
        more=("On this morning's show.|Stay with us for the news.|I can tell you more.|"
          "Show a little kindness.|Taylor called me.|I tell you what.|A chilly start today.|"
          "So tell me what happened.|He really did it.|She said hi.|Hey Lily!|It's time to go.|"
          "Let's meet Kelly.|Okay, Billy.|Stop on the way home.|Keep up the good work.|"
          "Today in the valley.|Great talking to you.|Television and radio.|"
          "Morning radio.|Today's radio.|Did you leave the radio on?|Welcome back.|"
          "This is the news.|How do you spell it?|One day at a time.|At the top of the hour.|"
          "A total of five.|A little more rain.|Tell us how it went.|Volume up.|Stop the car.|"
          "Stop and go.|Start radio.|Start the radio.|Turn on the radio.|Stop the rain.|"
          "We're back on the air.|The temperature today.|Breathe with me.|Tap the radio.|"
          "Time for a break.|Starting right now.|That's right.|Hi honey.|Hey kiddo.|"
          "From San Francisco.|Out of the studio.|Maybe it is.|On the day.|"
          "Happy holidays.|Lots of snow.|The time is seven.|Never say never.|"
          "Have a great week.|Stop there.|May I tell you something?|Stop here.|"
          "A little to the right.|See you later.|Let's do it.|Seventy degrees.|"
          "Sound from the radio.|Who are you?|A minute until midnight.").split('|')
        cases=[(0,more[(j*9+i*17)%len(more)]) for i in range(22)]
        cases+=[(5,"Hey Telly, start radio."),(5,"Hey Telly play the radio please."),
                (5,"Hey Telly stop breathing."),(5,"Hey Telly what is the weather?"),
                (4,"Hey, Telly! Stop radio."),(4,"Hey telly stop the radio please.")]
    if args.dial:
        if fold!="fit":continue
        cases=[(5,"Hey Telly start the radio."),(5,"Hi, Telly, start radio!"),
               (5,"Hey, Telly. Start radio."),(5,"Hey Telly, start the radio please!"),
               (0,"Start radio!"),(0,"Start the radio."),(0,"Restart the radio."),
               (0,"Hi Kelly."),(0,"I told you."),(0,"Hi, Jelly!"),
               (4,"Hey Telly. Stop radio!"),(4,"Hey Telly, stop the radio?"),
               (4,"Hey Telly, stop radio."),(4,"Hey Telly! Stop the radio."),
               (5,"Hey Telly change station."),(5,"Hey, Telly! Stop that timer!")]
    if args.confusions:
        if fold=="fit":continue
        cases=[(5,p) for p in ("Hey Telly, start radio.","Hey Telly start the radio!",
            "Hey Telly, play radio.","Hi Telly turn the radio on.",
            "Hey Telly, volume up.","Hey Telly, stop rain.","Hey Telly, stop the timer.",
            "Hey Telly, next station.", "Hey Telly, play the radio.", "Hey Telly change station.")]
    if args.context:
        if fold!="fit":continue
        cases=[(4,"Hey Telly stop the radio!"),(4,"Hey telly, stop radio."),(4,"Hey telly stop radio?"),
               (4,"Hi Telly stop radio!"),(4,"Hey Telly. Stop the radio."),
               (5,"Hey Telly, play radio."),(5,"Hey Telly volume up!"),(5,"Hi Telly, turn on the radio."),
               (5,"Hey Telly stop the timer!"),(5,"Hey Telly, turn it down."),(5,"Hey telly stop the rain."),
               (0,"Stop and listen to the radio."),(0,"I say tell me all about it."),
               (0,"It's time to start the radio."),(0,"I can tell you what I see."),
               (0,"Thanks for staying with us today."),(0,"Turn off the light."),
               (0,"How long will you stay?"),(0,"Set the radio down."),(0,"Stop reading that.")]
    for i,(label,phrase) in enumerate(cases):
        pace=(.93,1.08,1,1.15,.88,1.03,.98)[(i+j)%7]
        if label==3:pace=(1.0,1.06,.95,1.12)[(j+i)%4]
        items.append(dict(file=f"{j:02}-{i:02}.pcm",voice=name,fold=fold,label=label,text=phrase,pace=pace))
if args.part==0:(out/'index.json').write_text(json.dumps(items,indent=1))
for n,x in enumerate(items):
    if n%args.parts!=args.part:continue
    path=out/x['file']
    if path.is_file():continue
    voice=x["voice"]
    wave,sr=k.create(x['text'],voice=k.get_voice_style(voice),speed=x['pace'],lang="en-gb" if voice.startswith('b') else "en-us")
    assert sr==24000
    wave=resample_poly(wave,2,3)
    wave/=max(.00001,np.max(np.abs(wave)))
    active=np.flatnonzero(np.abs(wave)>.010)
    assert active.size
    wave=wave[max(0,active[0]-400):active[-1]+500]
    pcm=np.int16(np.rint(wave*21800))
    path.write_bytes(pcm.tobytes())
    if n%36<args.parts:print(n,voice,flush=True)
print('Finished',args.part,flush=True)
