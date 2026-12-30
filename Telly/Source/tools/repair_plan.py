"""Pick minimal replacement ranges after the launcher verifies board identity.
This module never talks to a device. The supplied checksum function can also
measure a synthetic flash in the recovery tests.
"""
from hashlib import md5
from package import APP, MODEL, NOTES, require

def plan(image, sizes, checksum):
    def matches(at, n):
        return checksum(at,n)==md5(image[at:at+n]).hexdigest()
    require(matches(0x8000,0x1000) and matches(0,sizes[0]),
            "Unrecognized bootloader or table. Nothing was written.")
    require(image[APP+48:APP+54]==b"1.7.0\0","Expected the Telly release.")
    # Require one intact, current section or an exact known 1.2 pair.
    known_model=matches(MODEL,sizes[MODEL])
    known_app=matches(APP,sizes[APP])
    if not (known_model or known_app):
        require(checksum(APP,6122416)=="ff513c8d9894e6a9936ebd9c0d1e2ef6" and
                checksum(MODEL,3052129)=="73a5323cddaa537c9ee14f09f7a375a2",
                "Unknown current firmware. Nothing was written.")
    chunks=[]
    if not known_app or known_model:
        # A previous diagnostic app may be longer than this release.
        # Clear its tail as well, stopping exactly at the model boundary.
        chunks.append((APP,image[APP:MODEL]))
    if not known_model:
        # The older model had one more byte at its tail.
        chunks.append((MODEL,image[MODEL:MODEL+max(3052129,sizes[MODEL])]))
    for start,block in chunks:
        limit=MODEL if start==APP else NOTES
        require(len(block)>0 and start+((len(block)+4095)&~4095)<=limit,
                "Unsafe erase boundary.")
    return chunks
