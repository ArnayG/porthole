# Telly 1.8.0 verification

[Use the radio](../Source/docs/radio.md) · [Watch the walkthrough](../Character/Now-playing.mp4) · [Try the offline preview](../Preview.html)

## Installed on the TV

The app was updated at 0x010000 on the designated 16 MiB ESP32-S3. The installer verified the incoming release against a second local build and the outgoing firmware against the previous release. The writes ended before the speech model at 0x610000. After the new app verified, the installer separately erased and verified both 24 KiB preference stores, including wake learning, radio selections, network credentials and location overrides. Both message slots were already blank. The install preserved the partition table and model. The earlier Porthole and factory backups verified before and after installation.

The USB tool reported a successful flash comparison. The installer checked the image ranges on the device again, including the bootloader, partition table, application and speech model. A separate reset repeated the comparison.

| Startup log | Speech ready | Frames at last check | Voice preference | First-frame CRC |
| --- | ---: | ---: | --- | --- |
| [Install](board-install-1c12c3ef.log) | 9.4 s | 483 | Off | [d995c14c at 0 ms](First-frame.png) |
| [Independent reset](board-restart-1c12c3ef.log) | 9.4 s | 488 | Off | [d995c14c at 0 ms](First-frame-restart.png) |

The panel, touch controller, codec and local storage initialized on each start. The startup checks used synthetic input for wake, timer and radio echo cancellation. The gift was still queued after the second start, with automatic Pacific time, microphone off and no network connection. The user can finish setup at first use. Each linked frame was reproduced at the start of the welcome animation and checked against the board’s CRC in both builds using [the frame test](boot_frame.cpp). No room recording, network credentials or personal recordings went into these files.

## Unwrapping and replay

The [opening](../Character/Christmas.mp4) runs directly from the firmware artwork and voice bank. [Native tests](native-telly-final.log) exercised a power cut during the tour, skip, cancel, replay and write failures. The [first](emulator.log) and [independent](emulator-clean.log) ESP32-S3 emulations each began on the greeting, replayed it on the third boot after selecting Gift Mode, and skipped it on the other eight boots. They verified controls, the saved dial, favorites and a mock network across that replay. The simulated codec did not enable microphone input during the greetings.

[Browser tests](browser.log) checked the first frame, speech timing, four pages and gift re-arming. Both changes of Pacific time in 2026 passed boundary checks. No live campus login, real station playback or human speech was used for this release verification.

## Now Playing

The [radio dial](../Screens/Now-playing.png), [clock](../Screens/Now-home.png) and [large view](../Screens/Now-wrap.png) use fictional credits in the screenshots and [silent walkthrough](../Character/Now-playing.mp4). Tap a title on the dial or clock to see the large type.

The [station audit](stations.md) found 32 music stations advertising inline metadata and 24 others with JSON feeds. The firmware parser received artist and title from all [24 text feeds](metadata.log). Station timing and field conventions vary. The checks requested no live music.

The [decoder tests](decoder.log) used synthetic speech to compare every output sample with and without metadata. The two changes and explicit clear reached identical playback positions at all four fragment sizes in seven encodings. The maximum metadata block was checked at all 4,109 split positions. The host tests also checked invalid fields, 6,500 randomized inputs, accents and packet counter rollover.

The [layout check](layout_test.cpp) compared all 60 stations on the clock, dial and enlarged screen at five different scroll positions. Maximum-length text and accents changed [only the intended pixels](layout.log) in all 900 comparisons.

Both [emulator runs](emulator.log) exercised ICY and separate replies during synthetic playback, then confirmed that a simulated voice command closed the large view and cleared the song. The first attempt sampled a wake lesson too early under concurrent build load. The test harness now waits for the actual completion state within the unchanged 5.6-second device limit. Tests on the physical board covered firmware integrity, startup and synthetic sound probes. Displaying credits during real station playback still needs a hands-on check.

## Radio tests

- **Tuning** All 60 station IDs, 15 genre pages, guide navigation, direction and wrap, cancelled gestures, tapping a star versus swiping over it, panel rotation, noisy contacts and stale packet rejection passed. The tests also exercised station IDs above 31, session rollover and a sleep deadline across retunes. See [native tests](native-telly-final.log) and [clean build tests](native-clean.log).
- **Favorites** Every star can be added and removed. Fault injection covered failed writes, commits and readback, and 10,000 idle updates without extra writes. Real ESP-IDF NVS in the [S3 emulator](emulator.log) and [clean emulator](emulator-clean.log) retained station IDs 0 and 59 across restarts. The dial came back on station 60 with playback off. Both runs finished ten boots with emulated peripherals, a local MP3 speech fixture and simulated network connections.
- **Playback** The [decoder](decoder.log) passed seven input combinations, including stereo 128 and 160 kbps, fragmented packets, ICY metadata and playback interruption. The emulator processed a synthetic command to stop radio while receiving simulated audio on station 60. The on-board echo probe is a separate check.
- **Preview** The [offline browser tests](browser.log) and [clean version](browser-clean.log) verified all 60 swipes, genre changes, filtered navigation and simulated power cycles in the same tab. The preview, 104 published screen captures and production images were identical across builds.
- **Availability** [Station checks](stations.md) tested 60 primary URLs and 23 alternate URLs with HTTPS HEAD. One server, KZSU, rejects that method. Live station audio and physical swiping on the glass still need a hands-on check. There was no live listening or acoustic room test.

## Storage and recovery

The [layout](../Firmware/layout.json) reports **9,354,992 bytes** (8.92 MiB) of firmware, including **6,277,584 bytes** in the 6 MiB application partition, leaving 13,872 bytes there. The stars use one eight-byte value in settings, plus NVS metadata. The station directory stores no broadcast audio. An interrupted firmware write requires recovery. An interrupted settings write may lose the last change.

Both builds produced the same blank release, SHA-256 `1c12c3ef8401d7e0ebd829296297970267a9c57328fa5e7095e41a6d73c48543`. [Image checks](package-telly-final.log) rejected 26 damaged or incorrectly sized packages. [Recovery tests](recovery.log) checked the upgrade from 1.7.0 and eleven earlier releases with synthetic settings and message data. [Build and test instructions](../Source/BUILD.md) cover the offline and S3 test procedures. [The previous verification record](Previous-1.7.0/README.md) remains available.
