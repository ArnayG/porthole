# Install Telly on an ES3C35P

Use the 3.5-inch 320 × 480 capacitive Hosyond board with an ESP32-S3, 16 MiB of flash and 8 MiB of octal PSRAM. Compare the [hardware notes](Source/docs/hardware.md) first. Other sizes can have different controllers or pins. The installer can check the chip and memory but cannot identify the panel from USB.

1. Download the [complete repository](https://github.com/ArnayG/porthole/archive/refs/heads/main.zip) or clone it. Keep the root scripts with the Telly folder. The root **Install.command** is for the separate Rocky and Snoopy app.
2. With the TV unpowered, attach the supplied speaker to **SPEAKER**. Use a USB data cable, disconnect other ESP boards and close serial monitors. Connect the TV to the Mac. Hold **BOOT**, tap **RESET**, then release **BOOT**.
3. Open **Telly/Install Telly.command**. The first setup uses Python 3.10 or later and a connection to install esptool 5.1.0 and pyserial in the checkout. The command below also works from Terminal in the repository root.
4. Select an option and confirm it by typing the displayed word. Keep power connected through verification. Allow several minutes for backup and writing. After **Done**, USB power alone is enough.

```sh
/bin/zsh "Telly/Install Telly.command"
```

| Mode | Behavior |
| --- | --- |
| **INSTALL** | Creates and verifies a private 16 MiB backup for this board in `.factory/before-telly/`, then writes a fresh distribution. This resets all preferences, network information, recordings and wake training. If the backup already exists and differs from this device, the fresh installer stops. Use a fresh checkout to keep a separate current backup. |
| **UPDATE** | Checks for a compatible Telly bootloader, partition map and known model or application. Updates only recognized firmware ranges. Preserves settings, voice enrollment, Wi-Fi and the message slots. A build predating Gift Mode will show the tour once. |
| **RESTORE** | Overwrites the device with its own verified pre-Telly backup from this checkout. This also restores any settings that were present in that backup. |

A first install stores the backup on your Mac. It can contain sensitive data. Keep it with the installer in a private location. Never commit it. If a write is interrupted, reconnect in download mode, then use **RESTORE** from the same checkout before retrying a fresh install.

To validate the distribution and the tools without touching a USB device, run the following from the root.

```sh
/bin/zsh "Telly/Install Telly.command" --dry-run
```

## First power-up

The opening greets you with “Merry Christmas!” and a short tour. Finish it with **Home**, **Wi-Fi** or **Set time**, or choose **Skip**. To leave the gift ready for someone else, turn the TV off during the opening or tour. If you finished it, tap **Settings → Gift Mode** and wait for **Gift on next startup** before unplugging. This preserves all existing preferences. To remove personal information before giving the TV away, forget saved Wi-Fi, remove any local message and learned wake phrase, and turn voice off. A fresh install clears all device data.

[User guide](README.md) · [Desktop preview](Preview.html) · [Build from source](Source/BUILD.md) · [Checks](Verification/README.md)
