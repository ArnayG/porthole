# Building and checking Porthole

The Mac installer needs only the project files and its local Python environment. The steps below are for modifying or verifying the build. Start at the repository root.

## Layout

| Location | Responsibility |
| --- | --- |
| `art/` | Editable marker drawings and offline atlas compiler. Orbit, Rocky, sky and plane have separate modules. |
| `core/` | Portable C++17 state machine, drawing, animation, game physics and synthesized interface effects. No network, disk or hardware calls. |
| `web/` | WebAssembly bindings and laptop TV shell. CSS, JS, graphics, fonts and WASM are embedded in `Preview.html`. |
| `firmware/` | ESP-IDF target, configuration and component lock. GPIO, ST77922 QSPI, touch polling, speaker service, USB, local file player and QR generation live in `main/`. |
| `install/` | Merged image starting at zero and a SHA-256 sidecar. Use the Mac installer for a backup and device checks. |
| `tests/` | Sanitizers, scripted game runs, audio queue tests, browser parity checks, cold-boot checks and a fake flash device. |
| `enclosure/pine/` | Three-piece Pine TV, X1C 0.6 mm projects and verification. See the [case guide](../enclosure/pine/README.md). |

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

The laptop shell uses an orthographic render of the Pine cabinet. The active canvas and dial share its 116 × 84 mm view. Regenerate `web/pine.webp` from the Cabinet view only if that CAD changes.

A 10 ms simulation step keeps the two platforms in sync. The browser takes an RGB565 framebuffer and draws it to a 480 × 320 canvas. A new browser session, the Reset control and an actual cold boot all start with fresh state. Browser sound uses the computer's speakers and a local object URL. It does not emulate the radio or enumerate a USB Audio Class device.

## S3 firmware

