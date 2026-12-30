"""Render Willow's selected Biscuit voice with Kokoro locally on a development Mac.
No live inputs. Only the fixed English text in this file reaches the voice model.
Requires Python 3.12, kokoro-onnx 0.4.9, numpy and scipy.
"""
import argparse
from pathlib import Path
import hashlib
import time
import numpy as np
import onnxruntime as ort
from kokoro_onnx import Kokoro
from scipy.io import wavfile
from scipy.signal import resample_poly

ONES="zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen".split()
TENS="zero ten twenty thirty forty fifty sixty seventy eighty ninety".split()
def num(i):
    if i<20:return ONES[i]
    if i<100:return TENS[i//10]+("-"+ONES[i%10] if i%10 else "")
    return "one hundred"+(" and "+num(i%100) if i>100 else "")
stock={
    "ready":"Hi, I'm Telly. Is it morning already? Just... five more minutes.",
    "welcome":"Merry Christmas! I have a little message for you.",
    "hello":"Good morning, sunshine!",
    "study":"Twenty five minutes. I'll read with you.",
    "pauseTea":"Let's take five. I'll get the cocoa.",
    "studyDone":"We did it! Time to stretch.",
    "backToIt":"Break's over. Ready to go?",
    "clock":"Tap Set Time on the screen to set the clock.",
    "weather":"I couldn't get a fresh forecast. Check the weather screen.",
    "offline":"You can set up the weather on the screen.",
    "done":"Time's up!",
    "started":"Your timer's running.",
    "noon":"It's noon.",
    "midnight":"It's midnight.",
    "startNow":"Starting now.",
    "fiveSec":"Five seconds, starting now.",
    "cancel":"Timer canceled.",
    "waiting":"Your timer is paused.",
    "already":"You already have a timer running.",
    "none":"You don't have a timer running.",
    "howLong":"How long?",
    "repeatTime":"Could you say the time again?",
    "tooLong":"I can count up to twenty four hours.",
    "dream":"Good night. Sleep well.",
    "noNote":"You can record a message in settings.",
    "muted":"Microphone off.",
    "louder":"A little louder.",
    "softer":"A little softer.",
    "clear":"Clear skies.",
    "cloudy":"It's cloudy.",
    "wet":"It's raining.",
    "snow":"It's snowing.",
    "fog":"It's foggy.",
    "thunder":"Thunderstorms.",
    "minus":"Minus",
    "more":"Over a hundred degrees.",
}
def inventory():
    for name,text in stock.items():yield name,text
    for i in range(1,13):yield f"clock{i}","It's "+num(i)
    for suffix in ["AM","PM"]:
        for i in range(60):
            minute="o'clock" if i==0 else ("oh " if i<10 else "")+num(i)
            yield f"time{suffix}{i}",minute+" "+suffix+"."
    for i in range(1,25):
        yield f"hours{i}",num(i)+(" hour." if i==1 else " hours.")
    for i in range(1,60):
        yield f"minutes{i}",num(i)+(" minute." if i==1 else " minutes.")
    for i in range(1,60):
        yield f"seconds{i}",num(i)+(" second." if i==1 else " seconds.")
    for i in range(0,111):
        yield f"degrees{i}",num(i)+(" degree." if i==1 else " degrees.")
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("models",type=Path)
    ap.add_argument("cache",type=Path)
    ap.add_argument("--choose",nargs="+")
    args=ap.parse_args()
    args.cache.mkdir(exist_ok=True,parents=True)
    fname=args.models/"kokoro-v1.0.onnx"
    voice=args.models/"voices-v1.0.bin"
    assert hashlib.sha256(fname.read_bytes()).hexdigest()=="7d5df8ecf7d4b1878015a32686053fd0eebe2bc377234608764cc0ef3636a6c5"
    assert hashlib.sha256(voice.read_bytes()).hexdigest()=="bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d"
    options=ort.SessionOptions()
    options.intra_op_num_threads=4
    options.inter_op_num_threads=1
    options.log_severity_level=3
    session=ort.InferenceSession(str(fname),sess_options=options,providers=["CPUExecutionProvider"])
    k=Kokoro.from_session(session,str(voice))
    # The same mixture, tempo and vocal tract scale as the chosen third take.
    style=.48*k.get_voice_style("am_liam")+.52*k.get_voice_style("am_puck")
    at=time.monotonic()
    for index,(label,words) in enumerate(inventory()):
        if args.choose and label not in args.choose:continue
        path=args.cache/(label+".wav")
        meta=args.cache/(label+".txt")
        speed=.78 if label in stock else .935
        revision=2 if label.startswith("timePM") else 1
        key=f"Biscuit {revision} {speed} {words}"
        if path.exists() and meta.exists() and meta.read_text()==key:continue
        # Letter groups are pronounced A-M and P-M, never the verb "am".
        phones=k.tokenizer.phonemize(words,"en-us")
        for sign,ending in (("AM.","ˌeɪˈɛm."),("PM.","pˈiː ˈɛm.")):
            if words.endswith(sign):
                before=words[:-len(sign)].strip()
                phones=((k.tokenizer.phonemize(before,"en-us")+" ") if before else "")+ending
        if label=="ready":
            x,sr=k.create(words,voice=style,speed=speed,lang="en-us")
        else:
            x,sr=k.create(phones,voice=style,speed=speed,is_phonemes=True)
        assert sr==24000 and np.isfinite(x).all() and 0.09<len(x)/sr<9 and np.max(np.abs(x))>0.015,(label,len(x))
        x=resample_poly(x,200,357)
        wavfile.write(str(path),16000,np.float32(x))
        meta.write_text(key)
        if index%10==0 or label in ('timeAM47','timePM0','minutes3'):
            print(index,label,words,phones,round(len(x)/16000,3),round(time.monotonic()-at,2),flush=True)
    print("Finished.",flush=True)
if __name__=="__main__":main()
