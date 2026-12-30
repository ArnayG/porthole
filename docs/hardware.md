# Board identification and bring-up

## What matched

The [Hosyond listing for B0H28X8SQ4](https://www.amazon.com/dp/B0H28X8SQ4) specifies a 320 × 480 RGB565 IPS touchscreen, ST77922, QSPI, capacitive I²C touch, a 54.5 × 101.5 mm board and an external speaker in the kit. The rear photograph agrees with the 40-pin display tail, peripheral headers, buttons, speaker jack and USB position in [LCDwiki’s ES3C35P documentation](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display). That page supplies the schematic, demos, CAD, datasheet and a 16M flash / 8M octal RAM specification. The related NS kit omits the speaker. Check the board in hand for a revision change.

[Manufacturer manual](https://www.lcdwiki.com/res/ES3C35P/3.5inch_IPS_ESP32-S3_User_Manual.pdf) · [Dimension drawing](https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf) · [Board tests for the same ASIN](https://github.com/jlmeredith/ES3C35P/blob/main/docs/HARDWARE.md) · [Independent working driver notes](https://github.com/AndyGJorgensen/hosyond-esp32-s3-3.5-touchscreen-starter/blob/main/board/board.md)

The customer review describing an ILI9341 panel, FT6336G and a GPIO45 backlight is labeled **2.8 inches**. It describes different hardware. This project uses no TFT_eSPI configuration from that review.

## What the firmware drives

| Subsystem | Connection and choice |
| --- | --- |
| CPU and memory | ESP32-S3 at 240 MHz. 16 MiB flash with DIO boot header, QIO after boot, 80 MHz. 8 MiB octal PSRAM at 80 MHz. |
| ST77922 | SPI2, mode 0 at 40 MHz. CS 10, clock 12, D0..D3 on 11, 13, 14, 9. LCD reset follows CHIP_PU. Positive backlight PWM on GPIO41. |
| Touch | 0x55 on SDA 38 / SCL 39, 400 kHz. GPIO48 reset, 47 input. Uses polling and seven-byte reports. The board-specific probe and demo agree on 0x55 despite a conflicting vendor address. |
| ES8311 | 0x18 on the same I²C bus. I²S TX only. MCLK 17, BCLK 18, WS 21, speaker data 15. GPIO1 high keeps the amplifier shut down. It goes low after the codec and clocks are ready. |
| USB-C | Native D− 19 and D+ 20. Serial/JTAG at boot. Opt-in USB Audio Class speaker at 48 kHz, two 16-bit channels downmixed for the single speaker. |
| BOOT / RESET | GPIO0 short release flips both display and input. A long release toggles the diagnostic page. Hold BOOT through RESET for ROM download mode. |
| Unused | Microphone input, microSD, onboard RGB, TE interrupt, battery and extra headers. |

### Display and touch decisions

The [LCDwiki example mirror](https://github.com/ydedox/st77922/tree/main/Example_01_Simple_test) carries two ST77922 tables. The first 56 register writes in [st77922.hpp](../firmware/main/st77922.hpp) match the [reported factory table](https://github.com/jlmeredith/ES3C35P/blob/main/docs/HARDWARE.md) for this ASIN. The two differing values from the commented variant are the 19th and 21st entries, 0x71 and 0xBE. The final commands enable inversion, wait 120 ms on sleep exit, set RGB565 with COLMOD 0x01, and leave MADCTL at 0x00.

[The working QSPI code](https://github.com/AndyGJorgensen/hosyond-esp32-s3-3.5-touchscreen-starter) is the basis for choosing 0x02 with a 24-bit command address, DMA-safe parameter storage, and 0x32 with RAMWRC 0x3C for pixel traffic. Each transfer sets an independent 320 × 16 pixel window. A pair of 10,240-byte internal DMA strips allows rotation and byte swapping to overlap the preceding transfer. The [ESP-IDF SPI master](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/peripherals/spi_master.html) sends the RGB565 data most significant byte first. The display has no readback check here.

Porthole keeps rotation in software. With USB-C at left and MIC lower right, native `(u,v)` maps to `(479−v,u)`. The other orientation uses `(v,319−u)`. The same formula addresses the framebuffer and interprets touch. If a revision places the picture upside down, press BOOT briefly. Testing either orientation with four taps is the quickest way to catch a physical mismatch.

The touch task accepts status bit 3 at 0x0010 and the active bit in each record from 0x0014, after reading the number of supported slots at 0x0009. It sends the first valid contact and debounces release. A new touch starts immediately. A lift needs at least four good empty reports spanning 64 ms. A second contact within 28 pixels that starts less than 136 ms after the last finger sample is ignored until lift. A failed read cannot release a finger. Eight consecutive failures cancel the gesture without clicking and require a clean lift on reconnection. Audio and touch use the same I²C controller. Missing codec acknowledgement leaves the screen usable. A touch connection failure is retried.

## Power and sound

For everyday use connect a **5 V USB wall supply or power bank** to USB-C. The [module documentation](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display) lists 198 mA for the display and 401 mA with the display, speaker and battery charging. A 5 V supply rated for at least 1 A gives headroom. The case has no battery compartment. No battery or SD card is required.

The factory app starts without a USB host, network, credentials or setup screen. [Espressif’s serial console](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-guides/usb-serial-jtag-console.html) can briefly buffer diagnostics with no terminal. Nothing waits for a computer to acknowledge startup. Bluetooth is disabled in the build. The application never initializes Wi-Fi or the microphone.

**Local sound.** The independent [I²S output](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/peripherals/i2s.html) feeds both channels the same mono samples at 48 kHz. The [synthesizer](../core/ambience.hpp) uses filtered noise, fan vibration and propeller pulses. All cues and ambience are calculated as needed. The settings reset on every boot.

**Optional USB input.** The [USB Audio Class driver](https://docs.espressif.com/projects/esp-iot-solution/en/latest/usb/usb_device/usb_device_uac.html) initializes only after a tap on USB speaker. The full-speed feedback configuration targets Apple hosts. The [descriptor](../firmware/main/usb_config.c) requests 500 mA in [2 mA units](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/usbspec/ns-usbspec-_usb_configuration_descriptor). The input accepts stereo 16-bit audio at 48 kHz, held in a 4,096-sample mono queue. Ambience fades out while USB is in use. Stopping USB restores the ambience switch. Press RESET before returning to serial programming.

[Apple documents USB-C audio on iPhone 15 and later](https://support.apple.com/en-us/105099). The phone must both supply the display’s power and accept its USB audio device. This particular combination has not been bench-tested. A phone cannot stream to the TV on wall power through the same single socket. The TV never downloads, stores or signs into a music service.

## Power, backups and recovery

| Open the gear | Check the corners, colors and sound |
| --- | --- |
| ![Controls with the Board check button](options.png) | ![Board check using sample readings on the laptop](board.png) |

One factory application partition starts at `0x10000` and spans 12 MiB. The app reads both worlds, fonts and game data from the compiled image. There is no SD, NVS, filesystem, OTA slot, data partition or flash core dump. Normal unplugging discards everything from this session. Brownout detection and application validation remain enabled. Repeated power loss during writing or electrical damage can still require recovery.

The [installer](../scripts/flash.py) selects native Espressif USB Serial/JTAG, checks S3 and 16 MiB capacity, rejects protected devices and reports the S3’s embedded PSRAM size before asking for one typed confirmation. An unset capacity field can mean separate RAM. The board runs its PSRAM test at boot. It uses [Espressif’s Python API](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/scripting.html). The first backup is split into 64 reads of 256 KiB because a board owner reported a long-read failure. Resumed blocks are checked against the chip. The combined backup is reread and SHA-256 verified before any write. The normal install writes the merged image at address zero and verifies it. A restore writes the complete saved 16 MiB, including all former data. Keep `.factory` private. It could contain network credentials from the previous firmware.

| Symptom | First action |
| --- | --- |
| No matching port | Use a known data cable, close serial monitors and disconnect other ESPs. [Hold BOOT while tapping RESET](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/boot-mode-selection.html), release BOOT, then run Install again. |
| Lit but blank after upload | Once flashing is complete, remove all power for five seconds. A soft USB reset can leave the panel configured by earlier firmware. |
| Colored checkerboard | Framebuffer allocation or atlas validation failed. Recheck PSRAM and board revision. |
| Touch fails | Open Board check with a long BOOT press and release. Look for 0x55 in logs and confirm the PCB version. The panel shares its bus with the codec. |
| No sound | With power off check SPEAKER against the rear label. Start at low volume, use Board check → Speaker, then turn on Sound → Ambience. Codec OK means I²C setup succeeded. A loose lead cannot be detected in software. |
| No ambience | Raise Level and turn on Sound → Ambience. If USB is active, choose USB speaker → Stop first. |
| No wired playback | Try a USB data cable and check for Porthole Speaker. If the phone cannot power the board, go back to the 5 V wall charger and use local sound. |
| Flash interrupted | Return to ROM download mode. Reopen Install. Keep the prior backup intact. Use Restore for the original firmware. |
