# Building and checking Porthole

The Mac installer needs only the project files and its local Python environment. The steps below are for modifying or verifying the build. Start at the repository root.

## Layout

| Location | Responsibility |
| --- | --- |
| `art/` | Editable marker drawings and offline atlas compiler. Orbit, Rocky, sky and plane have separate modules. |
| `core/` | Portable C++17 state machine, drawing, animation, game physics and synthesized effects and scene ambience. No network, disk or hardware calls. |
| `web/` | WebAssembly bindings and laptop TV shell. CSS, JS, graphics, fonts and WASM are embedded in `Preview.html`. |
| `firmware/` | ESP-IDF target, configuration and component lock. GPIO, ST77922 QSPI, touch polling, I²S mixer and optional USB Audio Class input live in `main/`. |
| `install/` | Merged image starting at zero and a SHA-256 sidecar. Use the Mac installer for a backup and device checks. |
| `tests/` | Sanitizers, scripted game runs, audio queue tests, browser parity checks, cold-boot checks and a fake flash device. |
| `enclosure/snap/` | Screwless Pine TV, X1C 0.6 mm projects, parameters and verification. See the [case guide](../enclosure/snap/README.md). |

## Preview and artwork

The tested toolchain is Node 24, Python 3.12 and Zig 0.14.1. The CLI harness uses the C and C++ toolchains on the host. These commands regenerate the checked-in files.

```sh
npm ci
python3.12 -m venv .venv
.venv/bin/python -m pip install ziglang==0.14.1
npm run art
PYTHON="$PWD/.venv/bin/python" npm run preview
```

Or set `ZIG` to a Zig 0.14.1 executable. For HTTP preview on the same machine use `npm run serve` and visit `http://127.0.0.1:8413`. The server exposes the single HTML file. No server is needed to double-click it.

The laptop shell uses an orthographic render of the screwless Pine cabinet. The active canvas and dial share its 116 × 84 mm view. After changing that view, copy [Cabinet.webp](../enclosure/snap/preview/Cabinet.webp) to `web/pine.webp` and rebuild the preview.

A 10 ms simulation step keeps the two platforms in sync. The browser takes an RGB565 framebuffer and draws it to a 480 × 320 canvas. A new browser session, the Reset control and an actual cold boot all start with fresh state. The same C++ generator supplies ambient samples in 50 ms blocks. The laptop plays them through Web Audio. A local file picker models the optional USB input. The preview never opens a USB device.

## S3 firmware

