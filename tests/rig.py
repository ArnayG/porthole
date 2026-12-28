"""Run an isolated ESP-IDF test build with missing QEMU peripherals replaced at the API boundary."""
from pathlib import Path
from shutil import copy2, copytree, which
from subprocess import Popen, run, STDOUT
from time import monotonic, sleep
import json
import os
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "firmware"
DEST = ROOT / ".build" / "rig"
TEST = DEST / "firmware"
BUILD = TEST / "build"


def prepare():
    # Keep the product build, CMake files, image and installer completely separate.
    # Only the test copy can acquire linker wrappers and a probe after a frame.
    copytree(ROOT / "core", DEST / "core", dirs_exist_ok=True)
    copytree(SOURCE / "main", TEST / "main", dirs_exist_ok=True)
    for name in ("CMakeLists.txt", "partitions.csv", "sdkconfig.defaults", "dependencies.lock"):
        copy2(SOURCE / name, TEST / name)
    entry = TEST / "main/main.cpp"
    text = entry.read_text()
    assert text.count("soundLoop(w);") == 1
    entry.write_text(text.replace("soundLoop(w);", "soundLoop(w); extern void observe(port::World&); observe(w);"))
    rig = TEST / "main/rig.cpp"
    source = ROOT / "tests" / ("radio.cpp" if "--radio" in sys.argv else "rig.cpp")
    common = TEST / "main/s3_io.hpp"
    copy2(ROOT / "tests/s3_io.hpp", common)
    copy2(source, rig)
    names = sorted(set(re.findall(r"\b__wrap_(\w+)\(", rig.read_text() + common.read_text())))
    assert len(names) > 20
    (TEST / "main/api.inc").write_text("".join(
        f"decltype({name}) __wrap_{name};\n" for name in names))
    with (TEST / "main/CMakeLists.txt").open("a") as f:
        f.write("\ntarget_sources(${COMPONENT_LIB} PRIVATE rig.cpp)\n")
        options = " ".join(f"-Wl,--wrap={name}" for name in names)
        f.write("target_link_options(${COMPONENT_LIB} INTERFACE " + options + ")\n")
    logfile = DEST / "rig-build.log"
    print(f"Building the test copy with {len(names)} peripheral functions replaced. Log in {logfile}", flush=True)
    with logfile.open("w") as log:
        proc = run(["idf.py", "build"], cwd=TEST, stdout=log, stderr=STDOUT)
    if proc.returncode:
        lines = logfile.read_text().splitlines()
        print("\n".join(line[:230] for line in lines if "error:" in line)[:2000])
        print("\n".join(line[:200] for line in lines[-10:]))
        sys.exit(proc.returncode)


def simulate():
    flash = bytearray([255]) * (16 * 1024 * 1024)
    chunks = json.loads((BUILD / "flasher_args.json").read_text())["flash_files"]
    for offset, file in chunks.items():
        start, data = int(offset, 0), (BUILD / file).read_bytes()
        flash[start:start+len(data)] = data
    memory = DEST / "flash.bin"
    memory.write_bytes(flash)
    args = [os.environ.get("QEMU", "qemu-system-xtensa"), "-M", "esp32s3", "-m", "8M",
            "-drive", "file=flash.bin,if=mtd,format=raw", "-nic", "none", "-nographic",
            "-global", "driver=timer.esp32s3.timg,property=wdt_disable,value=true",
            "-global", "driver=ssi_psram,property=is_octal,value=true", "-serial", "mon:stdio", "-no-reboot"]
    output = DEST / "uart.log"
    with output.open("w") as log:
        proc = Popen(args, cwd=DEST, stdout=log, stderr=STDOUT)
        try:
            until = monotonic() + 40
            while proc.poll() is None and monotonic() < until:
                text = output.read_text(errors="replace")
                if re.search(r"RIG PASS|RIG FAIL|Guru Meditation|assert failed|abort\(\)", text):
                    break
                sleep(0.08)
        finally:
            if proc.poll() is None:
                proc.terminate()
            proc.wait(timeout=5)
    text = output.read_text(errors="replace")
    print(text[max(0, text.rfind("First frame CRC32")):][-1600:])
    if "RIG PASS" not in text or "RIG FAIL" in text:
        sys.exit("Peripheral test failed. Check " + str(output))
    assert flash == memory.read_bytes(), "Unexpected write to emulated flash"


if __name__ == "__main__":
    if not which("idf.py") or not which(os.environ.get("QEMU", "qemu-system-xtensa")):
        sys.exit("Activate ESP-IDF v5.5.4 with Espressif qemu-xtensa first")
    prepare()
    simulate()
