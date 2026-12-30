"""Optional off-device generator for the 18 fixed short command references.
Use the same local Kokoro model directory as biscuit.py. No live audio.
"""
from pathlib import Path
import argparse, hashlib
import numpy as np
from scipy.signal import resample_poly, sosfilt, butter
import onnxruntime as ort
from kokoro_onnx import Kokoro

ap=argparse.ArgumentParser()
ap.add_argument("models",type=Path)
ap.add_argument("cache",type=Path)
args=ap.parse_args()
model=args.models
dest=args.cache
dest.mkdir(exist_ok=True,parents=True)
fname=args.models/"kokoro-v1.0.onnx"
voice=args.models/"voices-v1.0.bin"
assert hashlib.sha256(fname.read_bytes()).hexdigest()=="7d5df8ecf7d4b1878015a32686053fd0eebe2bc377234608764cc0ef3636a6c5"
assert hashlib.sha256(voice.read_bytes()).hexdigest()=="bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d"
opt=ort.SessionOptions()
opt.intra_op_num_threads=3
opt.inter_op_num_threads=1
opt.log_severity_level=3
k=Kokoro.from_session(ort.InferenceSession(str(model/'kokoro-v1.0.onnx'),sess_options=opt,providers=['CPUExecutionProvider']),str(model/'voices-v1.0.bin'))

voices=['af_bella', 'am_eric', 'af_heart', 'am_michael', 'bf_emma', 'bm_george']
phrases=[
    'Breathe.',
    'Breathe with me.',
    'Start breathing.',
    'Timer.',
    'Set a timer.',
    'Start timer.',
    'Stop.',
    'Cancel.',
    'Stop rain.',
    'Stop the rain.',
    'Stop timer.',
    'Cancel timer.',
    'Stop the timer.',
    'Stop breathing.',
    'Play rain.',
    'Rain.',
    'Pause.',
    'Resume.',
]
for i,prompt in enumerate(phrases):
    for j,voice in enumerate(voices):
        path=dest/f'{i:02d}-{j:02d}.pcm'
        if path.is_file():continue
        x,_=k.create(prompt,voice=k.get_voice_style(voice),speed=(1,.94,1.06,1.04,.96,1)[(j+i)%6],lang='en-gb' if voice.startswith('b') else 'en-us')
        x=sosfilt(butter(2,85,btype='highpass',fs=16000,output='sos'),resample_poly(x,2,3))
        x=x/np.max(np.abs(x))
        nz=np.nonzero(np.abs(x)>.008)[0];x=x[max(0,nz[0]-480):nz[-1]+480]
        path.write_bytes(np.int16(np.rint(x*20800)).tobytes())
    print(i,prompt,flush=True)
