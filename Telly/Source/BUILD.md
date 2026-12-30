# Rebuilding Telly · Willow firmware 1.8.0

The [user guide](../README.md) covers normal use and the Mac installer. This folder contains source code plus all pre-rendered resources required by the ESP32. The [hardware notes](docs/hardware.md) identify the pins and panel. No Wi-Fi credentials, hardware identifiers, personal audio or private flash dumps are needed to build.

## Build a blank distribution

Use a writable copy of this Source directory for development. Keep the signed-off distribution and backup separate from new builds. Source the ESP-IDF 5.5.4 environment for ESP32-S3 on a Mac with Python 3.12, CMake and Ninja. ESP-IDF downloads pinned components on the first build if they are absent from its cache.

```sh
idf.py build
idf.py size
python -I -B tools/package.py build
python -I -B tools/package.py check
python -I -B tests/check-package.py
python -I -B tests/check-repair.py
```

The CMake project selects ESP32-S3 and enables reproducible builds. The component lock pins ESP-SR 2.3.0, ESP-DSP 1.7.0 and dl_fft 0.2.0. The production distribution contains only the ESP bootloader, table, application and speech models. The model image must be present at `0x610000`. Never install the test images under checks. The package checker rejects test builds and non-empty user partitions.

The 16 MiB blank image contains no owner data. Its SHA-256 is `1c12c3ef8401d7e0ebd829296297970267a9c57328fa5e7095e41a6d73c48543`. A build in an independent source tree produced these same bytes. Rebuilding modified code will change the hash. The personal recovery launcher checks against the shipped image and original board and does not install an arbitrary development build.

| Start | Region | Reserved size |
| --- | --- | ---: |
| 0x000000 | Bootloader area | 32 KiB |
| 0x008000 | Partition table | 4 KiB |
| 0x009000 | Preferences and optional wake pattern | 24 KiB |
| 0x00f000 | PHY | 4 KiB |
| 0x010000 | App | 6 MiB |
| 0x610000 | ESP-SR models | 7 MiB |
| 0xd10000 | Message slots | 2 MiB |
| 0xf10000 | Remembered network and location | 24 KiB |

## Startup and location

[The Christmas scene](main/welcome.inc) reuses the cub and draws the box, bow and snow with the panel primitives. [The state machine](main/world.cpp) advances to four untimed pages. The greeting uses just the first sentence of the offline welcome. The local recorder stays independent. A missing `gift_boot` byte or value 1 in the settings namespace opens the present. Exit writes 0. Only the explicit Settings control re-arms it. An interrupted tour leaves the byte alone. Settings changes pending their normal write delay flush on the Gift Mode action.

[Pacific time](main/region.hpp) uses the second Sunday in March and first Sunday in November even if the forecast server is down. Palo Alto is the initial city for new network profiles. Network time supplies the date after power loss. A manually entered clock remains usable if connection fails.

The [CMake file](CMakeLists.txt) favors small code in selected setup, storage and protocol components. The real-time renderer, audio, radio decoder and recognition path keep their speed settings. The app partition and other offsets are unchanged.

Run `/bin/sh tests/christmas_demo.sh` for a 25.5 second [walkthrough](../Character/Christmas.mp4) with synchronized audio. The radio demos use the same renderer with fictional credits and no network. The [preferences tests](tests/preferences.cpp) cover abrupt interruption, re-arming, cancellation, failed commits and unchanged preferences. Two ten-start S3 emulation runs check the initial gift, a replay with a saved network and favorites, and subsequent normal startups.

## Test screens and behavior

From this directory with ESP-IDF active, use a C++17 compiler with AddressSanitizer and UndefinedBehaviorSanitizer, ffmpeg, Node.js, and Python 3.12. Install the Python package `ziglang==0.14.1` in the environment used for tools/preview.py. The browser needs none of those development tools after the HTML is built.

```sh
/bin/sh tests/native.sh tests/fixtures/lookup.json tests/fixtures/forecast.json
/bin/sh tests/screens.sh
/bin/sh tests/listen.sh
/bin/sh tests/broadcast.sh
/bin/sh tests/film.sh
/bin/sh tests/winter_demo.sh
python -I -B tests/forearms.py checks/Telly-talk.mp4
python -I -B tools/prompts.py
python -I -B tools/preview.py
node tests/preview.cjs
```

