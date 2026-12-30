# On-chip speech check

This development run used the TV’s ESP32-S3, MP3 decoder, command recognition models and local decision code. With the microphone and speaker disabled for the test, 30 synthetic speech samples went straight into the command window. The test compared recognized actions without executing them. It skipped the wake step, live acoustics and streaming network. Some synthetic voices also contributed to the reference bank. These results describe this set of examples only. The 1.4 release omits the long diagnostic.

| Generated prompt | Matched result | MP3 frames |
| --- | --- | ---: |
| Breathe with me. | Breathe | 28 |
| Timer. | Ask how long | 22 |
| Stop rain. | Stop rain | 23 |
| Breathe. | Breathe | 28 |
| Stop. | Stop | 18 |
| Stop breathing. | Stop breathing | 30 |
| Set a timer. | Ask how long | 28 |
| Cancel timer. | Cancel timer | 27 |
| Stop timer. | Cancel timer | 28 |
| Play rain. | Start rain | 21 |
| Start breathing. | Breathe | 29 |
| Stop the rain. | Stop rain | 34 |
| Set timer. | Ask how long | 21 |
| Start timer. | Ask how long | 32 |
| Pause. | Pause | 18 |
| Resume. | Resume | 21 |
| Rain. | Start rain | 22 |
| Cancel. | Stop | 20 |
| Breathe with me. | Breathe | 29 |
| Breathe. | Breathe | 17 |
| Stop rain. | Stop rain | 30 |
| Timer. | Ask how long | 16 |
| Stop the rain. | Stop rain | 30 |
| Two minutes and thirty seconds. | 150 seconds | 51 |
| Seven minutes. | 420 seconds | 28 |
| Set a timer for seven minutes. | 420 seconds | 54 |
| Set a timer for ninety seconds. | 90 seconds | 54 |
| Set a thirty second timer. | 30 seconds | 49 |
| Thirty seconds. | 30 seconds | 24 |
| Set a timer. | Ask how long | 28 |
