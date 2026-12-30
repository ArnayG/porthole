# Five younger voices for Telly

[Watch Telly speak](Telly-voices.mp4) · [Listen to all five](All-five.wav)

All five clips are five seconds at 16 kHz mono, using the same sentence and the toy’s IMA ADPCM codec. The illustration uses Telly's own C++ renderer. These are synthetic auditions. They contain no recordings of children.

| Time | Sample | Direction |
| --- | --- | --- |
| 0–5 s | [Cubby](1-Cubby.wav) | Warm and playful |
| 5–10 s | [Kit](2-Kit.wav) | Soft and sleepy |
| 10–15 s | [Sunny](3-Sunny.wav) | Tiny and bright |
| 15–20 s | [Roo](4-Roo.wav) | Light British accent |
| 20–25 s | [Tuck](5-Tuck.wav) | Calm and gentle |

Run `/bin/sh tests/voice_reel.sh` for the exact five takes. It checks the shipped IMA clips against the WAV samples and animates the cub at 20 frames per second.

To synthesize fresh takes with the same settings, run `/bin/sh tests/voice_reel.sh /path/to/models` from [Source](../../Source/). Use Python 3.12 with kokoro-onnx 0.4.9, NumPy, SciPy, praat-parselmouth 0.4.6 and the two Kokoro v1.0 model files listed in the [build instructions](../../Source/BUILD.md). Synthesized takes can vary slightly between runs. The script verifies model digests and renders the audio locally. A C++17 compiler and FFmpeg produce the synchronized comparison. No audition bank is added to the ESP32.
