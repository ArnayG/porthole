# Porthole

A pocket-sized, screwless TV built around the Hosyond 3.5-inch ES3C35P. Two standalone firmware builds share the touchscreen, speaker and USB-C power supply. Flash one at a time. Neither needs an SD card.

| Telly · Pine TV 1.8.0 | Pine Radio |
| --- | --- |
| ![Telly opens a Christmas parcel](Telly/Screens/Gift-wave.png) | ![The retro radio displays a song and artist](Telly/Screens/Now-wrap.png) |

**[Install Telly](Telly/INSTALL.md)** · [Watch the Christmas tour](Telly/Character/Christmas.mp4) · [View the illustrated guide](Telly/) · [Build and test](Telly/Source/BUILD.md) · [Release history](HISTORY.md)

Telly is a sleepy polar bear who tells the time, catches snow on his nose and keeps you company. Tap the star, flick a paw or try one of six games. Use timers, breathing exercises, study breaks and rain sounds offline. If you choose to turn on voice, the commands and optional two-take wake phrase run on the device. Connect to Wi-Fi for automatic time, the weather and 60 radio presets with favorites and station-supplied song credits. Telly starts with voice off and no saved network.

On first power-up, a wrapped box opens into a Christmas greeting and a four-card tour. **Settings → Gift Mode** brings it back on the next startup and keeps your settings. The clock defaults to Palo Alto, California. After a power cut, network time restores the clock or you can enter it by hand.

### Run without a board

Download the repository, then open [Telly/Preview.html](Telly/Preview.html) locally. Choose **Sound on → Open present** to hear the greeting. The preview uses synthetic examples for the network and voice interactions. Open the root [Preview.html](Preview.html) for Rocky and Snoopy. Neither preview needs a live network or browser microphone.

### Print the case

[![Pine TV in its screwless Willow cabinet](enclosure/willow/preview/Willow.png)](enclosure/willow/)

The [Willow PLA design](enclosure/willow/) includes the [X1 Carbon 0.6 mm project](enclosure/willow/Willow-X1C-PLA-0.6.3mf), [assembly video](enclosure/willow/Willow-Assembly.mp4), [three-page guide](enclosure/willow/Willow-guide.pdf), editable CAD scripts, STEP solids and individual STL files. Print the fit gauges first. The front dial is decorative. Use the touchscreen for volume.

The [original cabinet](enclosure/), [compact Pine](enclosure/pine/) and [Pine Snap](enclosure/snap/) are included, each with its own fit and material notes.

### Choose a build