The film check produces [Telly’s spoken demonstration](../Character/Telly.mp4) as `checks/Telly-talk.mp4` directly from the C++ renderer and mixer. It skips the wait for a study timer and uses an example report. No camera, microphone, speaker or browser is needed to produce the file.

The [1.6 tour](../Character/Telly-1.6.mp4) uses the active screen code in tests/winter_demo.cpp. It drives a fixed sequence of requests, advances the clock every 20 ms and supplies a local spoken bulletin plus a synthetic stop request. [The first eight seconds](../Character/Radio-stop.mp4) show the single-utterance command. It runs the real mixer for Telly’s responses. The movie’s 50 samples per second describe the export cadence. The physical panel sends frames as they become ready.

Open **Preview.html** in Safari or Chrome. All code and sound are embedded. The page uses the same C++ renderer, world state, games and mixer as the panel. The host supplies a demo clock, example weather, a mock Wi-Fi connection and synthetic audio in place of microphone access. **Sound off** controls browser audio permission. The volume level itself lives inside the on-screen gear and the tuner. The typed command field runs the English grammar and command handlers. **Stop by voice** also runs the radio detector on embedded synthetic input. It has no room model or microphone access. The browser demo cannot measure acoustic recognition. Its station controls are simulated.

With Espressif's ESP32-S3-capable QEMU installed, place `qemu-system-xtensa` on PATH or set `QEMU` to its absolute path. Copy `tests/fixtures/*.json` into `checks/` before running `python tests/rig.py`. This builds a separate ten-boot test in checks/qemu. It runs both emulated cores through a single TCG thread to avoid a host crash seen during flash mapping on macOS. It uses virtual flash, scripted touch and audio, and mock radio, clock and HTTP responses. It checks flash boundaries after each boot. The CPU emulator cannot run the optimized ESP-SR inference kernel, so the rig checks model startup and vocabulary. The personal matcher uses the real code and synthetic audio in the emulator. The rig injects clean synthetic speech in place of echo cancellation and stubs the WakeNet and MultiNet inference kernels. Its command gate, radio keyword detector, stereo conversion, speaker reference, queueing, media pipeline and application state run in C++. The physical board tests its own ESP-SR models and echo cancellation separately. The rig never connects to a real radio or audio source.

## Radio guide

[See the channel list](docs/radio.md). The guide and the dial share the [catalog](main/stations.hpp). The station ID is also the bit position of the star in the `radio_stars` NVS value. Keep the order stable when replacing a broken address. Migrating stored IDs is necessary if stations move. The existing `preset` holds the last station ID. It keeps the original 0, 1 and 2 for KQED, NPR and WNYC. No NVS or partition migration is needed for this update.

[World](main/world.cpp) handles horizontal motion once on release. It rejects vertical drags, drift under 42 pixels, interrupted contacts and contacts starting in the header or volume row. [The renderer](main/radio_paint.inc) draws the dial, star and pages. [The display compositor](main/slide.hpp) animates page changes with the same two buffers as the rest of the app.

A six-bit station ID and 23-bit session counter fit in a 29-bit packet tag. The three remaining bits hold status. Retuning invalidates old packets immediately and preserves the sleep deadline. The receiver waits 195 ms after a change to avoid opening a connection for every swipe. On its second attempt a SomaFM channel can use the alternate host listed by the broadcaster. The receiver accepts HTTPS MP3 with a valid certificate and no redirect.

The [native tests](tests/native.cpp) cover all station IDs, guide pages, filtered commands, simulated panel contacts in both orientations, late releases, sleep, URL selection and session rollover. [Storage tests](tests/preferences.cpp) cover failed reads, writes, commits and verification. [The browser tests](tests/preview.cjs) run the offline preview and restart it. Run `/bin/sh tests/radio_demo.sh` for the [silent walkthrough](../Character/Radio-favorites.mp4). The white touch marker appears only in that recording.

## Song information

