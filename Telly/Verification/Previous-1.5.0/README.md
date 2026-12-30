# Telly 1.5.0 verification

[Try the offline TV](Preview-1.5.html) · [Watch the radio demo](../../Character/Radio-stop.mp4) · [Read the controls](../../README.md)

## On this TV

The updater checked the board identity, the previous Telly 1.4.0 release and both original backups. It wrote the app partition only, checked the written bytes and verified the four firmware sections again on a separate reset. The bootloader, partition table, ESP-SR models, personal wake patterns, preferences, recordings and network settings carry forward. The microphone starts off.

| Startup log | Last health report | Frames | Radio processing time / sample duration | First-frame CRC |
| --- | ---: | ---: | ---: | --- |
| [After installation](board-install-8c654418.log) | 36 s | 470 | 1948ms/4250ms | dc1eaf02 |
| [After the independent reset](board-restart-8c654418.log) | 36 s | 463 | 3516ms/4250ms | dc1eaf02 |

Both starts initialized the LCD, capacitive touch, codec, storage, page transitions and all 299 speech phrases. In both logs, every health report shows rx=0. The silent ESP-SR test recognized the wake phrase and a three-minute timer. The radio test fed a generated voice through a simulated echo path with a 4 ms delay plus a weaker reflection, then added “Hey Telly stop radio” from a second synthetic voice. The on-chip echo canceller and keyword detector reported a wake, a stop and zero triggers in the lead-in. Both starts produced the same first-frame checksum as the renderer. The test has no microphone or speaker output and cannot issue a command.

**Limits.** No real room audio was captured, and no live station was opened during testing. Recognition from your seat depends on volume, voice, distance, the enclosure and other sounds. If a single breath fails, say “Hi, Telly”, wait for the paw, then say “stop radio”. Tap Stop on Home for an immediate fallback. Network access, redirects and stream formats can change at the broadcaster.

## Replaying synthetic voices

Four computer voices outside the training and development groups read four versions of the request, other instructions and ordinary phrases. The table counts the radio detector’s final stop actions. The first column is the relative amplitude of the competing voice. The mixed run adds reflections and noise. These trials exercise only the radio keyword path. The TV also has its normal wake and command recognizers.

| Competing level | Stop requests detected | Stops on 24 other commands | Stops on 64 ordinary lines | Stops on 40 similar commands |
| --- | ---: | ---: | ---: | ---: |
| 0.0 | 15/16 | 0/24 | 0/64 | 2/40 |
| 0.17 | 13/16 | 0/24 | 0/64 | 1/40 |

The [per-phrase report](radio-voice.log) lists deviations by synthetic clip. Numbers in brackets on individual lines are the two short-window margins. A summary contains sample count, wake detections, stop detections and complete actions, in that order. Similar-sounding “start radio” and “stop radio” can be confused while a station is already playing. The dedicated classifier is inactive when radio is off.

The [playback test](radio-playback.log) repeats each of the same requests at eight time offsets, simulating the volume drop after the detector wakes. The offsets test timing and are not extra voices. A 76-second sequence of 64 unrelated phrases opened one wake window at each sensitivity setting and never triggered a stop. The [startup clip test](radio-levels.log) exercises 24 timing and level combinations and silence.

| Competing level | Stop requests detected | Unintended stops on other commands |
| --- | ---: | ---: |
| 0 | 128/128 | 0/192 |
| 0.17 | 124/128 | 0/192 |
| 0.3 | 118/128 | 1/192 |

[Build instructions and reproduction steps](../../Source/BUILD.md) · [Earlier timer speech checks](../Speech-check.md)

## Software and storage checks

- The two ESP-IDF builds matched byte for byte. [Package](package-telly-final.log) and [recovery tests](recovery.log) covered altered images, interrupted repairs and data-preserving upgrades from eight earlier releases. The 6 MiB app partition has 19,808 bytes free. The combined payload occupies 9,349,056 of 16,777,216 bytes. The [layout](layout.json) shows reserved regions. The padded installer has blank private areas. Its SHA-256 is 8c654418e5e3b70e4dd085439d7f569ad7d6f88c7e51df4d253c22da727b3c30.
- [Native checks](native-telly-final.log) and [independent repeat](native-clean.log) include radio controls, a still-running timer after Stop, station wrap, sleep timing, mixer ramps, local storage, six games and touch. The two renderers matched for 87 exported scenes, including [Home](../../Screens/Home-air-voice.png) and the [tuner](../../Screens/Radio-voice.png). [First frame](First-frame.png) is a software render of startup at a fixed time.
- [Four emulated boots](emulator.log) and [four in the second build](emulator-clean.log) use simulated hardware. An MP3 of generated speech drives stereo output, then synthetic mic input stops an active stream. The tests check opt-in, mute and saved station preference. The emulator stubs the ESP-SR kernels and echo cancellation. [MP3 tests](decoder.log) compare decoding and resampling against FFmpeg for five input formats.
- The [offline preview](browser.log) and [second build](browser-clean.log) exercise the WebAssembly renderer, mixed sound, radio wake and stop, touch and games. In the browser, Radio opened from Home and kept a 15-minute sleep timer through a switch from KQED to WNYC. Tapping **Stop WNYC** on Home cleared the station indicator. The [walkthrough](tour.log) and [paw test](paws-video.log) use the same drawing code. [Wake training tests](practice.log) use generated clips only.

[Previous verification report and 1.4 preview](../Previous-1.4.0/README.md)
