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

1. Install the `esp32` board package by Espressif Systems.
2. Install `Adafruit NeoPixel` from Library Manager.
3. Open `WS2812B_Rainbow.ino`.
4. Select **Tools > Board > ESP32 Arduino > NodeMCU-32S**.
5. Select the board's COM port and upload.
6. Open Serial Monitor at **115200 baud** for startup addresses and hotspot details.

## First Connection

The controller always starts a WPA2 recovery/setup hotspot with a unique six-character suffix. For a hotspot named `LED-Controller-A1B2C3`, the password is `led-A1B2C3`.

1. Connect a phone or computer to the `LED-Controller-XXXXXX` Wi-Fi network.
2. Open `http://192.168.4.1` in a browser.
3. Open the **Network** tab and save the home Wi-Fi credentials.
4. After restart, use `http://led-controller.local` or the IP shown in Serial Monitor.

`localhost` means the phone or computer itself, so it cannot address the ESP32. The `.local` hostname or ESP32 IP is the local-network equivalent.

## Controls

- 12 effects: off, solid, rainbow, gradient, wipe, theater chase, comet, scanner, twinkle, confetti, breathe, and fire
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
| `POST` | `/api/system` | Restart, forget Wi-Fi, or factory reset |

The API is intended for a trusted private LAN. It is rate-limited and does not enable cross-origin access, but it does not provide TLS or user accounts.

## Validation

Compile from a terminal with the Arduino IDE-bundled CLI:

```powershell
& 'C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe' compile --warnings all --fqbn esp32:esp32:nodemcu-32s 'C:\Users\Nirag\WS2812B_Rainbow'
```

Run the host-side interface and firmware contract:

```powershell
node --test .\WS2812B_Rainbow\tests\controller_contract.test.mjs
```