| App | Install from the Mac | What it does |
| --- | --- | --- |
| [Telly](Telly/) | [Telly/Install Telly.command](Telly/Install%20Telly.command) | Gift opening, clock, weather, timers, local commands, radio and six games |
| [Porthole 35](#porthole-35) | [Install.command](Install.command) at the root | Rocky's spaceship and Snoopy's biplane, six games, local ambience and USB speaker mode |

A fresh installation can replace the previous system. Back up first and keep those files private. This repository includes blank release images, build sources and [credits](Telly/Source/Notices/README.md). Hardware dumps, real network credentials, learned wake patterns and personal recordings stay off GitHub.

---

## Porthole 35

Two illustrated worlds for the **Hosyond 3.5-inch ESP32-S3 capacitive display**. Knock on Rocky’s pod or fly with Snoopy and Woodstock. Tap the round plane or planet at the bottom right to switch worlds. Both live in the same firmware.

**The TV runs on its own.** Use the Mac once to install it. Then connect USB-C to a 5 V wall adapter or power bank. Rocky appears automatically. The touchscreen, animation, games, log and speaker work without a computer, phone, network, app or SD card.

**[Watch Rocky and the planets](docs/orbit-idle.mp4)** · **[Watch Snoopy loop over the mountains](docs/flight-idle.mp4)**

| Rocky’s window | Snoopy’s cockpit |
| --- | --- |
| ![Rocky floating in a glass sphere, with Saturn, Earth and the Moon](docs/orbit-lcd.png) | ![Snoopy and Woodstock flying a biplane over the mountains](docs/sky-lcd.png) |

**[Start Here.pdf](Start%20Here.pdf)** · [Offline preview](Preview.html) · [Screwless Pine TV and fit samples](enclosure/snap/) · [Board documentation](docs/hardware.md) · [Build and test](docs/development.md) · [Visual references](docs/art.md)

### Try it on the laptop

Double-click **Preview.html** in Finder. If you are reading this on GitHub, download the HTML file first. Modern Chrome and Safari can run the embedded WebAssembly, sounds and artwork offline. A mouse or trackpad works like one finger. The preview uses the same C++ scene, game logic, artwork and RGB565 rendering as the board. Its hardware readings are simulated. Sound plays on your computer.

- Leave the window open. Rocky leans and waves as Saturn, the Moon and Earth move behind him. Snoopy climbs, dives and loops while Woodstock hops and the scarf flutters. The first loop starts about nine seconds into a flight.
- Click a character for a reaction or drag and release to let the scene take over. If your Mac requests reduced motion, click **Start motion** below the TV. You can also toggle motion with the on-screen gear.
- Find four landmarks per scene. The log offers clues, saves the pages you found and lets you read them again.
- Open **Play** for three games in each scene. Collect stars or mail, repeat a pattern, or slide to aim through hoops. Pause at the top right.
- Open **Sound** to test a cue, turn on ambience or try a local file through the simulated USB speaker. The gear opens brightness, reduced motion, screen rotation and a board check.
- In the preview, use `T` for themes, `G` for games, `S` for sound, `L` for the log, `M` to mute, `F` for the bare screen and `?` for help. Escape pauses a game or exits a page. The green dial changes themes on the laptop. The volume slider is next to mute. The printed dial is decorative.

### Install once from the Mac

This build targets [ASIN B0H28X8SQ4](https://www.amazon.com/dp/B0H28X8SQ4), matching the [LCDwiki ES3C35P](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display) with ST77922, 16 MB flash and 8 MB octal PSRAM. The listing includes reviews of other screen sizes. Confirm the black **3.5-inch, 320 × 480, capacitive** board. Chip detection alone cannot identify an LCD.

1. Before applying power, attach the supplied speaker to the labeled **SPEAKER** connector. Leave the card slot empty. Test the bare board before fitting it into the case.
2. Use a USB data cable to the Mac. Close serial monitors and disconnect any other ESP boards. Hold **BOOT**, tap **RESET**, then release **BOOT**. Give the Mac a moment to detect it.
3. Double-click **Install.command**. Check the details and type `INSTALL`. A fresh clone needs Python 3.10+ and an internet connection the first time. No Arduino IDE or SDK build is required.
4. Let it finish the backup, write and verification. **Keep the cable connected until it says Done.** Unplug for five seconds, then use a **5 V USB wall charger or power bank**. Leave the Mac disconnected and start with no buttons pressed.
5. Face the display with USB-C on the left. A short press of BOOT flips screen and touch together. Tap **gear → Board check**. Check all four corners, RGB bars, RAM, flash, touch and the speaker. Holding BOOT for a little over a second and releasing toggles this panel.

The first install saves the board’s previous 16 MiB image in the hidden `.factory` directory. Keep that folder with the installer. In Finder use `⌘⇧.` to see it. Backups never enter Git. To restore, repeat step 2, open **Restore.command** and type `RESTORE`. It checks the identity and backup hash, then writes the entire saved image. If power failed during installation, repeat steps 2–4.

**Both themes, all six games and the sounds use 5,376,384 of 12,582,912 available app bytes** on a 16 MiB board. The installer image is 5,441,920 bytes including the bootloader, partition table and alignment.

**During ordinary use the board only reads flash.** Scores, log entries, settings and sound buffers live in RAM. Unplugging starts a fresh session next time. Keep power connected while installing or restoring. A power cut during either operation may require another pass with the installer.

### Listen on wall power

Tap **Sound → Ambience**, then close with ×. You’ll hear the cabin ventilation in orbit. Switch to Snoopy for a propeller that responds to his flight. One switch follows both scenes. **Effects** controls taps and game sounds separately. **Level** sets the volume for everything. Ambience starts off at each boot.

| Rocky’s controls | Snoopy’s engine on |
| --- | --- |
| ![Sound controls on wall power](docs/sound.png) | ![Sound with Ambience on](docs/ambience.png) |

#### Optional wired phone audio

The TV does not run a streaming service. There is no wireless receiver. For Spotify or Apple Music, a compatible phone can be the USB audio source and power supply. This is a separate, optional mode. Direct iPhone operation still needs a physical test.

1. Connect a compatible USB-C phone to the TV with a data cable. The single socket switches from wall power to phone power, so expect a fresh boot.
2. Tap **Sound → USB speaker**. Start playback on the phone. If an output picker is available, choose **Porthole Speaker**. Tap **Keep on** to enjoy the scene during playback.
3. To end, open **Sound → USB speaker → Stop**. To return to wall power, unplug the phone and reconnect the charger. If the phone reports a power limit or never recognizes the speaker, use the TV on its own. See [power and compatibility](docs/hardware.md#power-and-sound).

### Print the screwless Pine TV

<a href="enclosure/snap/README.md"><img src="enclosure/snap/preview/Pine.png" alt="Pine green TV with Rocky on screen and USB-C on the left" width="490"></a>

The **114 × 80.9 × 41.6 mm** case (width × height × depth) uses two sliding keys to lock the shells together. A printed spring holds the speaker. There are no screws. The front dial is decorative. Use the touchscreen for controls.

1. Print page one of the [assembly guide](enclosure/snap/Pine-Snap-guide.pdf) at 100% on US Letter. Confirm the 50 mm scale bar and compare the parts to the outlines. Next, try the [fit project](enclosure/snap/fit/Fit-X1C-0.6.3mf) on your Bambu X1 Carbon, 0.6 mm nozzle, pine green PETG. It takes about 1 hour and 23 g. Test the actual USB-C cable, board, speaker and key release. The speaker housing is provisionally **40.5 × 28.5 × 10 mm**. Check it before printing the shells.
2. Open [Pine-Snap-X1C-0.6.3mf](enclosure/snap/print/Pine-Snap-X1C-0.6.3mf) as a project in Bambu Studio. The plate includes a spare key and a release tool. The Generic PETG slice estimates 87 g and 2 h 52 min with 0.24 mm layers, three walls and no supports. Confirm your plate and filament before slicing. Keep the saved part orientations.

[Flight view](enclosure/snap/preview/Flying.png) · [Inside](enclosure/snap/preview/Inside.png) · [Quick Look](enclosure/snap/preview/Pine-Snap.usdz) · [STEP](enclosure/snap/cad/Pine-Snap.step) · [Fit checks and parameters](enclosure/snap/README.md) · [Earlier cases](enclosure/README.md)

### Verification status

Built and emulated before hardware delivery. Tests cover the complete 480 × 320 mapping in both orientations, all six game variants, native and WebAssembly output, audio buffering, recovery and a packaged S3 boot through the first rendered frame. A separate S3 test build uses simulated peripherals to run the display driver, touch and audio tasks together, including a game without a USB host and simulated power cuts during gameplay and audio. The actual panel, touchscreen, speaker, USB compatibility, power draw and physical fit still need a bench test. See [test details and limitations](docs/development.md).

This is a personal fan project. Character artwork adapts the owner’s uploaded references. No film still, comic scan, soundtrack, factory image or personal audio file is distributed in this repo.
