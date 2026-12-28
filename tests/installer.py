"""Run the real esptool 5.1 high-level operations against a RAM-backed fake S3."""
import contextlib
import hashlib
import io
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import zlib

import esptool

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"scripts"))
import flash

class Board:
    CHIP_NAME="ESP32-S3"
    BOOTLOADER_FLASH_OFFSET=0
    ESP_IMAGE_MAGIC=0xE9
    IMAGE_CHIP_ID=9
    IS_STUB=True
    FLASH_SECTOR_SIZE=4096
    FLASH_ENCRYPTED_WRITE_ALIGN=16
    FLASH_WRITE_SIZE=16384
    WRITE_FLASH_ATTEMPTS=2
    secure_download_mode=False
    chip=0x1840ef
    bad_at=None
    cut_at=None
    ram_code=1
    protected=False

    def __init__(self,original):
        self.memory=bytearray(original)
        self.writes=0
        self.reads=[]
    def run_stub(self):return self
    def flash_id(self,cache=True):return self.chip
    def read_spiflash_sfdp(self,address,bits):return 0xef
    def read_mac(self):return (2,2,3,4,5,6)
    def get_chip_revision(self):return 2
    def get_psram_cap(self):return self.ram_code
    def get_encrypted_download_disabled(self):return False
    def get_secure_boot_enabled(self):return self.protected
    def get_flash_encryption_enabled(self):return self.protected
    def flash_set_parameters(self,n):assert n==flash.FLASH
    def read_flash(self,offset,n):
        assert n==flash.BLOCK
        if self.bad_at==offset:raise ConnectionError("simulated cable unplug")
        self.reads.append(offset)
        return bytes(self.memory[offset:offset+n])
    def flash_md5sum(self,offset,n):
        return hashlib.md5(self.memory[offset:offset+n]).hexdigest()
    def flash_defl_begin(self,size,compressed,address):
        assert address==0 and 0<compressed<size<=flash.FLASH
        self.writes+=1
        self.size=size
        self.decoder=zlib.decompressobj()
        self.offset=0
        self.seq=0
        erase_end=((size+4095)//4096)*4096
        self.memory[:erase_end]=b"\xff"*erase_end
    def flash_defl_block(self,block,seq,timeout):
        assert seq==self.seq
        self.seq+=1
        output=self.decoder.decompress(block)
        if self.cut_at is not None and self.offset+len(output)>self.cut_at:
            self.memory[self.offset:self.cut_at]=output[:self.cut_at-self.offset]
            raise KeyboardInterrupt("simulated unplug during a compressed block")
        self.memory[self.offset:self.offset+len(output)]=output
        self.offset+=len(output)
    def flash_defl_finish(self,reboot,timeout):
        assert not reboot and self.size==self.offset and self.decoder.eof

def failure(fn,error=flash.InstallError):
    try:fn()
    except error:return
    raise AssertionError("Unsafe operation should have been stopped")

def cases(directory):
    # No serial interface, USB discovery or connection is used in this test.
    from unittest.mock import patch
    with patch("serial.tools.list_ports.comports",side_effect=AssertionError("Dry run opened USB")):
        for flags in ([], ["--restore"], ["--backup-only"]):
            flash.main([*flags,"--dry-run"])
    def device(pid=0x1001, name="1"):
        return SimpleNamespace(vid=0x303a,pid=pid,device="/dev/cu.usbmodem"+name)
    failure(lambda:flash.choose_device([device(1)]))
    failure(lambda:flash.choose_device([device(),device(name="2")]))
    assert flash.choose_device([device(1),device()])==device().device
    good=flash.checked_image(flash.ROOT/"install")
    broken=bytearray(good)
    broken[-128]^=1
    (directory/"Porthole.bin").write_bytes(broken)
    (directory/"Porthole.sha256").write_text(flash.digest(good)+"  Porthole.bin\n")
    failure(lambda:flash.checked_image(directory))
    (directory/"Porthole.sha256").write_text(flash.digest(broken)+"  Porthole.bin\n")
    failure(lambda:flash.checked_image(directory))
    # A locally repacked file can have a fresh outer digest and still
    # contain an invalid bootloader, partition, segment size or trailing data.
    for where in [150,28,0x8012,0x8040,0x10000+28]:
        bad=bytearray(good)
        bad[where]^=0x40
        (directory/"Porthole.bin").write_bytes(bad)
        (directory/"Porthole.sha256").write_text(flash.digest(bad)+"  Porthole.bin\n")
        failure(lambda:flash.checked_image(directory))
    # A synthetic boot image followed by non-uniform "factory" bytes.
    original=good[:65536]+bytes(range(256))*((flash.FLASH-65536)//256)
    board=Board(original)
    board.protected=True
    failure(lambda:flash.connect(esptool,board))
    board.protected=False
    board.chip=0x1740ef
    failure(lambda:flash.connect(esptool,board))
    board.chip=Board.chip
    board.CHIP_NAME="ESP32"
    failure(lambda:flash.connect(esptool,board))
    board.CHIP_NAME="ESP32-S3"
    # External PSRAM may have an unpopulated eFuse. The chip capacity
    # hint must not prevent the original backup from being restored.
    for code in (0,1,2,3,4):
        board.ram_code=code
        with contextlib.redirect_stdout(io.StringIO()) as finding:
            flash.connect(esptool,board)
        assert ("Could not confirm" in finding.getvalue())==(code!=1)
    board.ram_code=1
    esp,mac=flash.connect(esptool,board)
    assert esp is board and mac=="020203040506"
    def run(action="install",confirm=True):
        return flash.transfer(esptool,esp,mac,directory,action,good,
                              prompt=lambda _: action.upper() if confirm else "")
    assert not run(confirm=False)
    failure(lambda:run("restore"))
    board.bad_at=7*flash.BLOCK
    failure(run,ConnectionError)
    assert board.writes==0 and len(board.reads)==7 and bytes(board.memory)==original
    # One cached sector changed while power was off. One local block was damaged.
    board.memory[0x40010]^=1
    (directory/f"reading-{mac}"/"03.block").write_bytes(b"short")
    original=bytes(board.memory)
    board.bad_at=None
    assert run() and board.writes==1
    assert len(board.reads)==66 and board.reads.count(flash.BLOCK)==2
    assert board.memory[:len(good)]==good and board.memory[0xC10000:]==original[0xC10000:]
    assert flash.prior_image(directory,mac)==original
    assert flash.prior_image(directory,"112233445566") is None
    assert run("backup") and len(board.reads)==66
    assert run("restore") and board.writes==2 and board.memory==original
    # Drop power inside compressed writes to the actual bootloader,
    # partition table and app. Retry without touching the saved factory bytes.
    for where in (317,flash.TABLE+7,flash.APP+8801,len(good)-11):
        board.cut_at=where
        failure(run,KeyboardInterrupt)
        assert board.memory[:where]==good[:where]
        assert board.memory[where:len(good)]==b"\xff"*(len(good)-where)
        assert flash.prior_image(directory,mac)==original
    board.cut_at=None
    assert run() and board.memory[:len(good)]==good
    board.cut_at=12*1024*1024+17
    failure(lambda:run("restore"),KeyboardInterrupt)
    assert board.memory!=original and flash.prior_image(directory,mac)==original
    board.cut_at=None
    assert run("restore") and board.memory==original
    assert len(board.reads)==66
    writes=board.writes
    file=next(directory.glob("before-*.bin"))
    file.write_bytes(bytes(16))
    failure(lambda:run("restore"))
    failure(run)
    assert board.writes==writes

if __name__=="__main__":
    with TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()):
        cases(Path(tmp))
    print("Installer · refused wrong targets and damaged data, resumed backup, installed, recovered four interrupted installs and an interrupted 16 MiB restore")
