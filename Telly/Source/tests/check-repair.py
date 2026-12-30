"""Test the personal launcher's data-preserving paths. No USB or backup access.
Optionally pass directories of earlier blank releases to test upgrades.
"""
from pathlib import Path
from hashlib import md5
import sys
base=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(base/"tools"))
from package import APP, MODEL, NOTES, FLASH, OUT, load
from repair_plan import plan

wanted,sizes=load(OUT)

def exercise(start, damage, expected):
    data=bytearray(start)
    data[0x9000:APP]=b'P'*(APP-0x9000)
    data[NOTES:FLASH]=b'M'*(FLASH-NOTES)
    for addr in damage:data[addr]^=1
    def summary(at,n):
        assert (0<=at<0x9000 and at+n<=0x9000) or APP<=at<at+n<=NOTES
        return md5(data[at:at+n]).hexdigest()
    try:chunks=plan(wanted,sizes,summary)
    except ValueError:
        if expected is not None:raise
        return
    assert expected is not None and [i for i,_ in chunks]==expected
    for pos,b in chunks:
        # Simulate erase of every sector touched by esptool.
        length=(len(b)+4095)&~4095
        data[pos:pos+length]=b'\xff'*length
        data[pos:pos+len(b)]=b
    assert data[0:0x9000]==wanted[0:0x9000]
    assert data[APP:NOTES]==wanted[APP:NOTES]
    assert data[0x9000:APP]==b'P'*(APP-0x9000)
    assert data[NOTES:FLASH]==b'M'*(FLASH-NOTES)
for bad in ((0,),(0x8000,),(0x8fff,),(APP,MODEL)):exercise(wanted,bad,None)
for bad,expected in (((),[APP]),((APP,),[APP]),((MODEL+5,),[MODEL])):
    exercise(wanted,bad,expected)
print("PASS protected settings, note and network pages through reinstall and two partial repairs. Rejected four unknown layouts or payloads.")
for directory in sys.argv[1:]:
    previous,_=load(Path(directory))
    version=previous[APP+48:APP+54]
    if version==b"1.2.0\0":
        exercise(previous,(),[APP,MODEL])
    else:
        assert version in (b"1.3.0\0",b"1.3.1\0",b"1.3.2\0",b"1.3.7\0",b"1.3.8\0",b"1.3.9\0",b"1.4.0\0",b"1.5.0\0",b"1.5.1\0",b"1.6.0\0",b"1.7.0\0")
        exercise(previous,(),[APP])
    print("PASS data-preserving upgrade from",version[:-1].decode())
