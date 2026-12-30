# What the stations provide

[Radio guide](../../Source/docs/radio.md) · [Test summary](README.md) · [Parser results](metadata.log)

On December 30, 2026, the development computer sent a header-only HTTPS request to each of the 60 primary addresses and 23 alternate addresses. Requests used certificate validation, no redirects, the player’s user agent, an MP3 accept header and an ICY metadata request. The responses advertised MP3 at 59 primaries and all 23 alternates. KZSU rejected HEAD. The test did not retrieve audio or verify how individual songs are labeled on air.

A [local replay](check_headers.py) passed the [captured header values](headers.tsv) into the firmware’s HTTP client code with a stub transport. It [recognized all 34 advertised intervals](headers.log) and rejected a redirected response, the wrong content type and malformed intervals. Replay from the Verification folder with `python3 -I -B check_headers.py ../Source headers.tsv`. No network is needed.

Of the 56 music presets, 32 advertised a nonzero inline metadata interval. The other 24 have separately published title and artist fields. Two news stations also advertised an interval. The [ICY framing reference](https://docs.rs/kopuz-utils/latest/utils/icy/index.html) explains how the player finds a block between audio bytes. The field format and timing are up to the broadcaster. Check the [NRSC metadata guidelines](https://www.nrscstandards.org/standards-and-guidelines/documents/guidelines/g302.pdf#page=24) for context.

The JSON checks read text only. Three initial requests timed out and succeeded on retry. A subsequent pass ran all 24 responses through the actual [firmware parser](../../Source/main/weather.cpp) using [the host checker](../../Source/tests/feedcheck.cpp). Every feed returned a usable title and artist. The log records the received byte counts without storing the song names. These results describe a point in time. They cannot guarantee future service or correct information throughout a broadcast.

| Dial | Station | HEAD status | Song information |
| ---: | --- | ---: | --- |
| 01 | KQED | 200 | ICY every 1,024 bytes |
| 02 | NPR | 200 | No interval advertised |
| 03 | WNYC | 200 | ICY every 1,024 bytes |
| 04 | KZSU | 400 | HEAD rejected |
| 05 | Power 181 | 200 | ICY every 16,000 bytes |
| 06 | UK Top 40 | 200 | ICY every 16,000 bytes |
| 07 | The Mix | 200 | ICY every 16,000 bytes |
| 08 | The Heart | 200 | ICY every 16,000 bytes |
| 09 | The Beat | 200 | ICY every 16,000 bytes |
| 10 | Old School | 200 | ICY every 16,000 bytes |
| 11 | The Box | 200 | ICY every 16,000 bytes |
| 12 | Fluid | 200 | [Both fields parsed](https://somafm.com/songs/fluid.json) |
| 13 | True R&B | 200 | ICY every 16,000 bytes |
| 14 | Classic R&B | 200 | ICY every 16,000 bytes |
| 15 | 90s R&B | 200 | ICY every 16,000 bytes |
| 16 | Seven Inch Soul | 200 | [Both fields parsed](https://somafm.com/songs/7soul.json) |
| 17 | Radio Paradise | 200 | [Both fields parsed](https://api.radioparadise.com/api/now_playing?chan=0) |
| 18 | Indie Pop Rocks! | 200 | [Both fields parsed](https://somafm.com/songs/indiepop.json) |
| 19 | PopTron | 200 | [Both fields parsed](https://somafm.com/songs/poptron.json) |
| 20 | The Buzz | 200 | ICY every 16,000 bytes |
| 21 | The Eagle | 200 | ICY every 16,000 bytes |
| 22 | 90s Alternative | 200 | ICY every 16,000 bytes |
| 23 | Hairband | 200 | ICY every 16,000 bytes |
| 24 | Metal Detector | 200 | [Both fields parsed](https://somafm.com/songs/metal.json) |
| 25 | Good Time | 200 | ICY every 16,000 bytes |
| 26 | Super 70s | 200 | ICY every 16,000 bytes |
| 27 | Awesome 80s | 200 | ICY every 16,000 bytes |
| 28 | Star 90s | 200 | ICY every 16,000 bytes |
| 29 | Kickin' Country | 200 | ICY every 16,000 bytes |
| 30 | Real Country | 200 | ICY every 16,000 bytes |
| 31 | 90s Country | 200 | ICY every 16,000 bytes |
| 32 | Front Porch | 200 | ICY every 16,000 bytes |
| 33 | Folk Forward | 200 | [Both fields parsed](https://somafm.com/songs/folkfwd.json) |
| 34 | Boot Liquor | 200 | [Both fields parsed](https://somafm.com/songs/bootliquor.json) |
| 35 | ThistleRadio | 200 | [Both fields parsed](https://somafm.com/songs/thistle.json) |
| 36 | True Blues | 200 | ICY every 16,000 bytes |
| 37 | Jazz24 | 200 | ICY every 16,000 bytes |
| 38 | BeBop Jazz | 200 | ICY every 16,000 bytes |
| 39 | Vocal Jazz | 200 | ICY every 16,000 bytes |
| 40 | Sonic Universe | 200 | [Both fields parsed](https://somafm.com/songs/sonicuniverse.json) |
| 41 | Bossa Beyond | 200 | [Both fields parsed](https://somafm.com/songs/bossa.json) |
| 42 | Heavyweight Reggae | 200 | [Both fields parsed](https://somafm.com/songs/reggae.json) |
| 43 | Suburbs of Goa | 200 | [Both fields parsed](https://somafm.com/songs/suburbsofgoa.json) |
| 44 | Tiki Time | 200 | [Both fields parsed](https://somafm.com/songs/tikitime.json) |
| 45 | Energy 98 | 200 | ICY every 16,000 bytes |
| 46 | 90s Dance | 200 | ICY every 16,000 bytes |
| 47 | Techno Club | 200 | ICY every 16,000 bytes |
| 48 | The Trip | 200 | [Both fields parsed](https://somafm.com/songs/thetrip.json) |
| 49 | Beat Blender | 200 | [Both fields parsed](https://somafm.com/songs/beatblender.json) |
| 50 | Space Station Soma | 200 | [Both fields parsed](https://somafm.com/songs/spacestation.json) |
| 51 | Dub Step Beyond | 200 | [Both fields parsed](https://somafm.com/songs/dubstep.json) |
| 52 | Vaporwaves | 200 | [Both fields parsed](https://somafm.com/songs/vaporwaves.json) |
| 53 | Classical Music | 200 | ICY every 16,000 bytes |
| 54 | Classical Guitar | 200 | ICY every 16,000 bytes |
| 55 | Groove Salad | 200 | [Both fields parsed](https://somafm.com/songs/groovesalad.json) |
| 56 | Secret Agent | 200 | [Both fields parsed](https://somafm.com/songs/secretagent.json) |
| 57 | Chilled Out | 200 | ICY every 16,000 bytes |
| 58 | Lush | 200 | [Both fields parsed](https://somafm.com/songs/lush.json) |
| 59 | Deep Space One | 200 | [Both fields parsed](https://somafm.com/songs/deepspaceone.json) |
| 60 | Drone Zone | 200 | [Both fields parsed](https://somafm.com/songs/dronezone.json) |