The [stream client](main/broadcast.cpp) requests ICY metadata on the selected HTTPS connection. [The decoder](main/stream_audio.hpp) removes the length byte and each block of up to 4,080 bytes before handing audio to minimp3. It records changes at byte offsets and tags them with the audio queue position. The UI consumes a change when the corresponding 10 ms packet reaches playback. The bounded queues have eight positions each. The I2S task never processes title text. A zero-length block means unchanged. An explicit empty title clears the display.

[The text decoder](main/track.cpp) handles common ICY title and artist keys, a combined artist – title, HTML escapes, Unicode punctuation and Western single-byte text. The screen reserves 128 one-byte characters for song and 96 for artist. [The tuner](main/stations.hpp) keeps these fields in RAM. It discards stale station sessions and gives complete in-stream credits priority. During playback, [the existing network worker](main/net.cpp) may fetch bounded JSON for the catalog entries recognized by [songURL and songInfo](main/weather.cpp). The URL comes entirely from the firmware. The decoder never follows links supplied by track fields. The UI holds no listening history. No microphone is required.

`/bin/sh tests/broadcast.sh` uses synthetic speech in seven MP3 encodings and verifies identical PCM and change positions across packet splits. [The host tests](tests/weather.cpp) cover each feed address plus truncation, freshness, station mismatch and blank titles. [The optional feed checker](tests/feedcheck.cpp) accepts the zero-based station ID and a local JSON object on standard input. Build it with the same compiler invocation as the weather test, substituting `tests/feedcheck.cpp` and `checks/feedcheck` for its test file and output name. It returns only pass status and byte count.

[The silent display recording](../Character/Now-playing.mp4) is generated by `/bin/sh tests/track_demo.sh` using example text and simulated touches. [The offline preview](../Preview.html) uses the same renderer and simulated metadata. Its sample names change every 16.5 seconds. Its audio demo remains a local spoken bulletin. The S3 test rig injects inline metadata and a simulated broadcaster response, then checks clearing and the voice stop path. None of these tests streams music.

## Voice on power-up

[Voice settings](main/preferences.cpp) use a single NVS byte named `voice_auto` in the willow namespace. Only the explicitly saved value 0xA5 grants permission. Missing, unknown or unreadable values start off. No partition migration is necessary. Tapping Enable voice requests a commit and readback on the same UI pass, before the confirmation is painted. Mute erases the key and verifies its absence. An error is shown if persistence fails. Preferences do not store speech samples.

The audio input starts off. [Startup](main/main.cpp) restores the choice only with working touch and audio. The [audio loop](main/audio.cpp) waits for recognition readiness and keeps its existing privacy gates. Setup, playback of private messages and short recording sessions do not change the choice. A wrapped gift starts with voice off. A BOOT hold and the touch or spoken mute requests revoke the saved choice.

[Native fault injection](tests/preferences.cpp) runs the production settings code against a disposable store. [The S3 test rig](tests/rig.cpp) uses real ESP-IDF NVS in a simulated flash chip, synthetic audio and a simulated BOOT switch. The preview’s Restart TV action keeps only a simulated choice in memory for the current page. Typed demonstrations cannot grant a saved opt-in.

## Source map

