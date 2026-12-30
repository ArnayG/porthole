"""Optional synthetic wake-test generator. Run in the local Kokoro model directory."""
import os, hashlib
from pathlib import Path
import numpy as np
from scipy.signal import butter, sosfilt, resample_poly
from kokoro_onnx import Kokoro
import onnxruntime as ort
os.environ["OMP_NUM_THREADS"]="3"
folder=Path("keyword")
folder.mkdir(exist_ok=True)
assert hashlib.sha256(Path('kokoro-v1.0.onnx').read_bytes()).hexdigest()=="7d5df8ecf7d4b1878015a32686053fd0eebe2bc377234608764cc0ef3636a6c5"
assert hashlib.sha256(Path('voices-v1.0.bin').read_bytes()).hexdigest()=="bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d"
options=ort.SessionOptions()
options.intra_op_num_threads=3
options.inter_op_num_threads=1
options.log_severity_level=3
session=ort.InferenceSession('kokoro-v1.0.onnx',sess_options=options,providers=['CPUExecutionProvider'])
k=Kokoro.from_session(session,'voices-v1.0.bin')
lines=["Hi, Telly!", "Hi Telly.", "Hi, Telly.", "Hi, Telly!", "Hey Telly!", "My belly.", "Bye, Teddy!", "It's snowing.", "Hi.", "Telly.", "Set a timer.", "Let's go.", "Hello, how are you?", "Hello, everyone!", "Good morning!", "What's the weather?", "Hi, Willow.", "Five more minutes.", "Tea and jelly.", "Tell me the time.", "Bye Felicia.", "I'm hungry.", "Hey Telly.", "Hey, Telly!", "Hey Telly."]
speakers=["am_michael","af_heart","bf_emma","am_puck","af_sky"]
for i in range(len(lines)):
    for j,s in enumerate(speakers):
        path=folder/("%d-%02d.pcm"%(j,i))
        if path.exists():continue
        speed=[.95,1.08,1.01,1.16][i%4]
        x,r=k.create(lines[i],voice=k.get_voice_style(s),speed=speed,lang=("en-gb" if s=="bf_emma" else "en-us"))
        x=resample_poly(x,2,3)
        if len(x)<2400:continue
        x=sosfilt(butter(2,78,btype="highpass",fs=16000,output="sos"),x)
        pcm=np.int16(np.rint(x*23500/np.max(abs(x))))
        path.write_bytes(pcm.tobytes())
    print(i,lines[i],flush=True)
