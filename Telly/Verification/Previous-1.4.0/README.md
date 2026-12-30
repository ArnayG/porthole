# Telly 1.4.0 verification

[Watch the tour](../../Character/Telly-1.4.mp4) · [Try the preview](Preview-1.4.html) · [Read the controls](../../README.md)

## On the TV

The installer checked the USB identity, chip, firmware sections and both original backup digests. It wrote the application and cleared the remaining tail of the preceding test app. The bootloader, table, speech models, settings, network partition and note area stayed outside the write range. Readback verified the new contents. All four executable and model sections matched again before the independent restart.

| ESP32-S3 check | [First boot](board-install-4339721a.log) | [Second boot](board-restart-4339721a.log) |
| --- | ---: | ---: |
| Displayed frames reported at 36 seconds | 468 | 471 |
| First paint | 37.227 ms | 37.226 ms |
| First display transfer | 17.287 ms | 17.286 ms |
| First display buffer CRC32 | f21b517f | f21b517f |
| Compiled English phrases | 299 | 299 |
| Registration errors | 0 | 0 |
| Microphone input at each status check | Off | Off |

Both runs reported a 16 MiB flash chip, 8 MiB PSRAM, five-slot touch controller, 480 × 320 display, initialized audio codec, accessible settings and note storage, and Wi-Fi connectivity. The slide buffer and short-command matcher were active. No boot loop or watchdog fault appeared. These were USB resets. We did not physically disconnect power to test them.

![First frame reproduced on the Mac](First-frame.png)

The first panel image matched the rendering at 765 ms in the startup sequence. The frame checksum covers the in-memory pixels headed to the panel. The screen transfer time does not include drawing a new destination page. Intermediate animation frames reuse the existing two pages.

## What the voice tests measure

- The [final on-chip command experiment](../Speech-check.md) decoded and recognized all 30 short synthetic examples on a diagnostic build. The release skips that extra startup work. Both production boots independently passed the silent wake and 180-second command probes.
- The [native results](native-telly-final.log) include two older, distinct sets. The first saved only fragments of development model output. Replaying those fragments alone gave 47 correct, five inconclusive and one wrong result, where a 150-second timer was cut to 30. That motivated keeping the earlier words of a compound duration. The later combined decision test got 48 of 49 correct and requested one repeat. The last chip run recognized the 150-second request correctly.
- A separate parser check covered every whole-second duration between one second and 24 hours in plain English and model phonemes. A one-second timer and a one-day timer both use the real countdown path. The parser check assumes the words reached it correctly.
- The [two-take wake exercise](practice.log) used five computer voices and held-out variations. Similar phrases occasionally matched. Start with High sensitivity. Use Normal if Telly wakes by mistake. A cheek tap when voice is enabled bypasses the wake word.
- No test recorded the room. This work cannot measure speech recognition for a specific person, microphone distance or speaker feedback from rain.

## Other checks

- [Native suite](native-telly-final.log) and [clean repeat](native-clean.log) used address and undefined-behavior sanitizers. They exercised 26 pages, all six games, hints from every reachable lake tile, interruptions by timers, typed and spoken duration handling, all 959 page positions in both display orientations, canceled gestures, voice state changes, interrupted note saves and deletions.
- [First emulator run](emulator.log) and [clean repeat](emulator-clean.log) each booted four times. They used virtual flash, scripted touches, generated speech and simulated network replies. This enabled tests of wake practice, save and erase, weather, campus setup, notes, games and radio without accessing local accounts. The emulator initializes the recognizer but cannot run the optimized speech inference instructions.
- [Decoder checks](decoder.log) compared five MP3 formats from 16 to 48 kHz with FFmpeg using synthetic speech. Emulation sent a 44.1 kHz stereo clip through the radio worker, converter and 16 kHz speaker path. The test covered sleep and stop with microphone input off. Live playback from an actual station through the installed speaker remains unverified.
- [Preview suite](browser.log) and [clean repeat](browser-clean.log) verified the bundled program and assets. A real browser also exercised the form, a mixed duration of 1 hour 2 minutes 35 seconds, stopping, breathing, rain, the games menu and voice lockout on the simulated radio. The 390-pixel layout opened successfully. The preview does not request the browser microphone.
- [Tour check](tour.log) produced matching video and audio across two builds. The [paw check](paws-video.log) kept both paws visible through 216 frames of the talking sequence with no extra forearm. [Paw study](../Paw-frames.png) and [contact tests](paw-contact.log) document the retained artwork.
- [Package validation](package-telly-final.log) rejected 26 damaged or incorrectly sized images. [Recovery simulation](recovery.log) exercised replacements from seven earlier images, protected private sectors, and rejected four unknown layouts or damage combinations. Independent production builds matched byte for byte. Both original recovery commands were checked in dry-run mode.
- Live radio access, campus enrollment, physical tap feel and acoustics in the printed case depend on the actual environment. The [hardware notes](../../Source/docs/hardware.md) and the [user guide](../../README.md) cover setup.

Previous release logs are in [Previous 1.3.2](../Previous-1.3.2/).