- `main/main.cpp` starts the drivers, paints the first frame, and runs the event loop. `world.cpp` handles actions, timers, settings, on-screen typing and speech replies.
- `paint.cpp` and `games_paint.inc` render 480 × 320 RGB565 frames. [games.hpp](main/games.hpp) and [winter_games.inc](main/winter_games.inc) implement all six games. [winter_paint.inc](main/winter_paint.inc) draws the new games. The lake hints search from the player’s current position.
- [slide.hpp](main/slide.hpp) keeps the outgoing page in one spare 307,200-byte PSRAM buffer. At each update the entering page moves over a slowly retreating one. One strip at most needs a split copy. Other strips use the panel transpose directly. The browser uses the same time and position math. A new touch finishes a slide. Urgent and private screens, reduced-motion preview and low memory can skip it. [slides.cpp](tests/slides.cpp) checks every offset on both panel orientations.
- [companion.hpp](main/companion.hpp) chooses the next event and interprets taps, long presses and swipes. [pose.cpp](main/pose.cpp) times the head, eyes, muzzle, paws, clothing and props. [cub_paint.inc](main/cub_paint.inc) composites those layers. [window.inc](main/window.inc) draws the sky, snow and sill around the cub. Each run uses fresh entropy. Native tests choose a repeatable sequence. The shared artwork contains one curled paw and one open paw. Rendering these directly on top of the body, scarf and held items gives the cub the same silhouette during stillness and speech. The touch coordinates follow the center of each paw. [PawTransition](main/pose.cpp) interpolates from the last displayed paw pose over 260 ms when speech or listening interrupts a gesture. Other pages discard that history.
- [tests/cub.cpp](tests/cub.cpp) exercises the shuffle, gestures and animation states. It checks both paws and the clear space above them in the RGB565 output. [tests/forearms.py](tests/forearms.py) repeats this check in the encoded movie, between the end of the opening wave and the first cabin frame. [tests/scenes.cpp](tests/scenes.cpp) produces uncompressed RGB565 frames from the same renderer. It takes one or more `storyIndex,startMs,frameCount` arguments at 20 frames per second. The example clock and weather in the movies come from this fixture.
- `audio.cpp` controls codec power, I²S, queues and local capture. `mixer.hpp` decodes 16 kHz IMA ADPCM. `voice.cpp` compiles the English phrase set. [timer_words.hpp](main/timer_words.hpp) parses bounded English and phoneme sequences. [timer_graph.hpp](main/timer_graph.hpp) boosts common durations and preserves the earlier words when the model returns just the last unit. [voice_intent.hpp](main/voice_intent.hpp) handles stopping and ambiguous fragments. [shortcuts.hpp](main/shortcuts.hpp) compares short requests against 108 synthetic voice patterns after a command window is open. The total of 299 entries in the recognition graph is independent of the 421 output voice clips. `storage.hpp` writes each recording to an alternate slot and commits its header last.
- [room.inc](main/room.inc) draws Fireside and the lantern. [teaching.inc](main/teaching.inc) shows level, consent, practice and deletion. The personal matcher in [wake_pattern.hpp](main/wake_pattern.hpp) uses 18 log-mel bands and 36 normalized steps per take. [wake_service.inc](main/wake_service.inc) manages the two-take draft, comparison, save and erase. It stores just the pair of feature sequences in NVS. It cooperates with the built-in Hi Telly model. WakeNet thresholds are 0.625, 0.535 and 0.455 for Normal, High and Max. Quiet input gets limited additional gain on High and Max.
- [tests/wake.cpp](tests/wake.cpp) checks practice, timeout, consent, sensitivity, spectral matching and animated replies. Use only synthetic data in development. [tests/rig.cpp](tests/rig.cpp) tests the opt-in feature across restarts in QEMU.
- `net.cpp` owns the optional Wi-Fi worker and dedicated network partition. `weather.cpp` validates time and weather data. Only the dedicated registration action can request an open network and its SSID is fixed to Stanford. Other joins require personal Wi-Fi credentials. A manual clock is retained after an unsuccessful campus join.

- [broadcast.cpp](main/broadcast.cpp) requests a selected HTTPS stream. [stream_audio.hpp](main/stream_audio.hpp) separates the ICY fields from the audio, feeds minimp3, converts to 16 kHz mono and buffers tagged 10 ms packets. No file is written. The FIFO has 256 slots and primes after 85 packets. Stop and retune invalidate the previous station’s packets. The [host test](tests/broadcast.sh) generates MP3 speech locally and compares it with FFmpeg at five input rates. The emulated network uses the same player with a [synthetic fixture](tests/mock_station.inc).
- The [first chip replay](tests/timer_replay.cpp) examines isolated recorded model outputs from development. [intent.cpp](tests/intent.cpp) exercises the later decision path with 49 saved synthetic observations and tests/synthetic-commands.ima. Each record contains two little-endian 32-bit integers for case number and byte count, followed by a separate 16 kHz IMA stream. That file belongs only to the host tests.

## Optional resource generation

You can rebuild the shipped app without running these generators. To change the content, work in a copy and rerun the relevant checks.

