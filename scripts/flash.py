"""Mac installer. It only talks to one Espressif USB Serial/JTAG port."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
FLASH = 16 * 1024 * 1024
TABLE = 0x8000
APP = 0x10000
APP_CAPACITY = 12 * 1024 * 1024
BLOCK = 256 * 1024
JTAG = (0x303A, 0x1001)
HELP = """Use a USB data cable directly to the Mac. Unplug other ESP boards.
Hold BOOT, tap RESET, release BOOT, wait a moment and run this again.
This key sequence requests the ESP32-S3 ROM loader."""


class InstallError(Exception):
    pass


def require(condition, message):
    if not condition:
        raise InstallError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def checked_image(folder):
    image = (folder / "Porthole.bin").read_bytes()
    expected = (folder / "Porthole.sha256").read_text().strip()
    require(expected == digest(image)+"  Porthole.bin", "Package checksum failed. Get a fresh copy.")
    require(APP + 256 < len(image) <= APP + APP_CAPACITY <= FLASH, "Unexpected package size.")
    entry = image[TABLE:TABLE+32]
    require(struct.unpack_from("<HBBII",entry)==(0x50AA,0,0,APP,APP_CAPACITY)
            and image[TABLE+32:TABLE+34]==b"\xeb\xeb"
            and image[TABLE+48:TABLE+64]==hashlib.md5(entry).digest()
            and image[TABLE+64:APP]==b"\xff"*(APP-TABLE-64), "Wrong partition layout.")
    # Check both embedded ESP image digests independently of the outer
    # package checksum. Segment lengths must fit before any device is opened.
    for start,limit,kind in ((0,TABLE,"bootloader"),(APP,len(image),"application")):
        require(image[start]==0xe9 and image[start+2:start+4]==b"\x02\x4f"
                and image[start+12:start+14]==b"\x09\x00", "Expected 16 MB ESP32-S3.")
        error = f"Damaged {kind}."
        require(image[start+23]==1 and 1<=image[start+1]<=16,error)
        pos = start+24
        for _ in range(image[start+1]):
            require(pos+8<=limit,error)
            pos += 8+struct.unpack_from("<I",image,pos+4)[0]
        end = (pos+16) & ~15  # after checksum byte and 16-byte padding
        require(end+32<=limit and image[end:end+32]==hashlib.sha256(image[start:end]).digest(),error)
        if start==APP:
            require(end+32==limit,error)
        else:
            require(image[end+32:limit]==b"\xff"*(limit-end-32),error)
    return image


def choose_device(ports, requested=None):
    choices = sorted({p.device for p in ports if (p.vid,p.pid)==JTAG
                      and p.device.startswith("/dev/cu.usbmodem")})
    if requested:
        require(requested in choices, "The selected port is not an Espressif USB Serial/JTAG port.")
        return requested
    require(len(choices)==1, "Connect one ESP32-S3 in download mode. "
            f"Found {len(choices)} matching USB ports.")
    return choices[0]


def atomic_save(path, data):
    tmp = path.with_suffix(path.suffix+".partial")
    with tmp.open("wb") as f:
        os.fchmod(f.fileno(), 0o600)
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    tmp.replace(path)


def prior_image(folder, mac):
    choices = list(folder.glob(f"before-{mac}-*.bin"))
    if not choices:
        return None
    require(len(choices)==1, "Multiple original backups for this board. Check .factory first.")
    path = choices[0]
    data = path.read_bytes()
    require(len(data)==FLASH and path.stem == f"before-{mac}-{digest(data)}",
            "The original backup has changed. Keep it safe and recover an intact copy.")
    return data


def backup(esp, folder, mac):
    folder.mkdir(parents=True, exist_ok=True, mode=0o700)
    existing = prior_image(folder,mac)
    if existing is not None:
        print("Original backup already verified. Keeping it unchanged.")
        return existing
    require(shutil.disk_usage(folder).free > FLASH*3, "Free 48 MB for the verified backup first.")
    stage = folder / ("reading-"+mac)
    stage.mkdir(exist_ok=True, mode=0o700)
    pieces = []
    files = []
    for i in range(FLASH//BLOCK):
        address = i*BLOCK
        path = stage / f"{i:02d}.block"
        files.append(path)
        cached = path.read_bytes() if path.is_file() else b""
        data = cached[32:]
        # Compare a resumed block with the actual chip. An intervening boot can
        # legitimately change data sectors in the previous firmware.
        valid = (len(data)==BLOCK and cached[:32]==hashlib.sha256(data).digest()
                 and esp.flash_md5sum(address,BLOCK)==hashlib.md5(data).hexdigest())
        if not valid:
            # esptool's stub verifies the transfer digest on each small read.
            data = esp.read_flash(address,BLOCK)
            require(len(data)==BLOCK, "Incomplete read. Run again to resume the backup.")
            atomic_save(path,hashlib.sha256(data).digest()+data)
        pieces.append(data)
        print(f"\rSaving original   {i+1:2d}/{FLASH//BLOCK} blocks",end="",flush=True)
    print()
    original = b"".join(pieces)
    require(len(original)==FLASH, "Invalid backup size.")
    name = f"before-{mac}-{digest(original)}.bin"
    atomic_save(folder/name,original)
    require(prior_image(folder,mac)==original, "Could not verify the saved file.")
    for file in files:
        file.unlink(missing_ok=True)
    print(f"Saved and verified the 16 MiB backup in {folder/name}")
    return original


def connect(loader,rom):
    require(rom.CHIP_NAME=="ESP32-S3", "This is the wrong chip. Stopping.")
    require(not rom.secure_download_mode and not rom.get_secure_boot_enabled()
            and not rom.get_flash_encryption_enabled(),
            "A protected device cannot use this installer.")
    mac = bytes(rom.read_mac()).hex()
    require(len(mac)==12 and mac not in ("00"*6,"ff"*6),"Unknown chip identity.")
    # Espressif's S3 eFuse only identifies RAM inside the package. A zero
    # can also mean an external chip. The power-on memory test is definitive.
    psram = {1:8, 2:2, 3:16, 4:4}.get(rom.get_psram_cap())
    esp = loader.run_stub(rom)
    require(esp.IS_STUB, "Could not load Espressif's RAM helper.")
    loader.attach_flash(esp)
    size = loader.detect_flash_size(esp)
    require(size=="16MB", f"Expected 16 MB of flash. Found {size!s}.")
    esp.flash_set_parameters(FLASH)
    print(f"\nESP32-S3  ·  {size}  ·  board {mac[-6:].upper()}")
    if psram:
        print(f"Chip reports {psram} MiB embedded PSRAM.")
    if psram != 8:
        print("Could not confirm the expected 8 MiB octal PSRAM. Check the N16R8 board marking.")
    print("The chip ID cannot distinguish LCDs. Check for the Hosyond 3.5-inch 320 x 480 capacitive board.")
    return esp, mac


def transfer(loader, esp, mac, folder, action, package, prompt=input):
    if action=="restore":
        data = prior_image(folder,mac)
        require(data is not None,"There is no original backup for this board in .factory.")
        print("Restore will replace the entire flash with this board's saved copy.")
    else:
        data = package
        print("The first install saves the original flash locally before writing Porthole.")
    if action!="backup":
        answer = prompt(f"Type {action.upper()} to continue, or press Return to cancel.  ")
        if answer.strip()!=action.upper():
            print("Cancelled. No flash writes.")
            return False
    if action!="restore":
        backup(esp,folder,mac)
    if action!="backup":
        print("\nKeep power connected until verification finishes.")
        # Never erase the whole chip as a separate step. Preserve each image's
        # original flash-mode header and esptool's built-in protection checks.
        loader.write_flash(esp,[(0,data)],flash_size="keep",flash_mode="keep",flash_freq="keep")
        loader.verify_flash(esp,[(0,data)])
        print(f"Verified all {len(data):,} bytes.")
    return True


def main(argv=None):
    os.umask(0o077)
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dry-run", action="store_true",help="check the chosen launcher without opening a port")
    action=parser.add_mutually_exclusive_group()
    action.add_argument("--restore",action="store_true",help="restore this board's original flash")
    action.add_argument("--backup-only",action="store_true",help="save the original flash without writing")
    parser.add_argument("--port",help="select an Espressif USB Serial/JTAG device")
    args=parser.parse_args(argv)
    print("\n  PORTHOLE   /   Hosyond ES3C35P   /   3.5 inch\n")
    import esptool
    from serial.tools import list_ports
    require(esptool.__version__=="5.1.0", "Use the project's copy of esptool 5.1.0.")
    mode="restore" if args.restore else "backup" if args.backup_only else "install"
    payload=checked_image(ROOT / "install") if mode=="install" else None
    if payload:
        used=len(payload)-APP
        print(f"Package verified  ·  {len(payload):,} bytes")
        print(f"Both themes  ·  {used:,} / {APP_CAPACITY:,} app bytes  ·  {APP_CAPACITY-used:,} free")
        print("Target  ·  ESP32-S3  ·  16 MiB flash  ·  8 MiB octal PSRAM  ·  no SD card")

    if args.dry_run:
        if mode=="restore":
            print("Restore launcher ready. Backup selection requires a connected board.")
        print(f"Espressif esptool {esptool.__version__} ready. No USB device opened.")
        return
    name=choose_device(list_ports.comports(),args.port)
    print(f"Checking the board on {name}…")
    with esptool.detect_chip(name,connect_attempts=4) as rom:
        esp, mac=connect(esptool,rom)
        done=transfer(esptool,esp,mac,ROOT/".factory",mode,payload)
        try:
            esptool.reset_chip(esp)
        except (OSError,RuntimeError,esptool.FatalError):
            print("Automatic reset was unavailable.")
    if done:
        print("\nDone. Unplug the USB cable and wait five seconds.")
        if mode=="install":
            print("Use a 5 V USB wall charger or power bank. The TV runs on its own.")
        else:
            print("Reconnect with no buttons held for a cold start.")
    else:print("Press RESET if the previous screen does not return.")


if __name__=="__main__":
    try:
        main()
    except (Exception, KeyboardInterrupt) as exc:
        print("\nStopped. "+(str(exc) or "Interrupted."))
        print(HELP)
        print("If writing was interrupted, run Install again. Keep the .factory backup folder.")
        sys.exit(1)
