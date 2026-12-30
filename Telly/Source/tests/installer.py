"""Exercise the public loader on a byte array. No serial ports or real recordings."""
import hashlib, os, sys, tempfile
from pathlib import Path
from contextlib import redirect_stdout
from io import StringIO

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import reinstall as tool


class MockESP:
    def __init__(self,data):
        self.chip=bytearray(data)
        self.writes=0

    def read_flash(self,at,n):
        return bytes(self.chip[at:at+n])

    def flash_md5sum(self,at,n):
        return hashlib.md5(self.chip[at:at+n]).hexdigest()


class Loader:
    @staticmethod
    def write_flash(esp,parts,**kwargs):
        assert set(kwargs.values())=={"keep"}
        for at,data in parts:
            assert not at%4096 and at+len(data)<=len(esp.chip)
            esp.chip[at:at+len(data)]=data
            esp.writes+=1

    @staticmethod
    def verify_flash(esp,parts):
        for at,data in parts:
            assert esp.read_flash(at,len(data))==data


def test(folder):
    data=tool.release()
    image,_=data
    original=bytes(range(256))*65536
    esp=MockESP(original)
    assert len(image)==len(original)
    def run(mode,answer=""):
        return tool.transfer(Loader,esp,"fixture",mode,data,folder,lambda _:answer)

    def blocked(mode):
        n=esp.writes
        try:
            run(mode,mode)
        except (ValueError,tool.flash.InstallError):
            assert esp.writes==n
            return
        raise AssertionError("Should reject "+mode)

    blocked("RESTORE")
    blocked("UPDATE")
    assert not run("INSTALL") and esp.writes==0
    assert run("INSTALL","INSTALL") and esp.chip==image
    backup=tool.flash.prior_image(folder,"fixture")
    assert backup==original
    blocked("INSTALL")
    for a in (0x9000,0xd10000,0xf10000):
        esp.chip[a:a+8]=b"example!"
    esp.chip[0x11000]^=0x28
    assert run("UPDATE","UPDATE")
    assert image[0x10000:0xd10000]==esp.chip[0x10000:0xd10000]
    assert all(esp.chip[a:a+8]==b"example!" for a in (0x9000,0xd10000,0xf10000))
    assert run("RESTORE","RESTORE") and esp.chip==original
    p=next(folder.glob("*.bin"))
    p.write_bytes(p.read_bytes()[:-1])
    blocked("RESTORE")
    blocked("INSTALL")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp, redirect_stdout(StringIO()):
        test(Path(tmp))
    print("PASS portable installer simulation, cancel, 64-block backup, blank install, guarded update, restore and corruption checks.")
