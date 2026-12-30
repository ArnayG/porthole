"""Exercise the exact image guards against deliberately bad in-memory copies."""
from pathlib import Path
import sys
base=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(base/"tools"))
from package import checked,load,OUT,APP,NOTES,MODEL,FLASH

image,sizes=load(OUT)
n=0
for loc in (0,2,12,23,27,sizes[0]-1,0x8000,0x8050,0x8100,0x9000,0xffff,
            APP,APP+0x50,APP+1000,APP+sizes[APP]-5,MODEL-16,MODEL,MODEL+1024,
            MODEL+sizes[MODEL]-1,NOTES-1,NOTES,NOTES+(1<<20),0xf10000,FLASH-1):
    variant=bytearray(image)
    variant[loc]^=1
    try:checked(variant)
    except ValueError:n+=1
    else:raise RuntimeError(f"Accepted a corrupt image at {loc:#x}")
for variant in [image[:-1],image+b"\x00"]:
    try:checked(variant)
    except ValueError:n+=1
    else:raise RuntimeError("Accepted a wrong-size image")
print("PASS validated both executable images, speech models, exact layout and empty private areas.")
print("PASS rejected",n,"damaged or incorrectly sized packages.")
