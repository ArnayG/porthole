"""Install, update, or restore a single Hosyond ES3C35P from the Mac checkout."""
from pathlib import Path
import argparse
import hashlib
import os
import sys

tools = Path(__file__).resolve().parent
telly = tools.parents[1]
root = telly.parent
sys.path.insert(0, str(tools))
import package
from repair_plan import plan
sys.path.insert(0, str(root / "scripts"))
import flash

require = package.require
backup_dir = root / ".factory" / "before-telly"


def release():
    image, sizes = package.load(telly / "Firmware")
    require(image[package.APP+48:package.APP+54] == b"1.8.0\0", "Expected Telly 1.8.0.")
    require(len(image) == flash.FLASH, "Expected a 16 MiB blank distribution.")
    return image, sizes


def transfer(loader, esp, mac, action, package_data, folder, ask=input):
    image, sizes = package_data
    if action == "UPDATE":
        chunks = plan(image, sizes, esp.flash_md5sum)
        print("Update a recognized Telly release. Keep settings, network and message slots.")
    elif action == "RESTORE":
        original = flash.prior_image(folder, mac)
        require(original is not None, "No matching pre-Telly backup here. Nothing was written.")
        chunks = [(0, original)]
        print("Restore the first saved image of this board. This replaces all current device data.")
    else:
        require(action == "INSTALL", "Unknown option.")
        chunks = [(0, image)]
        print("Fresh install replaces all 16 MiB, including voice enrollment, Wi-Fi and saved messages.")
        print("The first backup for this board stays in .factory/before-telly. Keep it private.")
    if ask("Check the board label. Type " + action + " to proceed, or press Return to cancel.  ").strip() != action:
        print("Cancelled without writing.")
        return False
    if action == "INSTALL":
        prior = flash.prior_image(folder, mac)
        if prior is None:
            saved = flash.backup(esp, folder, mac)
            require(esp.flash_md5sum(0, len(saved)) == hashlib.md5(saved).hexdigest(),
                    "The full backup did not match the board. No write.")
        else:
            require(esp.flash_md5sum(0, len(prior)) == hashlib.md5(prior).hexdigest(),
                    "A previous backup exists and the board has changed. Use UPDATE for Telly or use a fresh checkout for a separate backup.")
    print("Keep power connected until verification completes.", flush=True)
    loader.write_flash(esp, chunks, flash_size="keep", flash_mode="keep", flash_freq="keep")
    loader.verify_flash(esp, chunks)
    for offset, block in chunks:
        require(esp.flash_md5sum(offset, len(block)) == hashlib.md5(block).hexdigest(), "Readback mismatch.")
    print("Verified every written range.")
    return True


def main():
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dry-run", action="store_true", help="Check the package without opening any USB port.")
    parser.add_argument("--mode", choices=["INSTALL", "UPDATE", "RESTORE"])
    args = parser.parse_args()
    if not sys.flags.isolated:
        raise RuntimeError("Use the included Mac launcher or Python -I.")
    import esptool
    from serial.tools import list_ports
    require(esptool.__version__ == "5.1.0", "Use esptool 5.1.0.")
    require(Path(flash.__file__).resolve() == root/"scripts"/"flash.py", "Unexpected USB helper.")
    data = release()
    print("Pine TV  /  Telly 1.8.0  /  Hosyond ES3C35P  /  16 MiB flash, 8 MiB OPI PSRAM")
    if args.dry_run:
        print("Firmware, blank private areas, speech models and tools verified. No USB access.")
        return
    action = args.mode or input("1. Fresh install    2. Update Telly    3. Restore original    Return to cancel\nChoice  ").strip()
    action = {"1": "INSTALL", "2": "UPDATE", "3": "RESTORE"}.get(action, action)
    if action not in ("INSTALL", "UPDATE", "RESTORE"):
        print("Cancelled.")
        return
    name = flash.choose_device(list_ports.comports())
    with esptool.detect_chip(name, connect_attempts=4) as rom:
        require(rom.CHIP_NAME == "ESP32-S3" and rom.get_psram_cap() == 1, "Expected the 8 MiB ESP32-S3 variant.")
        esp, mac = flash.connect(esptool, rom)
        esp.change_baud(230400)
        try:
            done = transfer(esptool, esp, mac, action, data, backup_dir)
        finally:
            esptool.reset_chip(esp)
    if done:
        print("Done. Use the TV on USB power.")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, flash.InstallError, RuntimeError) as error:
        print("Stopped.", error, file=sys.stderr)
        sys.exit(1)
