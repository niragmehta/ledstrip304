# Lumen 275 ESP32 LED Controller

Self-hosted controller for 275 WS2812B-compatible RGB LEDs on an ESP32 NodeMCU-32S. The browser interface and all assets are stored in the firmware, so normal operation does not require an internet connection or cloud service.

## Hardware

- ESP32 NodeMCU-32S, with LED data connected to `P23` / GPIO23
- 275 WS2812B-compatible LEDs
- External regulated 5 V LED supply
- 330-470 ohm resistor in series with the data wire
- 1000 uF or larger capacitor across LED `+5V` and `GND`
- 3.3 V-to-5 V logic level shifter recommended for reliable data
- Common ground between the ESP32 and LED power supply

At maximum white, 275 LEDs can theoretically require approximately 16.5 A. The controller defaults to a 4 A software current limit, but this is not a replacement for a correctly sized power supply, wiring, power injection, and fuse. Do not supply the strip through the ESP32 board.

## Arduino IDE

1. Install the `esp32` board package by Espressif Systems (3.1.0 or newer, for Matter).
2. Install `Adafruit NeoPixel` from Library Manager.
3. Open `WS2812B_Rainbow.ino`.
4. Select **Tools > Board > ESP32 Arduino > ESP32 Dev Module** — *not* NodeMCU-32S. The NodeMCU-32S board definition hardcodes a 1.25 MB app partition and offers no partition scheme menu, so the Matter build cannot fit. ESP32 Dev Module is identical for this chip and exposes the setting.
5. Select **Tools > Partition Scheme > Huge APP (3MB No OTA/1MB SPIFFS)**. Required — the firmware is about 1.9 MB, well past the 1.25 MB default.
6. Enable **Tools > Erase All Flash Before Sketch Upload**. This clears stale Matter and Wi-Fi data from NVS, and also erases any saved settings.
7. Select the board's COM port and upload.
8. Open Serial Monitor at **115200 baud** for startup addresses, hotspot details, and the Matter pairing code.

## First Connection

The controller starts a WPA2 recovery/setup hotspot with a unique six-character suffix. For a hotspot named `LED-Controller-A1B2C3`, the password is `led-A1B2C3`. The hotspot normally stays up even once connected to home Wi-Fi, so a bad credential save is always recoverable — the one exception is Matter mode, described below.

1. Connect a phone or computer to the `LED-Controller-XXXXXX` Wi-Fi network.
2. Open `http://192.168.4.1` in a browser.
3. Open the **Network** tab and save the home Wi-Fi credentials.
4. After restart, use `http://led-controller.local` or the IP shown in Serial Monitor.

`localhost` means the phone or computer itself, so it cannot address the ESP32. The `.local` hostname or ESP32 IP is the local-network equivalent.

## Matter (Apple Home, Alexa, Google Home)

Matter support is **off by default** and must be enabled from the **Matter** tab. It exposes the strip as a colour light supporting on/off, brightness, colour, and colour temperature.

Enabling it has one significant trade-off: **the setup hotspot is turned off while Matter is active.** Matter and the hotspot cannot share the ESP32's radio, so the controller boots straight onto your saved Wi-Fi network. If it cannot connect within 20 seconds it raises the hotspot again by itself, so a bad or missing network never strands the device. `led-controller.local` is also unavailable in Matter mode — reach the controller by IP.

1. Save your home Wi-Fi credentials on the **Network** tab first. Matter cannot be enabled without them.
2. Open the **Matter** tab, tick **Matter support**, and save. The controller restarts.
3. Add an accessory in your smart home app and enter the pairing code shown on the Matter tab.

Setting a colour from a smart home app switches the strip to the Solid effect, since a colour is not visible while an animated effect is running. Brightness and on/off leave the current effect alone. If automatic effect cycling is enabled, it will overwrite colours set from the app.

Two limitations worth knowing:

- **The pairing code is not unique to this device.** It is a constant built into the Arduino Matter library and shared by every device using it. Anyone on your network can pair with the controller while it is unpaired, so pair it promptly after enabling Matter.
- **On a plain ESP32, Bluetooth commissioning is unavailable** — Espressif compiles it out for this chip. Commissioning happens over your existing Wi-Fi network instead, which some smart home apps handle less reliably than the usual Bluetooth flow.

To stop advertising without losing anything, untick the toggle — the pairing stays intact and the accessory simply goes unreachable, ready to be removed in your app. A factory reset erases the pairing, the saved Wi-Fi network, and all lighting settings.

## Controls

- 11 effects: solid, rainbow, gradient, wipe, theater chase, comet, scanner, twinkle, confetti, breathe, and fire (use the power toggle to turn output off)
- 8 palettes plus custom primary and secondary colors
- Brightness, speed, intensity, direction, and mirrored output
- Configurable first and last pixel within the 275-LED strip
- Automatic effect cycling
- Software current limit with live estimated draw
- Eight one-tap scenes and an animated browser preview
- Persistent lighting and Wi-Fi settings
- Wi-Fi scan/setup, health metrics, restart, network reset, and factory reset

## Local API

The interface uses same-origin form-encoded requests. All responses are JSON.

| Method | Route | Purpose |
| --- | --- | --- |
| `GET` | `/api/state` | Current lighting state |
| `POST` | `/api/state` | Validated partial or complete state update |
| `GET` | `/api/status` | Network, memory, uptime, brightness, and current status |
| `GET` | `/api/networks` | Start or retrieve an asynchronous Wi-Fi scan |
| `POST` | `/api/network` | Save Wi-Fi credentials and restart |
| `POST` | `/api/matter` | Enable or disable Matter and restart |
| `POST` | `/api/system` | Restart, forget Wi-Fi, or factory reset |

The API is intended for a trusted private LAN. It is rate-limited and does not enable cross-origin access, but it does not provide TLS or user accounts.

## Validation

Compile from a terminal with the Arduino IDE-bundled CLI:

```powershell
& 'C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe' compile --warnings all --fqbn esp32:esp32:esp32:PartitionScheme=huge_app 'C:\Users\Nirag\WS2812B_Rainbow'
```

Both parts matter: the board must be `esp32` (Dev Module) rather than `nodemcu-32s`, which rejects the `PartitionScheme` option entirely, and `huge_app` is required because the build overflows the default partition.

Run the host-side interface and firmware contract:

```powershell
node --test .\WS2812B_Rainbow\tests\controller_contract.test.mjs
```