Use [ESP-IDF v5.5.4](https://github.com/espressif/esp-idf/releases/tag/v5.5.4) with the ESP32-S3 toolchain and source its export script. The project selects the S3, CMake sets the app version and `dependencies.lock` pins the managed components. The build uses the committed atlas, so a firmware-only rebuild needs no Node installation. `scripts/motion.sh` exports the silent videos and `scripts/screens.sh` exports board screenshots with a C++17 compiler and FFmpeg. The footage is never included in the ESP build.

```sh
cd firmware
idf.py build size
cd ..
python3 scripts/package.py
./Install.command --dry-run
./Restore.command --dry-run
npm test
```

For a fresh configuration, use an empty build directory and a separate sdkconfig path. The checked-in `sdkconfig.defaults` controls the options.

```sh
cd firmware
idf.py -B ../.build/verify-idf -DSDKCONFIG="$PWD/../.build/verify-config" build
cd ..
cmp firmware/build/porthole.bin .build/verify-idf/porthole.bin
```

The packing script verifies both images and their chip IDs, the single factory partition, memory budget, atlas and USB descriptor. It rejects Bluetooth configurations and checks the final ELF for Bluetooth, Wi-Fi, HTTP, NVS, flash programming and erase entry points. Checking linked symbols also covers configurations where IDF reports Wi-Fi capability without linking a Wi-Fi stack. It fills gaps with erased bytes between the bootloader at zero, the partition table at `0x8000` and the app at `0x10000`. The resulting image also matches `esptool merge-bin` with DIO, 16 MB and 80 MHz parameters.

| Resource | Release build |
| --- | ---: |
| Flash on the target | 16,777,216 bytes |
| Factory app partition | 12,582,912 bytes |
| Application including assets | 5,376,384 bytes |
| Free space inside app partition | 7,206,528 bytes |
| Merged install image | 5,441,920 bytes |
| Graphics and glyph atlas in the app | 5,048,820 bytes |
| One external RGB565 framebuffer | 307,200 bytes |
| Two internal QSPI transfer buffers | 20,480 bytes |
| Static internal code and data in DIRAM | 85,599 bytes |
| Free external RAM observed in the controller test | 2,963,044 bytes |

The 16 MiB chip has one 12 MiB app partition and no data partitions. The current application occupies 42.7% of that partition. A second empty ESP-IDF build produced identical bootloader, partition table and application bytes. The packed image also matched the Mac installer’s esptool merge. The atlas is copied into external RAM when space permits. Otherwise it stays memory mapped. On a missing framebuffer the panel draws a checkerboard. The frame loop targets 25 updates/s. The preview is not a benchmark for LCD frame rate. A full frame carries 307,200 bytes over the four-line 40 MHz bus. A small amount of tearing is possible.

## Repeat the tests

`npm test` requires Node 22+, Python 3.10+ and a C++17 compiler. On this Mac it uses Xcode’s Clang 21 for AddressSanitizer and UndefinedBehaviorSanitizer. The older standalone Command Line Tools sanitizer stalled in the host dynamic loader. On another host set `CXX`, `CC` and `SANITIZE` if needed. The installer tests use the isolated esptool environment created by `./Install.command --dry-run`. Alternatively set `FLASH_PYTHON` to an absolute Python executable with esptool 5.1.0.

| Test | What it checks |
| --- | --- |
| Panel | Every pixel and corresponding synthetic contact in both orientations, big-endian strip layout and boundary reports. |
| Uptime | For each scene, 24 hours of accelerated 10 ms ticks and hourly framebuffer samples. The test then forces a 32-bit timer wrap, taps a landmark and completes a game. This exercises the clock logic without an overnight hardware run. |
| Engine | All 72 sprites and 380 glyphs, generated audio cues, eight discoveries, both versions of every game, pause, retry, wins, losses, 100 steering rounds and 64,000 random input steps. |
| Audio | Stereo-to-mono limits and 12,582,912 ordered samples through the real queue with concurrent readers and writers. |
| Motion | Two 68-second runs, center and landmark taps every 40 ms, a full inversion, window boundaries and motion-off stability. |
| Ambience | Cabin ventilation, engine load, crossfades, amplitude limits, DC offset, silence at rest, optional USB priority and 25,000 rapid control changes. |
| Preview | 456 native and WASM framebuffers across all 14 screens, effect and ambience samples and state readings compared byte for byte. Both reduced-motion starts freeze until motion is enabled. |
| Installer | Real esptool high-level flashing and verification against RAM-backed 16 MiB storage. Rejects wrong chip, capacity, protection state or corrupted files. Exercises backup resume and recovery from cuts within a bootloader, partition table, two app blocks and a full restore. Checks the original backup remains intact. No physical USB traffic. |
| Delivery | Local guide links, launcher modes, PDF page counts, STL edge winding, STEP solid counts, 3MF inventories and USDZ artwork for all three revisions. Both screwless Bambu projects are checked triangle by triangle against their STLs, including winding. |

## Chip emulation

On the prepared Mac, `npm run test:boot` works offline using `.local/qemu/bin/qemu-system-xtensa`. The local emulator is excluded from Git. On a fresh checkout, install [Espressif’s QEMU fork](https://github.com/espressif/esp-toolchain-docs/blob/main/qemu/esp32s3/README.md) in an activated ESP-IDF environment. The tested Xtensa emulator was `esp_develop_9.2.2_20250817`. Set `QEMU` to override the executable path.

```sh
python "$IDF_PATH/tools/idf_tools.py" install qemu-xtensa
source "$IDF_PATH/export.sh"
npm run test:boot
```

Three cold boots load the checked-in image with a 16 MiB flash file and 8 MiB octal PSRAM. After the first boot, the sectors beyond the install image contain simulated old data. Between the second and third complete boots the test kills an extra boot during image validation and restarts from the same file. The test checks memory, the CRC32 of the first rendered RGB565 image against WASM and that the flash file is unchanged. It ends just before the display controller is needed. QEMU disables its watchdog for this check, following ESP-IDF’s invocation. The product keeps brownout detection and its normal watchdog configuration. The [emulated peripheral list](https://github.com/espressif/esp-toolchain-docs/blob/main/qemu/README.md) excludes general SPI, I²C, I²S and Wi-Fi. Real boot timing, USB enumeration, physical audio, touchscreen alignment, heat, power loss and printed fit remain hardware tests.

### Run the controllers together

With the same ESP-IDF and QEMU environment, run `python tests/rig.py` from the project root. The [test builder](../tests/rig.py) copies the sources to `.build/rig` and links [stand-ins for the unsupported peripherals](../tests/rig.cpp) into that copy. The packaged firmware and production CMake targets stay separate. Never flash this test build.

- The display test inspects all 63 control writes, QSPI flags, address windows, DMA memory and buffer lifetimes. It reconstructs the first displayed frame from 30 big-endian strips and checks its CRC32 against `31b5d598`.
- The test injects 40 gestures into the simulated I²C registers, including contacts outside slot zero and a 44 ms dropout over the theme button. FreeRTOS runs the real touch reader, event queue, game loop and audio mixer. The test checks corners, gesture responses, both scenes and short and long BOOT releases.
- The speaker test counts continuous I²S samples with cues off and with no USB host. It switches themes, plays a game and checks that turning ambience off yields silence. Only then does it exercise the optional input, the two-channel descriptor, downmix, volume, mute, return to local mode and playback during a game.
- `python tests/rig.py --power-cuts` additionally kills the emulator during cabin sound, a game on standalone power and wired playback. Each restart uses the same 16 MiB file, compares every byte, verifies fresh state and finishes with a complete run. This complements the interrupted cold boot of the packaged image. Real power quality, USB hosts, audio and mechanical fit require the actual kit.

## Hardware acceptance

1. Compare the actual module with the [drawing](https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf) and run the factory demo first if desired. Test the board before putting it into the case.
2. Back up and install as described [in the quick start](../Start%20Here.pdf). Disconnect for five seconds after verification and boot without holding BOOT.
3. Check the image, four corners, orientation, touch drag, brightness and speaker. Try the landmarks and games in each scene.
4. Move to a 5 V wall supply. With no data host, confirm quiet startup, test the speaker and enable Ambience. Switch worlds and open a game. As a separate optional test, power the board from a compatible phone and choose USB speaker. Check playback and return to wall power.
5. With flashing complete, power-cycle during normal use. Expect Rocky, default settings and empty logs. Check the case fit samples before printing or assembling the final housing.

## Dependencies and attribution

- Artwork methods and references are in [art.md](art.md). Kalam and Atkinson Hyperlegible are included with their [font licenses](../fonts/).
- [Espressif ESP-IDF](https://github.com/espressif/esp-idf/tree/v5.5.4) and [USB Device UAC 1.3.2](https://components.espressif.com/components/espressif/usb_device_uac/versions/1.3.2) use [Apache 2.0](notices/Apache-2.0.txt). See the accompanying [TinyUSB](notices/TinyUSB.txt), [lwIP](notices/lwIP.txt) and [FreeRTOS](notices/FreeRTOS.md) notices.
- The optional guide generation scripts use ReportLab 4.4.9 and macOS supplemental fonts. The LCD proofs come from [tests/sheets.cpp](../tests/sheets.cpp). The PDFs and artwork are already built.