- **Artwork** Install @resvg/resvg-js 2.6.2, opentype.js 1.3.4 and wawoff2 2.0.1. The original layers live in [cub_art.cjs](tools/cub_art.cjs), [lodge_art.cjs](tools/lodge_art.cjs), [room.cjs](tools/room.cjs) and [game_art.cjs](tools/game_art.cjs). Run `node tools/graphics.cjs`. It emits main/art.bin for the desktop and compressed main/art.z for the device, plus atlas.hpp. The original drawing sources and font files are in art and tools.
- **Registration QR** With Python qrcode 8.2, run `python tools/registration.py`. The only payload is `https://rnt.stanford.edu/`. Scan the finished screen before release.
- **Biscuit** blends 48% am_liam and 52% am_puck from [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M). Resampling the 24 kHz output by 200/357 for 16 kHz playback raises the voice by a factor of 1.19. To regenerate, use Python 3.12, kokoro-onnx 0.4.9, ONNX Runtime 1.32.0, NumPy 2.6.0 and SciPy 1.17.1. Place the [model files](https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.0) kokoro-v1.0.onnx and voices-v1.0.bin together in an external model directory. The script checks both hashes. Run `python tools/biscuit.py /path/to/models /path/to/cache` and then `python tools/bank.py /path/to/cache`. Only the packed phrase audio is in the firmware. Python 3.12 supplies audioop for encoding and the independent verification decoder.
- **Rain** The finished 32-second mono loop is in art/rain.wav. It is already part of main/words.bin. tools/ambience.py documents preparation from the original 36-second, 48 kHz stereo master. The master is unnecessary for building and is omitted.
- **Recognizer tests** main/test_input.bin contains three synthetic Kokoro examples of “Hi Telly” and an eSpeak NG three-minute request, all encoded as 16 kHz mu-law. The wake check stops after the first detection. The command test runs separately. No test command is dispatched. tools/prompts.py verifies them. They never route to speaker output.

### Short command patterns

The shipped [pattern bank](main/short_templates.inc) is sufficient for the app. To regenerate from six synthetic voices, use the same local Python environment and models as Biscuit. Work in a fresh cache. No recordings or upload are involved.

```sh
python tools/shortcuts.py /path/to/models /path/to/command-cache
c++ -std=c++17 -O2 -Imain tools/templates.cpp -o checks/templates
checks/templates /path/to/command-cache checks/generated.inc
cmp checks/generated.inc main/short_templates.inc
```

Only normalized spectral features enter the app. The original clips and the development model stay on the host.

## Optional personal wake tests

Use a fresh test directory with the two Kokoro model files and the development Python environment described above. From the source directory run the following. This generates 125 synthetic utterances offline. No recordings are needed.

```sh
SOURCE="$PWD"
MODEL_DIR=/path/to/models
(cd "$MODEL_DIR" && python "$SOURCE/tests/wake-examples.py")
c++ -std=c++17 -O2 -Imain tests/practice.cpp -o checks/practice
checks/practice "$MODEL_DIR/keyword"
```

The [personal matcher exercise](tests/practice.cpp) runs the actual stereo input filter, feature extraction, and pattern matcher. Built-in WakeNet accuracy is outside this test. The quiet examples use two takes per phrase per voice. A third and fourth take use other punctuation and tempos. Additional variants introduce attenuation, synthetic noise, and reflections after 19 and 43 ms. To regenerate the samples after modifying the generator, start with an empty keyword directory.

The renderer, wake and command models and web preview have different memory budgets. See [the exact package layout](../Firmware/layout.json) and [test notes](../Verification/README.md) for the release numbers. License references and credits are in [Notices](Notices/README.md).

## Radio voice path

Open [audio.cpp](main/audio.cpp) for the ESP32 implementation. A TX completion copies one channel of the stereo 16 kHz buffer just before DMA clears it. This captures what actually reached the DAC after fades, speaker gain and the automatic volume change after a wake. The interrupt never runs the speech models. Only a user-enabled command session with the tuner running activates this reference. An outstanding command carries a generation so a tap on Stop, changing stations, or muting invalidates it.

