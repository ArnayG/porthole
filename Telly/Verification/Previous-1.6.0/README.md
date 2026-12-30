# Telly 1.6.0 verification

[Use the radio](../../Source/docs/radio.md) · [Watch the walkthrough](Radio-favorites.mp4) · [Try the offline preview](Preview-1.6.0.html)

## Installed on the TV

The app was updated at 0x010000 on the designated 16 MiB ESP32-S3. The installer verified the incoming release against a second local build and the outgoing firmware against the previous release. The writes ended before the speech model at 0x610000. The partition map, settings, voice templates, message slots and Wi-Fi storage were outside the write range. The earlier Porthole and factory backups verified before and after installation.

The USB tool reported a successful flash comparison. The installer checked the image ranges on the device again, including the bootloader, partition table, application and speech model. A separate reset repeated the comparison.

| Startup log | Speech ready | Frames at last check | Voice preference | First-frame CRC |
| --- | ---: | ---: | --- | --- |
| [Install](board-install-10045ae5.log) | 12.2 s | 468 | Off | [929b2033 at 766 ms](First-frame.png) |
| [Independent reset](board-restart-10045ae5.log) | 11.8 s | 458 | Off | [929b2033 at 766 ms](First-frame-restart.png) |

The panel, touch controller, codec and local storage initialized on each start. The startup checks used synthetic input for wake, timer and radio echo cancellation. The renderer uses the board clock for the initial snow and greeting animation. Each linked frame was rendered locally at the matching millisecond and checked against the board’s CRC in both builds using [the frame test](boot_frame.cpp). No room recording, network credentials or personal recordings went into these files.

## Radio tests

- **Tuning.** All 60 station IDs, 15 genre pages, guide navigation, direction and wrap, cancelled gestures, tapping a star versus swiping over it, panel rotation, noisy contacts and stale packet rejection passed. The tests also exercised station IDs above 31, session rollover and a sleep deadline across retunes. See [native tests](native-telly-final.log) and [clean build tests](native-clean.log).
- **Favorites.** Every star can be added and removed. Fault injection covered failed writes, commits and readback, and 10,000 idle updates without extra writes. Real ESP-IDF NVS in the [S3 emulator](emulator.log) and [clean emulator](emulator-clean.log) retained station IDs 0 and 59 across restarts. The dial came back on station 60 with playback off. Both runs finished ten boots with emulated peripherals, a local MP3 speech fixture and simulated network connections.
- **Playback.** The [decoder](decoder.log) passed seven input combinations, including stereo 128 and 160 kbps, fragmented packets, ICY metadata and playback interruption. The emulator processed a synthetic command to stop radio while receiving simulated audio on station 60. The on-board echo probe is a separate check.
- **Preview.** The [offline browser tests](browser.log) and [clean version](browser-clean.log) verified all 60 swipes, genre changes, filtered navigation and simulated power cycles in the same tab. The preview, 95 published screen captures and production images were identical across builds.
- **Availability.** [Station checks](stations.md) tested 60 primary URLs and 23 alternate URLs with HTTPS HEAD. One server, KZSU, rejects that method. Its status advertised an active MP3 mount. Live station audio and physical swiping on the glass still need a hands-on check. There was no live listening or acoustic room test.

## Storage and recovery

The [layout](layout.json) reports **9,349,312 bytes** (8.92 MiB) of firmware, including **6,271,904 bytes** in the 6 MiB application partition, leaving 19,552 bytes there. The stars use one eight-byte value in settings, plus NVS metadata. The station directory stores no broadcast audio. An interrupted firmware write requires recovery. An interrupted settings write may lose the last change.

Both builds produced the same blank release, SHA-256 `10045ae5d90cad8bc7912acdf7551033cccb4b0c24b364dcec2d60455779c55c`. [Image checks](package-telly-final.log) rejected 26 damaged or incorrectly sized packages. [Recovery tests](recovery.log) checked the upgrade from 1.5.1 and nine earlier releases with synthetic settings and message data. [Build and test instructions](../../Source/BUILD.md) cover the offline and S3 test procedures. [The previous verification record](../Previous-1.5.1/README.md) remains available.
