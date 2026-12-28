# Porthole Link

Play a local audio file on the TV without a network. The board accepts one Bluetooth Low Energy connection at a time. The app sends the audio you choose and has a two-second speaker check. It does not need a microphone, a login, Wi-Fi or a server.

| iPhone | Mac |
| --- | --- |
| <img src="../docs/link-phone.png" width="285" alt="Porthole Link running in the iPhone simulator"> | <img src="../docs/link-mac.png" width="331" alt="Porthole Link controls on a Mac"> |

## Set up once

**On the prepared Mac**, open **Porthole Link.app** beside Preview.html. For a fresh checkout, install Xcode and run `scripts/build-link.sh` from the project root. The script signs the result locally for this Mac. It needs no Apple Team. For an app built elsewhere, rebuild locally from source.

**On an iPhone**, use the supplied [Xcode project](PortholeLink.xcodeproj) once to install your own copy. The simulator verifies the layout. Pairing needs the physical phone.

1. Open `link/PortholeLink.xcodeproj` in Xcode on the Mac. Connect and trust the iPhone. Select it as the run destination.
2. Select the blue project, the PortholeLink target, then **Signing & Capabilities**. Leave automatic signing on and choose your Team. A Personal Team can be used for testing. If the identifier is unavailable, change `dev.arnay.portholelink` to your own unique identifier.
3. Click **Run**. Follow Apple’s trusted-device and Developer Mode prompts if they appear. The phone can be disconnected after installation. Free Personal Team provisioning expires after seven days. Rebuild and run the app again to renew it. See [Apple’s device guide](https://developer.apple.com/documentation/xcode/running-your-app-in-simulator-or-on-a-device) and [Personal Team limits](https://developer.apple.com/support/compare-memberships/).

## Play

1. On the TV choose **Sound → Bluetooth**. Leave that page visible. In Porthole Link, click **Find TV**, grant Bluetooth access and select the matching name. No pairing in the speaker settings menu is needed.
2. When the system asks, enter the six digits on the TV. Each connection gets a fresh code. The screenshots use sample values.
3. Start at a low volume on the TV. Tap **Test speaker**, then **Choose file** and **Play**. A file stored only in a cloud service may need downloading to the phone beforehand. Use your own unprotected audio. Keep the app in the foreground during playback.
4. The red needle lets you seek. The round side buttons skip 15 seconds. Tap **Keep on** on the TV to return to either animation or a game. **Effects off** silences touch and game sounds.
5. **Disconnect** ends the phone connection. Choose **Sound → Bluetooth → Stop** on the TV to end advertising. Turning off the TV also ends the session.

| Find the TV | Enter the code | Listen |
| --- | --- | --- |
| ![Device name](../docs/bluetooth.png) | ![Pairing code example](../docs/pair.png) | ![Output meter](../docs/link.png) |

If the device is missing, confirm the board is advertising, disconnect any other client, keep both devices close and tap **Find TV** again. If a connection stalls after a reboot, close the old session and reconnect with the new code. If your OS retained a stale entry, remove it from Bluetooth settings and try again.

### What plays

This app sends selected files. An ESP32-S3 [lacks Classic A2DP and LE Audio](https://docs.espressif.com/projects/esp-adf/en/latest/solution-center/bluetooth-audio.html), so iPhone and Mac system audio cannot be routed to it through the Bluetooth output menu. For Spotify, Apple Music or other app audio, connect a data cable to a Mac or compatible USB host phone and select **Sound → USB speaker** on the TV. Phone power limits vary.

### What was tested

`npm run test:phone` on a Mac converts a local stereo sweep with the app’s AVFoundation code, transmits it in 20, 64, 182 and 244-byte writes through a test harness and decodes it with the actual ESP32 C++ receiver. `EXTENDED_AUDIO=1 npm run test:phone` also checks 48 kHz mono AIFF, M4A, MP3 and FLAC generated with FFmpeg. An additional test passes the Swift writes into the C++ queue and sends its real progress reports back to Swift. With simulated loss and 30 ms connection events, 64-byte and 182-byte writes recovered without a refill at the tested rates. A slow 20-byte link limited to five writes per event preserved all samples with 21 refills. Its throughput is below the stream rate. These tests check the data path without Bluetooth hardware. Pairing dialogs, radio conditions and sound from the actual speaker still need a device test.

### Protocol for maintenance

- Service `1BCEB403-7213-41F6-9F48-7940B3718E0D`. Input and status replace `B403` with `B404` and `B405` respectively. The phone reads the protected status characteristic to request OS pairing, then subscribes. The TV requests authenticated, encrypted [LE Secure Connections](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/ble/smp.html) with a displayed passkey. No pairing keys are saved on the board.
- A new nonzero transfer token resets the queue. Start uses `[1, token]`. Data uses `[2, token, block index LE32, offset U8, payload]`. Each block is independently decodable [IMA ADPCM](https://wiki.multimedia.cx/index.php/IMA_ADPCM) with 320 mono samples at 16 kHz. The 163 bytes are a signed little-endian 16-bit starting sample, an index and 319 low-first nibbles with a final zero pad. End uses `[3, token, block count LE32]`. Stop uses `[4]`.
- Status has 12 bytes. Version, token, state and free slots are followed by next expected index LE32, queued blocks, running flag and underrun count LE16. States 0, 1, 2 mean waiting, ready and draining. Only completed in-order blocks count. Dropped fragments are retried starting at offset zero. The app uses [Core Bluetooth backpressure](https://developer.apple.com/documentation/corebluetooth/cbperipheral/cansendwritewithoutresponse), accepts cumulative replies, limits unacknowledged data to 16 blocks and targets a queue of 40 blocks.
- The TV buffers at most 128 blocks in PSRAM, starts at 15 blocks or an explicit end marker, and interpolates to the speaker’s 48 kHz clock. The phone [decodes and resamples](https://developer.apple.com/documentation/technotes/tn3136-avaudioconverter-performing-sample-rate-conversions) one small window at a time and holds the compressed track in memory for seeking. The TV never receives another file format or writes the track to storage.
