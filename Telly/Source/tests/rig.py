"""Isolated emulator only. Never install the rig on a device."""
from pathlib import Path
from shutil import copyfile, copytree
from subprocess import run, Popen, STDOUT
from time import sleep, monotonic
import re, sys, os, json

root = Path(__file__).resolve().parents[1]
dest = root / "checks" / "qemu"
project = dest / "app"
build = project / "build"
def prepare():
    main=project/"main"
    settings=project/"sdkconfig"
    if settings.is_file() and 'CONFIG_SR_WN_WN9_HITELLY_TTS=y' not in settings.read_text():
        settings.replace(project/"sdkconfig.before-telly")
    copytree(root/"main",main,dirs_exist_ok=True)
    for name in ("CMakeLists.txt","partitions.csv","sdkconfig.defaults","dependencies.lock"):
        copyfile(root/name,project/name)
    from mock_net import patch
    patch(main/"net.cpp")
    fixture=root/"checks"/"Biscuit.pcm"
    if not fixture.exists():run(["/bin/sh","tests/listen.sh"],cwd=root,check=True)
    run(["ffmpeg","-v","error","-nostdin","-y","-f","s16le","-ar","16000","-ac","1","-i",str(fixture),
        "-t","2.6","-f","mp3","-ar","44100","-ac","2","-codec:a","libmp3lame","-b:a","96k",
        "-write_xing","0","-id3v2_version","0",str(main/"talk.mp3")],check=True)
    cast=main/"broadcast.cpp"
    code=cast.read_text()
    cast.write_text(code[:code.index("struct Client {")]+(root/"tests"/"mock_station.inc").read_text()+
                    code[code.index("bool listen(unsigned"):])
    component=main/"CMakeLists.txt"
    component.write_text(component.read_text().replace("EMBED_FILES ", 'EMBED_FILES "talk.mp3" '))
    entry=main/"main.cpp"
    src=entry.read_text()
    assert src.count("soundLoop(w);")==1
    entry.write_text(src.replace('extern "C" void app_main()', 'void observe(port::World&);\nextern "C" void app_main()').replace("soundLoop(w);","soundLoop(w); observe(w);"))
    # In QEMU a QIO peripheral read inserts 2 extra zero bytes before
    # every payload. Select the emulator's single-line read implementation.
    entry.write_text(entry.read_text().replace('    muteAmp();','    esp_flash_default_chip->read_mode=SPI_FLASH_SLOWRD; muteAmp();'))
    # The Espressif QEMU CPU cannot execute the ESP-SR inference kernel.
    # Keep both model constructors and the full phrase compiler on the emulated CPU.
    # The production image runs the wake and command clips on the actual S3.
    voice=main/"voice.cpp"
    assert voice.read_text().count("    softwareProbe();")==1
    voice.write_text(voice.read_text().replace("    softwareProbe();",'    (void)&softwareProbe; ESP_LOGI(tag,"RIG inference skipped");'))
    # The emulated CPU cannot execute the optimized WakeNet / MultiNet kernels.
    # The personal matcher runs with unmodified code and fixed synthetic input.
    voice.write_text(voice.read_text().replace('return voiceReady()?step(data,n,overrideWake):C::Invalid;', 'return C::Invalid;').replace('return voiceReady()?step(data,n,bypass):C::Invalid;', 'if(bypass){reset(true);} return C::Invalid;'))
    audio=main/"audio.cpp"
    audio.write_text(audio.read_text().replace("if(ear)probeRadio(*ear);","(void)&probeRadio;"))
    for name in ("rig.cpp","s3_io.hpp"):
        copyfile(root/"tests"/name,main/name)
    funcs=sorted(set(re.findall(r"\b__wrap_(\w+)\(",(main/"s3_io.hpp").read_text())))
    assert len(funcs)>20
    (main/"api.inc").write_text("".join(f"decltype({name}) __wrap_{name};\n" for name in funcs))
    with (main/"CMakeLists.txt").open("a") as f:
        f.write("\ntarget_sources(${COMPONENT_LIB} PRIVATE rig.cpp)\n")
        f.write("target_link_options(${COMPONENT_LIB} INTERFACE "+" ".join(f"-Wl,--wrap={name}" for name in funcs)+")\n")
    logfile=dest/"build.log"
    with logfile.open("w") as log:
        proc=run(["idf.py","build"],cwd=project,stdout=log,stderr=STDOUT)
    if proc.returncode:
        lines=logfile.read_text().splitlines()
        print("\n".join(line[:200] for line in lines if "error:" in line)[:1200])
        print("\n".join(line[:180] for line in lines[-8:]))
        sys.exit(proc.returncode)

def emulate():
    flash=bytearray([255])*0x1000000
    for key,path in json.loads((build/"flasher_args.json").read_text())["flash_files"].items():
        start=int(key,0)
        data=(build/path).read_bytes()
        flash[start:start+len(data)]=data
    (dest/"flash.bin").write_bytes(flash)
    # The macOS multi-threaded TCG dispatcher can segfault during a
    # simultaneous flash map and reconnect. Both guest cores still run.
    args=[os.environ.get("QEMU","qemu-system-xtensa"),"-accel","tcg,thread=single",
          "-M","esp32s3","-m","8M",
          "-drive","file=flash.bin,if=mtd,format=raw","-nic","none","-nographic",
          "-global","driver=timer.esp32s3.timg,property=wdt_disable,value=true",
          "-global","driver=ssi_psram,property=is_octal,value=true","-serial","mon:stdio","-no-reboot"]
    for runNumber in range(1,11):
        exercise(args,runNumber)
        log=("uart.log","reboot.log","wifi-test.log","campus.log")[runNumber-1] if runNumber<=4 else f"voice-{runNumber}.log"
        seen=(dest/log).read_text(errors="replace").count("RIG Christmas greeting and tutorial")
        assert seen==int(runNumber in (1,3)), (runNumber,seen)
        after=(dest/"flash.bin").read_bytes()
        for start,end in [(0,0x9000),(0xf000,0xd10000),(0xf16000,0x1000000)]:
            assert flash[start:end]==after[start:end],"Writes outside settings and note slots"
        assert (flash[0xd10000:0xf10000]==after[0xd10000:0xf10000])==(runNumber>=2)
        assert (flash[0xf10000:0xf16000]==after[0xf10000:0xf16000])==(runNumber not in (2,3))
def exercise(args,number):
    output=dest/(("uart.log","reboot.log","wifi-test.log","campus.log")[number-1] if number<=4 else f"voice-{number}.log")
    with output.open("w") as log:
        proc=Popen(args,cwd=dest,stdout=log,stderr=STDOUT)
        try:
            until=monotonic()+180
            while proc.poll() is None and monotonic()<until:
                s=output.read_text(errors="replace")
                if re.search(r"RIG PASS|RIG FAIL|Guru Meditation|assert failed|abort\(\)",s):break
                sleep(0.1)
        finally:
            if proc.poll() is None:proc.terminate()
            proc.wait(timeout=5)
    s=output.read_text(errors="replace")
    print("\n".join(s.splitlines()[-16:])[:2200],flush=True)
    assert "RIG PASS" in s,(number,proc.returncode)
if __name__=="__main__":
    if "--run-only" not in sys.argv:prepare()
    if "--build-only" not in sys.argv:emulate()