Use [ESP-IDF v5.5.4](https://github.com/espressif/esp-idf/releases/tag/v5.5.4) with the ESP32-S3 toolchain and source its export script. The project selects the S3, CMake sets the app version and `dependencies.lock` pins the managed components. The build uses the committed atlas, so a firmware-only rebuild needs no Node installation. Recompile after editing the phone page.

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

The packing script verifies the chip headers, embedded application and bootloader digests, single factory partition, size, volatile storage options, atlas and player contents. It fills gaps with erased bytes between the bootloader at zero, the partition table at `0x8000` and the app at `0x10000`. The resulting image also matches `esptool merge-bin` with DIO, 16 MB and 80 MHz parameters.

| Resource | Release build |
| --- | ---: |
| Flash on the target | 16,777,216 bytes |
| Factory app partition | 12,582,912 bytes |
| Application including assets | 5,964,640 bytes |
| Free space inside app partition | 6,618,272 bytes |
| Merged install image | 6,030,176 bytes |
| Graphics and glyph atlas in the app | 5,048,820 bytes |
| One external RGB565 framebuffer | 307,200 bytes |
| Two internal QSPI transfer buffers | 20,480 bytes |
| Wi-Fi PCM samples in external RAM | 65,536 bytes |

The atlas is copied into external RAM when space permits. Otherwise it stays memory mapped. On a missing framebuffer the panel draws a checkerboard. The frame loop targets 25 updates/s. The preview is not a benchmark for LCD frame rate. A full frame carries 307,200 bytes over the four-line 40 MHz bus. A small amount of tearing is possible.

## Repeat the tests

`npm test` requires Node 22+, Python 3.10+ and a C++17 compiler. On this Mac it uses Xcode’s Clang 21 for AddressSanitizer and UndefinedBehaviorSanitizer. The older standalone Command Line Tools sanitizer stalled in the host dynamic loader. On another host set `CXX`, `CC` and `SANITIZE` if needed. The installer tests use the isolated esptool environment created by `./Install.command --dry-run`. Alternatively set `FLASH_PYTHON` to an absolute Python executable with esptool 5.1.0.

| Test | What it checks |
| --- | --- |
| Panel | Every pixel and corresponding synthetic contact in both orientations, big-endian strip layout and boundary reports. |
| Engine | All 72 sprites and 380 glyphs, generated audio cues, eight discoveries, both versions of every game, pause, retry, wins, losses, 100 steering rounds and 64,000 random input steps. |
| Audio | Stereo-to-mono limits and 12,582,912 ordered samples through the real queue with concurrent readers and writers. |
| QR and phone | 100 Wi-Fi code pairs, test WAV structure, sample mixing, clipping and packaging. Two native LCD test images were also decoded independently with ZXing. |
| Preview | 144 native and WASM framebuffers, effect samples and state readings compared byte for byte. |
| Installer | Real esptool high-level flashing and verification against RAM-backed 16 MiB storage. Rejects wrong chip, capacity, protection state or corrupted files. Exercises backup resume, interrupted install, restore and backup retention. No physical USB traffic. |
| Delivery | Local documentation links, launcher modes, PDF page counts, edge winding of the 11 STL files, STEP solid counts, both 3MF inventories and the artwork inside the USDZ file. |

`npm run test:phone` starts a loopback receiver at `http://127.0.0.1:8414`. Press **Play a test sound**. The page synthesizes a three-second 44.1 kHz stereo WAV and goes through the same file decoder and transport as a picked song. The simulated sink received exactly 144,000 mono samples at 48 kHz. The test server discards all packets. A generated sweep WAV is also available in `.build/` for manual file-picker checks. The automated file picker was blocked by the Chrome extension’s local-file setting, so a user-selected file still needs a manual check.

## Chip emulation

On the prepared Mac, `npm run test:boot` works offline using `.local/qemu/bin/qemu-system-xtensa`. The local emulator is excluded from Git. On a fresh checkout, install [Espressif’s QEMU fork](https://github.com/espressif/esp-toolchain-docs/blob/main/qemu/esp32s3/README.md) in an activated ESP-IDF environment. The tested Xtensa emulator was `esp_develop_9.2.2_20250817`. Set `QEMU` to override the executable path.

```sh
python "$IDF_PATH/tools/idf_tools.py" install qemu-xtensa
source "$IDF_PATH/export.sh"
npm run test:boot
```

Three cold boots load the checked-in image, with a 16 MiB flash file and 8 MiB octal PSRAM. The test checks memory, the CRC32 of the first rendered RGB565 image against WASM and that the flash file is unchanged. It ends just before the display controller is needed. QEMU disables its watchdog for this check, following ESP-IDF’s invocation. The product keeps brownout detection and its normal watchdog configuration. The [emulated peripheral list](https://github.com/espressif/esp-toolchain-docs/blob/main/qemu/README.md) excludes general SPI, I²C, I²S and Wi-Fi. Real boot timing, USB enumeration, physical audio, touchscreen alignment, heat, power loss and printed fit remain hardware tests.

### Run the controllers together

With the same ESP-IDF and QEMU environment, run `python tests/rig.py` from the project root. The [test builder](../tests/rig.py) copies the sources to `.build/rig` and links [stand-ins for the unsupported peripherals](../tests/rig.cpp) into that copy. The packaged firmware and production CMake targets stay separate. Never flash this test build.

- The display test inspects all 63 control writes, QSPI flags, address windows, DMA memory and buffer lifetimes. It reconstructs the first displayed frame from 30 big-endian strips and checks its CRC32 against `75ede1aa`.
- The test injects 32 touches into the simulated I²C registers, including contacts outside slot zero. FreeRTOS runs the real touch reader, event queue, game loop and audio mixer. The test checks corners, gesture responses, both scenes and short and long BOOT releases.
- The ESP-IDF HTTP server and lwIP run inside QEMU. A local client loads the actual phone page and verifies that a request from the wrong origin is refused. Two 400 responses in this log are expected. The test plays audio, switches to USB, checks stereo downmix and mute through USB callbacks, then restarts Wi-Fi mode.
- During a steering game the client sends 30 blocks of 4,096 samples and one of 239 samples on one connection. It checks that all **123,119** samples reach the simulated I²S output. It also checks that the emulated flash stays unchanged. The test uses no radio or actual USB host. Timing in QEMU is unsuitable for estimating real FPS or network performance.

The original test occasionally stalled while fetching the player page. The server now lets TCP combine its many small HTTP header writes on the initial page, then requests prompt delivery of each audio acknowledgement. The same source-switching test completed 15 consecutive runs after that change.

## Hardware acceptance

1. Compare the actual module with the [drawing](https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf) and run the factory demo first if desired. Test the board before putting it into the case.
2. Back up and install as described [in the quick start](../Start%20Here.pdf). Disconnect for five seconds after verification and boot without holding BOOT.
3. Check the image, four corners, orientation, touch drag, brightness and speaker. Try both apps’ landmarks and games.
4. Send a Wi-Fi test sweep with the phone, stop Wi-Fi, then test USB playback from the Mac at a low volume. Verify that the controls respond during audio.
5. With flashing complete, power-cycle during normal use. Expect Rocky, default settings and empty logs. Check the case fit samples before printing or assembling the final housing.

## Dependencies and attribution

- Artwork methods and references are in [art.md](art.md). Kalam and Atkinson Hyperlegible are included with their [font licenses](../fonts/).
- [Project Nayuki QR Code generator v1.8.0](https://github.com/nayuki/QR-Code-generator/tree/v1.8.0/c) is vendored unchanged in [firmware/main/qr](../firmware/main/qr/). Each file contains the MIT license and copyright.
- [Espressif ESP-IDF](https://github.com/espressif/esp-idf/tree/v5.5.4) and [USB Device UAC 1.3.2](https://components.espressif.com/components/espressif/usb_device_uac/versions/1.3.2) use [Apache 2.0](notices/Apache-2.0.txt). See the accompanying [TinyUSB](notices/TinyUSB.txt), [lwIP](notices/lwIP.txt) and [FreeRTOS](notices/FreeRTOS.md) notices.
- The optional guide generation scripts use ReportLab 4.4.9 and macOS supplemental fonts. The LCD proofs come from [tests/sheets.cpp](../tests/sheets.cpp). The PDFs and artwork are already built.
