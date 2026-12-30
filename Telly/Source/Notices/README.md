# Component and asset notes

Telly runs on Willow, a personal firmware build for the ESP32-S3. Use the original component license terms when reusing or redistributing it.

| Component | Source and notices |
| --- | --- |
| ESP-IDF 5.5.4 | [Espressif](https://github.com/espressif/esp-idf/tree/v5.5.4) and [license](ESP-IDF.txt) |
| ESP-SR 2.3.0 | [Speech recognition](https://components.espressif.com/components/espressif/esp-sr/versions/2.3.0) and [Espressif product terms](ESP-SR.txt) |
| ESP-DSP 1.7.0 | [Component](https://components.espressif.com/components/espressif/esp-dsp/versions/1.7.0) and [license](ESP-DSP.txt) |
| dl_fft 0.2.0 | [Component](https://components.espressif.com/components/espressif/dl_fft/versions/0.2.0) and [pinned source](https://github.com/espressif/esp-dl/tree/bda141617958f60b5876d78364e569779f861559/tools/dl_fft). The registry manifest lists MIT. Individual source files include Apache-2.0 notices. See [MIT notice](dl_fft.txt) and the [Apache license](ESP-DSP.txt). |
| ESP-IDF dependencies | [cJSON](cJSON.txt), [FreeRTOS](FreeRTOS.md), [lwIP](lwIP.txt), [Mbed TLS](MbedTLS.txt) |
| Atkinson Hyperlegible | Braille Institute. [OFL](../art/AtkinsonHyperlegible-OFL.txt) |
| Biscuit | Local synthetic rendering of [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M) using am_liam and am_puck with [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx). The TTS model and engine are development tools and are omitted from the firmware and source bundle. |
| MP3 decoder | [minimp3 by lieff](../main/vendor/README.md). See the [CC0 dedication](../main/vendor/LICENSE). Station presets hold names and URLs. No broadcast recordings are included. |
| Short command patterns | Locally generated Kokoro examples. The [generator](../tools/shortcuts.py) lists all six voices and prompt texts. The host-only test pack contains computer speech. |
| Recognition probes | Three locally rendered Kokoro wake fixtures and one request rendered with [eSpeak NG](https://github.com/espeak-ng/espeak-ng). No eSpeak runtime on the TV. |
| Rain | Original ambient sound generated with Sound, then equalized, resampled and crossfaded for the small speaker. |
| Weather and location | [Open-Meteo](https://open-meteo.com/) and [GeoNames](https://www.geonames.org/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The app rounds location and temperature and selects four forecast hours. |
| Campus registration | [Student Technology Services](https://thehub.stanford.edu/connect-network), [Residential Network Tool](https://rnt.stanford.edu/), [campus NTP](https://uit.stanford.edu/service/sharedcomputing/ntp) and [US daylight saving rules](https://www.nist.gov/pml/time-and-frequency-division/popular-links/daylight-saving-time-dst). This project is independent of Stanford. |

The artwork, fonts, recorded fixtures and voice resources used in the delivered browser preview are embedded in it. No website loads or microphone permissions are required.

The five newer [voice auditions](../../Voice%20samples/Younger%20voices/) use the same Kokoro v1.0 models plus optional pitch processing with [Praat-Parselmouth](https://parselmouth.readthedocs.io/). These tools run on a development computer. No external synthesis software is needed for playback.
