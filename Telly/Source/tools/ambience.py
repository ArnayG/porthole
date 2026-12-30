"""Master the selected 36 s stereo Sound rain take for the TV.
Use Python 3.12, NumPy and SciPy. Only the finished loop is needed for rebuilds.
"""
from pathlib import Path
import sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter,sosfiltfilt,resample_poly

def process(path):
    sr,stereo=wavfile.read(path)
    assert sr==48000 and stereo.shape==(36*sr,2)
    x=resample_poly(stereo.mean(axis=1)/32768.,1,3)
    # Preserve the patter but shed bass the tiny housing cannot play.
    def filtered(track,a,b):
        return sosfiltfilt(butter(3,(a,b),fs=16000,btype='bandpass',output='sos'),track)
    x=filtered(x,125,6250)
    x+=.70*filtered(x,300,2700)
    # The two ends overlap over four seconds. Both sides of the eventual
    # seam represent adjacent samples in the original sequence.
    n=4*16000
    phase=np.arange(n)*np.pi/(2*n)
    x=np.concatenate((x[n:-n],np.cos(phase)*x[-n:]+np.sin(phase)*x[:n]))
    # A quieter offset reflection softens conspicuous repeating drops.
    x+=np.roll(x,11*16000+751)*.35
    x=np.tanh(.103*x/np.sqrt(np.mean(x*x)))*.86
    y=np.rint(x*32767).astype('<i2')
    assert len(y)==32*16000
    out=Path(__file__).resolve().parents[1]/"art"/"rain.wav"
    wavfile.write(out,16000,y)
    print("Rain",len(y)/16000,"s, peak",np.max(abs(y)), "rms",int(np.sqrt(np.mean(y.astype(float)**2))),"seam delta",abs(int(y[-1])-int(y[0])))
if __name__=="__main__":process(sys.argv[1])
