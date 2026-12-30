# Station availability checks

[Radio guide](../../Source/docs/radio.md) · [Test summary](README.md)

Checks ran December 30, 2026 from the development computer. Each request used HTTPS HEAD with certificate verification, no automatic redirect and the TV’s user agent and headers. There were 59 MP3 responses from primary addresses and 23 from the SomaFM alternate server. The 128 or 160 column values indicate the reported bitrate in kbps.

**Stanford exception** — KZSU returned 400 for HEAD. Its [listening page](https://kzsu.stanford.edu/live/) and [server status](https://kzsu-streams.stanford.edu/status-json.xsl) advertised the 128 kbps MP3 mount. That station needs a listening check.

No broadcast audio was downloaded or played for these checks. Headers cannot verify network access at Stanford, audible quality, a server’s response to a listener or future availability. The [decoder tests](decoder.log) used local synthetic speech.

| ID | Station | HTTPS host | Response | kbps | Alternate |
| ---: | --- | --- | --- | ---: | --- |
| 01 | KQED | streams.kqed.org | 200 audio/mpeg | 32 | — |
| 02 | NPR | npr-ice.streamguys1.com | 200 audio/mpeg | 96 | — |
| 03 | WNYC | fm939.wnyc.org | 200 audio/mpeg | 96 | — |
| 04 | KZSU | kzsu-streams.stanford.edu | 400 text/html | - | — |
| 05 | Power 181 | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 06 | UK Top 40 | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 07 | The Mix | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 08 | The Heart | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 09 | The Beat | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 10 | Old School | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 11 | The Box | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 12 | Fluid | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 13 | True R&B | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 14 | Classic R&B | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 15 | 90s R&B | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 16 | Seven Inch Soul | ice5.somafm.com | 200 audio/mpeg | 160 | ice6, 200 audio/mpeg |
| 17 | Radio Paradise | stream.radioparadise.com | 200 audio/mpeg | 128 | — |
| 18 | Indie Pop Rocks! | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 19 | PopTron | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 20 | The Buzz | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 21 | The Eagle | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 22 | 90s Alternative | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 23 | Hairband | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 24 | Metal Detector | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 25 | Good Time | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 26 | Super 70s | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 27 | Awesome 80s | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 28 | Star 90s | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 29 | Kickin' Country | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 30 | Real Country | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 31 | 90s Country | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 32 | Front Porch | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 33 | Folk Forward | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 34 | Boot Liquor | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 35 | ThistleRadio | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 36 | True Blues | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 37 | Jazz24 | knkx-live-a.edge.audiocdn.com | 200 audio/mpeg | 128 | — |
| 38 | BeBop Jazz | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 39 | Vocal Jazz | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 40 | Sonic Universe | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 41 | Bossa Beyond | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 42 | Heavyweight Reggae | ice5.somafm.com | 200 audio/mpeg | 160 | ice6, 200 audio/mpeg |
| 43 | Suburbs of Goa | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 44 | Tiki Time | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 45 | Energy 98 | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 46 | 90s Dance | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 47 | Techno Club | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 48 | The Trip | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 49 | Beat Blender | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 50 | Space Station Soma | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 51 | Dub Step Beyond | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 52 | Vaporwaves | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 53 | Classical Music | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 54 | Classical Guitar | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 55 | Groove Salad | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 56 | Secret Agent | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 57 | Chilled Out | listen.181fm.com | 200 audio/mpeg | 128 | — |
| 58 | Lush | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 59 | Deep Space One | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
| 60 | Drone Zone | ice5.somafm.com | 200 audio/mpeg | 128 | ice6, 200 audio/mpeg |
