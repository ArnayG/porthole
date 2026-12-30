# Pine TV hardware

The [Hosyond B0H28X8SQ4 listing](https://www.amazon.com/dp/B0H28X8SQ4) and supplied photographs match the speaker-equipped [LCDwiki ES3C35P](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display). Those links and the [manufacturer specification](https://www.lcdwiki.com/res/ES3C35P/3.5inch_IPS_ESP32-S3_Specification_V1.0.pdf) document the 3.5-inch panel. The 2.8-inch Amazon review with the ILI9341 and GPIO45 backlight describes a different product.

The two recorded Telly 1.7.0 starts reported an ESP32-S3, 16 MiB flash, 8 MiB octal PSRAM, a 320 by 480 touch device at 0x55 with five slots, an initialized ES8311, and a 480 by 320 first frame. See [board.hpp](../main/board.hpp), [display.cpp](../main/display.cpp), [touch.cpp](../main/touch.cpp) and [audio.cpp](../main/audio.cpp) for the actual implementation.

| Device | Configuration |
| --- | --- |
| ST77922 QSPI | 40 MHz. CS 10, SCK 12, D0–D3 on 11, 13, 14, 9. Backlight PWM on 41. |
| I²C | SDA 38, SCL 39. Touch 0x55, reset 48, interrupt 47. Codec 0x18. |
| ES8311 | 16 kHz 16-bit Philips stereo slots. MCLK 17 at 4.096 MHz, BCLK 18, WS 21, DOUT 15, DIN 16. GPIO1 high mutes the amplifier. |
| Input | The codec starts with the analog input path off. Command input waits for a saved or newly enabled voice setting and ready speech models. Record opens a separate temporary session. |
| BOOT | GPIO0. Tap during normal operation to rotate the view. Hold for one second to mute now and on subsequent starts. |
| USB-C | Power and native USB serial/JTAG for flashing. No external UART adapter needed. |

With USB-C on the left, the front microphone marking falls at the lower right. The display and touch transforms are paired. The touch filter debounces a release across the whole screen to prevent the next page from processing the same tap. A single pointer controls the games.

Drawing the first frame averaged 37.5 ms across two starts. Sending it to the display averaged 17.3 ms. Both starts confirmed the second framebuffer was allocated. Most intermediate slide frames reuse two completed pages and pay only the display transfer and scheduling cost. These first-frame times are separate from animation frame-rate measurements.

The initialization sequence in [st77922.hpp](../main/st77922.hpp) comes from the LCDwiki factory panel settings in [Simple_test](https://github.com/ydedox/st77922/tree/main/Example_01_Simple_test). See the [independent board notes](https://github.com/AndyGJorgensen/hosyond-esp32-s3-3.5-touchscreen-starter/blob/main/board/board.md) for additional controller details. [LCDwiki's user manual](https://www.lcdwiki.com/res/ES3C35P/3.5inch_IPS_ESP32-S3_User_Manual.pdf) has the connector diagram.

The physical board is the authority for its Wi-Fi address. The campus page uses `esp_read_mac(..., ESP_MAC_WIFI_STA)` without starting the radio. The WebAssembly preview never requests a host address. The registration URL is fixed and does not carry the address.
