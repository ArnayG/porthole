# Telly 1.5.1 verification

[Voice controls](../../README.md) · [Try Restart TV in the preview](Preview-1.5.1.html) · [Voice screen](../../Screens/Voice-off.png)

## What changed

Telly remembers a deliberate **Enable voice** until you turn it off, including across unplugs. A new install or an upgrade from 1.5.0 starts off. Volume, saved Wi-Fi, recordings and the learned wake phrase are separate settings.

## Tests on the TV

The USB helper verified the board identity, the 1.5.0 firmware and both private backups. It replaced only the application, read back the written image, and checked all four firmware sections again before a second startup. No personal data was read into the distribution. The two starts below checked the upgrade default. I left the physical microphone off throughout. The saved-on path was tested in the emulated ESP32-S3 using synthetic input.

| Startup log | Speech ready | Frames at last check | Microphone | First-frame CRC |
| --- | ---: | ---: | --- | --- |
| [Install](board-install-eda1af55.log) | 11.8 s | 467 | Off | dc1eaf02 |
| [Independent reset](board-restart-eda1af55.log) | 11.8 s | 462 | Off | dc1eaf02 |

Both starts reported working display, touch, codec, message storage and the local 299-phrase recognizer. The [first frame](First-frame.png) matched the software renderer. All input reports showed the microphone off. The built-in timer and radio echo tests passed using internally generated samples with no live station or room audio.

## Power-cycle tests

[Ten emulated starts](emulator.log) and [ten from an independent build](emulator-clean.log) exercised the production settings code and ESP-IDF NVS. Each new emulator process booted from the flash image left by the previous process. QEMU uses a simulated codec, button, network and touchscreen. The speech kernels and echo processing are stubbed in this rig. The mute command is injected at the recognized-command boundary.

- A blank device stays quiet. Recording a message never grants ongoing permission. Wrapping a gift clears permission and the next boot leaves the input off.
- The TV saved Enable voice before the ordinary settings delay. The next boot waited for the models and started synthetic input without tapping the screen. A temporary pause on the network page preserved that choice through another restart.
- The spoken mute action, one-second BOOT hold and Turn mic off each kept the input and ADC off on the following boot. A malformed opt-in value also left the device quiet.

[Native tests](native-telly-final.log) and the [independent repeat](native-clean.log) exercised all 256 byte values, missing and unreadable settings, failed saves, an interrupted gift wrap and mute retry. Ten thousand idle updates made no additional voice preference writes. The [WebAssembly checks](browser.log) and [second run](browser-clean.log) verified that explicit choices survive Restart TV and sample commands never grant continuing permission. Both builds produced identical preview files, 87 rendered screens and the same firmware.

## Storage and recovery

The [distribution](layout.json) contains 9,349,712 bytes of firmware, including a 6,272,304-byte app. This change adds 656 bytes to the previous application. The existing 6 MiB application partition has 19,152 bytes left. The padded 16 MiB installer uses blank owner-data areas. The SHA-256 digest is eda1af55a0e4728b3738dcae940c148cde66cf38a4fe72e5dea810da65739610.

[Package validation](package-telly-final.log) · [Repairs and upgrades from nine older releases](recovery.log) · [Radio decoder](decoder.log) · [Build guide](../../Source/BUILD.md) · [Previous radio and recognition checks](../Previous-1.5.0/README.md)