[The radio input stage](main/radio_ear.hpp) delays the near channel by one 10 ms slice so the speaker reference arrives first. It groups 160-sample slices into aligned blocks for [Espressif’s acoustic echo canceller](https://docs.espressif.com/projects/esp-sr/en/latest/acoustic_echo_cancellation/README.html) and returns the cleaned audio in 160-sample slices. The filter uses the single-channel speech recognition mode with four partitions. The worker handles WakeNet, the two-take personal matcher, MultiNet and two small radio classifiers. No additional audio transport is involved.

[The radio keyword detector](main/radio_keyword.hpp) uses an independent copy of the 18-band feature extractor, 2.56 seconds of spectral history and a quantized 1.6-second classifier every 80 ms. A shorter stop request needs a wake or a deliberate touchscreen request. A second classifier checks the entire phrase when a likely name is present. It needs two adjacent scores above threshold and recent short-window evidence for “stop radio.” It also checks for other radio commands to reduce false stops. The microphone signal stays local. The on-device [boot check](main/radio_probe.inc) uses a generated command mixed with two delayed copies of a separate generated speaker signal. It never requests a recording or dispatches an action.

The radio voice window lasts up to 4.4 seconds. The mixer lowers radio gain to one twelfth and brings it back over about 350 ms on timeout. A star edit commits and verifies an eight-byte mask immediately. The selected preset uses a separate 1.25-second debounce. The stream, sleep deadline and volume envelope are cleared at startup. Voice follows its own saved setting. The existing 299-entry command graph keeps direct forms for every integer second or minute through 60 and every hour through 24. Eight redundant minute wrappers now have radio phrases in their slots. The duration parser still handles all 86,400 possible whole seconds.

### Repeating the synthetic checks

The ESP build already includes the [short](main/radio_weights.inc) and [whole-phrase](main/radio_pair.inc) weights and a 16 kHz IMA example. No training or model downloads are needed for an ordinary build. The following optional checks use Python 3.12, the same local Kokoro files as Biscuit, NumPy and SciPy. Generate the speech files in an empty scratch directory named by WORK. MODEL_DIR points to the folder containing the two verified voice resources. Never use a microphone or an exported personal wake profile as a test fixture.

~~~sh
python tools/radio_examples.py "$MODEL_DIR" "$WORK/corpus"
python tools/radio_examples.py "$MODEL_DIR" "$WORK/extra" --context
python tools/radio_examples.py "$MODEL_DIR" "$WORK/host" --host
python tools/radio_examples.py "$MODEL_DIR" "$WORK/dial" --dial
python tools/radio_examples.py "$MODEL_DIR" "$WORK/confuse" --confusions
c++ -O3 -std=c++17 -dynamiclib -Imain tools/radio_score.cpp -o "$WORK/score.dylib"
python tools/eval_radio.py "$WORK/corpus" "$WORK/score.dylib" --fold test
python tools/eval_radio.py "$WORK/corpus" "$WORK/score.dylib" --fold test --mix .17
python tools/eval_radio.py "$WORK/corpus" "$WORK/score.dylib" --fold test --confusions "$WORK/confuse"
python tools/eval_radio.py "$WORK/corpus" "$WORK/score.dylib" --fold test --confusions "$WORK/confuse" --mix .17
python tools/eval_playback.py "$WORK/corpus" "$WORK/score.dylib"
~~~

To reproduce the training method, use CPU PyTorch 2.7.1. The script separates twenty fit voices, four development voices and four held-out voices. The connected evaluation clips are kept out of training. The extra sets include the target phrase and closely related commands spoken by the fit voices. Training can yield different weights across libraries or systems. Keep the shipped weights for byte-for-byte firmware reproduction.

~~~sh
c++ -O3 -std=c++17 -dynamiclib -Imain tools/radio_features.cpp -o "$WORK/features.dylib"
python tools/train_radio.py "$WORK/corpus" "$WORK/features.dylib" "$WORK/out" --context "$WORK/extra" "$WORK/host" --epochs 108 --seed 224
python tools/train_radio.py "$WORK/corpus" "$WORK/features.dylib" "$WORK/out" --context "$WORK/extra" "$WORK/host" "$WORK/dial" --pair --epochs 60 --seed 54
~~~

The standalone release test uses the first “Hey Telly stop radio” example from the second synthetic speaker. It was encoded using Python 3.12 audioop.lin2adpcm with sample width 2 and an initial state of None. It is a functional check only. See [validation notes](../Verification/README.md) for the separate evaluation and its limits.
