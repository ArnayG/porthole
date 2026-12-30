"""Read the rendered talking clip at panel resolution. No cameras or audio input."""
from pathlib import Path
import subprocess, sys
from array import array

def sample(video,start,count):
    cmd=["ffmpeg","-v","error","-i",str(video),"-an","-vf",
         f"scale=480:320:flags=area,trim=start_frame={start}:end_frame={start+count},setpts=PTS-STARTPTS,format=rgb565le,crop=120:8:68:185",
         "-fps_mode","passthrough","-pix_fmt","rgb565le","-f","rawvideo","-"]
    data=subprocess.check_output(cmd)
    assert len(data)==count*120*8*2
    raw=array("H",data)
    if sys.byteorder=="big":raw.byteswap()
    for label,x in (("left",2),("right",104)):
        hits=[]
        for n in range(count):
            total=0
            for row in range(8):
                base=(n*8+row)*120+x
                total+=sum((p>>11)>=28 and ((p>>5)&63)>=51 for p in raw[base:base+16])
            hits.append(total)
        visible=[v>=64 for v in hits]
        flips=sum(a!=b for a,b in zip(visible,visible[1:]))
        print(f"{label} forearm visible on {sum(visible)}/{count} frames, {flips} visibility changes, minimum coverage {min(hits)}/128")
        if "--reference" not in sys.argv:assert min(hits)>=105 and flips==0
if __name__=="__main__":
    # First 0.6 s includes the intentional wave and its return. The scene
    # changes to the cabin at 11.4 s. Check all intervening frames.
    sample(Path(sys.argv[1]),12,216)
