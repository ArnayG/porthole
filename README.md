# Porthole 35

Two illustrated worlds for the **Hosyond 3.5-inch ESP32-S3 capacitive display**. Knock on Rocky’s pod or fly with Snoopy and Woodstock. Tap the round plane or planet at the bottom right to switch worlds. Both live in the same firmware.

| Rocky’s window | Snoopy’s cockpit |
| --- | --- |
| ![Rocky floating in a glass sphere, with Saturn, Earth and the Moon](docs/orbit.png) | ![Snoopy and Woodstock flying a biplane over the mountains](docs/flight.png) |

**[Start Here.pdf](Start%20Here.pdf)** · [Offline preview](Preview.html) · [Pine TV and fit samples](enclosure/pine/) · [Board documentation](docs/hardware.md) · [Build and test](docs/development.md) · [Visual references](docs/art.md)

## Try it on the laptop

Double-click **Preview.html** in Finder. If you are reading this on GitHub, download the HTML file first. Modern Chrome and Safari can run the embedded WebAssembly, sounds and artwork offline. A mouse or trackpad works like one finger. The preview uses the same C++ scene, game logic, artwork and RGB565 rendering as the board. Its hardware readings are simulated. Sound plays on your computer.

- Click the character to get a wave or a reaction. Drag and release to let the pod or plane drift home.
- Find four landmarks per scene. The log offers clues, saves the pages you found and lets you read them again.
- Open **Play** for three games in each scene. Collect stars or mail, repeat a pattern, or slide to aim through hoops. Pause at the top right.
- Open **Sound** to test a cue or play a local audio file. The gear opens brightness, reduced motion, screen rotation and a board check.
- In the preview, use `T` for themes, `G` for games, `S` for sound, `L` for the log, `M` to mute, `F` for the bare screen and `?` for help. Escape pauses a game or exits a page. The green dial changes themes on the laptop. The volume slider is next to mute. The printed dial is decorative.

## Install on the Mac

This build targets [ASIN B0H28X8SQ4](https://www.amazon.com/dp/B0H28X8SQ4), matching the [LCDwiki ES3C35P](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display) with ST77922, 16 MB flash and 8 MB octal PSRAM. The listing includes reviews of other screen sizes. Confirm the black **3.5-inch, 320 × 480, capacitive** board. Chip detection alone cannot identify an LCD.

1. Before applying power, attach the supplied speaker to the labeled **SPEAKER** connector. Leave the card slot empty. Test the bare board before fitting it into the case.
2. Use a USB data cable to the Mac. Close serial monitors and disconnect any other ESP boards. Hold **BOOT**, tap **RESET**, then release **BOOT**. Give the Mac a moment to detect it.
3. Double-click **Install.command**. Check the details and type `INSTALL`. On this Mac the flashing tools are already prepared in the project. A fresh clone needs Python 3.10+ and an internet connection the first time. No Arduino IDE or SDK build is required.
4. Let it finish the backup, write and verification. **Keep the cable connected until it says Done.** Then unplug for five seconds and reconnect with no buttons pressed.
5. Face the display with USB-C on the left. A short press of BOOT flips screen and touch together. Tap **gear → Board check**. Check all four corners, RGB bars, RAM, flash, touch and the speaker. Holding BOOT for a little over a second and releasing toggles this panel.

The first install saves the board’s previous 16 MiB image in the hidden `.factory` directory. Keep that folder with the installer. In Finder use `⌘⇧.` to see it. Backups never enter Git. To restore, repeat step 2, open **Restore.command** and type `RESTORE`. It checks the identity and backup hash, then writes the entire saved image. If power failed during installation, repeat steps 2–4.

**Normal use requires no SD card or writable filesystem.** Both themes, fonts and the phone page are compiled into flash. Settings, Wi-Fi credentials, game scores, discoveries and audio buffers are volatile. Removing power resets them all. USB installation and restoration are the only intended flash-writing operations. No design can guarantee immunity to a faulty supply, interrupted programming or physical damage.

## Listen to the speaker

The [S3 supports Bluetooth LE only](https://docs.espressif.com/projects/esp-adf/en/latest/solution-center/bluetooth-audio.html). It lacks Classic Bluetooth A2DP and LE Audio. Porthole has two audio inputs, selected on demand.

| Goal | On the TV | On the phone or Mac |
| --- | --- | --- |
| Play a local file wirelessly | Sound → Wi-Fi player | Scan to join the temporary network. Stay connected without internet. Scan again to open the player, or type `http://192.168.4.1`. Try **Play a test sound**, then choose a short, unprotected file. |
| Use normal app audio | Sound → USB speaker | Connect the Mac or a compatible USB host phone by data cable. Select **Porthole Speaker** as the sound output. |

Wi-Fi mode serves its own offline page for one client. The phone decodes files up to 32 MiB and sends 48 kHz mono audio into a RAM queue. Keep the page foregrounded and the screen awake. Browser format support and available phone memory limit playback. Streaming apps require the USB route. Phone USB host support and available power vary. Use the Mac if the phone cannot power the board.

Choose **Keep on** to return to the scene. Reopen that source and tap **Stop** to switch. Turn effects off to play without game cues. The microphone is unused. After enabling USB audio, press RESET to return the USB connector to the programmer.

## Print the Pine TV

<a href="enclosure/pine/README.md"><img src="enclosure/pine/preview/Pine.png" alt="Compact pine-green TV with a recessed dial, four slots and Rocky on screen" width="490"></a>

The **three-piece case** measures 114 × 81 × 43.5 mm (width × height × depth) with the speaker behind the display and USB-C on the left. The [guide](enclosure/pine/Pine-guide.pdf) includes full-scale templates, screw sizes and assembly steps.

1. Start with the [X1 Carbon 0.6 mm fit samples](enclosure/pine/fit/Fit-X1C-0.6.3mf). Test the actual cable, screw pilots and speaker before printing the case. Speaker size is provisionally 40.5 × 28.5 × 10 mm.
2. Open the [full Pine project](enclosure/pine/print/Pine-X1C-0.6.3mf) in Bambu Studio. The Generic PETG slice estimates 75.8 g and 2 h 25 min without supports. Check the plate and filament selection before slicing.

[Inside](enclosure/pine/preview/Inside.png) · [Quick Look](enclosure/pine/preview/Porthole-Pine.usdz) · [STEP](enclosure/pine/cad/Porthole-Pine.step) · [Parameters and validation](enclosure/pine/README.md) · [Original larger design](enclosure/README.md)

## Verification status

Built and emulated before hardware delivery. Tests cover the complete 480 × 320 mapping in both orientations, all six game variants, native and WebAssembly output, audio buffering, recovery and a packaged S3 boot through the first rendered frame. A separate S3 test build uses simulated peripherals to run the display driver, touch and audio tasks together, including file playback during a game. The actual panel, touchscreen, audio, radio, power draw and physical fit still need a bench test. See [test details and limitations](docs/development.md).

This is a personal fan project. Character artwork adapts the owner’s uploaded references. No film still, comic scan, soundtrack, factory image or personal audio file is distributed in this repo.
