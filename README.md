# Porthole 35

Two illustrated worlds for the **Hosyond 3.5-inch ESP32-S3 capacitive display**. Knock on Rocky’s pod or fly with Snoopy and Woodstock. Tap the round plane or planet at the bottom right to switch worlds. Both live in the same firmware. No SD card, Wi-Fi or campus login is needed.

**[Watch Rocky and the planets](docs/orbit-idle.mp4)** · **[Watch Snoopy loop over the mountains](docs/flight-idle.mp4)**

| Rocky’s window | Snoopy’s cockpit |
| --- | --- |
| ![Rocky floating in a glass sphere, with Saturn, Earth and the Moon](docs/orbit-lcd.png) | ![Snoopy and Woodstock flying a biplane over the mountains](docs/sky-lcd.png) |

**[Start Here.pdf](Start%20Here.pdf)** · [Offline preview](Preview.html) · [Screwless Pine TV and fit samples](enclosure/snap/) · [Bluetooth companion](link/README.md) · [Board documentation](docs/hardware.md) · [Build and test](docs/development.md) · [Visual references](docs/art.md)

## Try it on the laptop

Double-click **Preview.html** in Finder. If you are reading this on GitHub, download the HTML file first. Modern Chrome and Safari can run the embedded WebAssembly, sounds and artwork offline. A mouse or trackpad works like one finger. The preview uses the same C++ scene, game logic, artwork and RGB565 rendering as the board. Its hardware readings are simulated. Sound plays on your computer.

- Leave the window open. Rocky leans and waves as Saturn, the Moon and Earth move behind him. Snoopy climbs, dives and loops while Woodstock hops and the scarf flutters. The first loop starts about nine seconds into a flight.
- Click a character for a reaction or drag and release to let the scene take over. If your Mac requests reduced motion, click **Start motion** below the TV. You can also toggle motion with the on-screen gear.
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

**Both themes and all games use 5,641,664 of 12,582,912 available app bytes** on a 16 MiB board. The full installer is 5,707,200 bytes including bootloader, partition table and alignment. The preview movies, CAD, Apple app and audio files stay off the chip. Both the display and the audio queue fit in the module’s 8 MiB PSRAM.

**During ordinary use the board only reads flash.** Scores, settings, pairing codes and audio buffers are temporary. Unplugging returns to Rocky with fresh state. Keep power connected while installing or restoring. An interrupted write or electrical fault can still require recovery.

## Listen to the speaker

Bluetooth is the only wireless connection. [Espressif confirms the S3 lacks both Classic A2DP and LE Audio](https://docs.espressif.com/projects/esp-adf/en/latest/solution-center/bluetooth-audio.html). Use **Porthole Link** for selected local files. The TV cannot appear as a standard Bluetooth speaker in the phone’s audio menu.

| What to play | On the TV | On the phone or Mac |
| --- | --- | --- |
| A local audio file | Sound → Bluetooth | Open Porthole Link, choose **Find TV**, select the matching name and enter the displayed code when prompted. Try **Test speaker**, then **Choose file** and **Play**. |
| Normal app audio, including Spotify or Apple Music | Sound → USB speaker | Connect a Mac or compatible USB host phone by data cable. Select **Porthole Speaker** as the output. Phone power limits vary. |

The prepared Mac has **Porthole Link.app** next to Preview.html. For iPhone, install the [Xcode project](link/PortholeLink.xcodeproj) with your Apple Team. See the [setup guide](link/README.md) for screenshots, signing and supported files. Keep the player open while listening. A fresh clone can build the Mac app with `scripts/build-link.sh`.

Tap **Keep on** to return to the scene. Open that source again and tap **Stop** to switch. **Effects off** silences game cues. The microphone is unused. After using USB speaker mode, press RESET to return the connector to the programmer.

## Print the screwless Pine TV

<a href="enclosure/snap/README.md"><img src="enclosure/snap/preview/Pine.png" alt="Pine green TV with Rocky on screen and USB-C on the left" width="490"></a>

The **114 × 80.9 × 41.6 mm** case (width × height × depth) uses two sliding keys to lock the shells together. A printed spring holds the speaker. There are no screws. The front dial is decorative. Use the touchscreen for controls.

1. Print page one of the [assembly guide](enclosure/snap/Pine-Snap-guide.pdf) at 100% on US Letter. Confirm the 50 mm scale bar and compare the parts to the outlines. Next, try the [fit project](enclosure/snap/fit/Fit-X1C-0.6.3mf) on your Bambu X1 Carbon, 0.6 mm nozzle, pine green PETG. It takes about 1 hour and 23 g. Test the actual USB-C cable, board, speaker and key release. The speaker housing is provisionally **40.5 × 28.5 × 10 mm**. Check it before printing the shells.
2. Open [Pine-Snap-X1C-0.6.3mf](enclosure/snap/print/Pine-Snap-X1C-0.6.3mf) as a project in Bambu Studio. The plate includes a spare key and a release tool. The Generic PETG slice estimates 87 g and 2 h 52 min with 0.24 mm layers, three walls and no supports. Confirm your plate and filament before slicing. Keep the saved part orientations.

[Flight view](enclosure/snap/preview/Flying.png) · [Inside](enclosure/snap/preview/Inside.png) · [Quick Look](enclosure/snap/preview/Pine-Snap.usdz) · [STEP](enclosure/snap/cad/Pine-Snap.step) · [Fit checks and parameters](enclosure/snap/README.md) · [Earlier cases](enclosure/README.md)

## Verification status

Built and emulated before hardware delivery. Tests cover the complete 480 × 320 mapping in both orientations, all six game variants, native and WebAssembly output, audio buffering, recovery and a packaged S3 boot through the first rendered frame. A separate S3 test build uses simulated peripherals to run the display driver, touch and audio tasks together, including file playback during a game. The actual panel, touchscreen, audio, radio, power draw and physical fit still need a bench test. See [test details and limitations](docs/development.md).

This is a personal fan project. Character artwork adapts the owner’s uploaded references. No film still, comic scan, soundtrack, factory image or personal audio file is distributed in this repo.
