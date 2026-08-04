# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

ESP32 (NodeMCU-32S) Arduino sketch driving 275 WS2812B LEDs on GPIO23, serving a self-hosted web UI. The entire browser interface is compiled into the firmware — the device never needs internet access.

## Commands

Compile (Arduino IDE's bundled CLI — adjust the path for your platform):

```
arduino-cli compile --warnings all --fqbn esp32:esp32:esp32:PartitionScheme=huge_app <sketch-dir>
```

**Note the board changed from `nodemcu-32s` to `esp32` (ESP32 Dev Module).** This is not a preference — `nodemcu-32s` hardcodes `build.partitions=default` with a 1,310,720-byte app limit and **exposes no `PartitionScheme` menu at all**, so `huge_app` is unreachable from that target and `--fqbn esp32:esp32:nodemcu-32s:PartitionScheme=huge_app` fails outright with `invalid option 'PartitionScheme'`. The generic ESP32 Dev Module target is pin- and chip-identical for a NodeMCU-32S and does expose the menu. In the IDE: **Tools > Board > ESP32 Dev Module**, then **Tools > Partition Scheme > Huge APP (3MB No OTA/1MB SPIFFS)**.

Measured with Matter enabled: **1,882,032 bytes of flash (59% of `huge_app`) and 111,188 bytes of static RAM (33%), leaving ~216 KB for the heap.** The flash figure is the decisive one — it is comfortably over `nodemcu-32s`'s 1,310,720-byte ceiling and would never link there. `huge_app` buys 3 MB of app space at the cost of OTA, and leaves only 20 KB of NVS shared between this sketch's `ledctrl` namespace and Matter's fabric/certificate storage. Flashing also needs "Erase All Flash Before Sketch Upload" enabled, which wipes saved settings and Wi-Fi credentials.

Run the contract tests:

```
node --test tests/controller_contract.test.mjs
```

Single test: `node --test --test-name-pattern '<substring>' tests/controller_contract.test.mjs`

Requires the `esp32` board package and the `Adafruit NeoPixel` library. Serial Monitor at 115200 baud prints the AP credentials and both IP addresses at boot.

**Sketch folder naming:** the Arduino IDE requires the containing folder to be named `WS2812B_Rainbow` to match `WS2812B_Rainbow.ino`. The repo directory already matches, so it compiles and uploads in place — pass the sketch directory itself, not a copy. Note that `arduino-cli` resolves symlinked sketch directories to their real path and then derives the expected `.ino` name from *that*, so a renamed symlink is not a workaround if the underlying folder ever diverges again.

Flash with:

```
arduino-cli compile --upload -p <port> --fqbn esp32:esp32:esp32:PartitionScheme=huge_app,EraseFlash=all <sketch-dir>
```

## Architecture

Translation units, with a deliberate one-way dependency:

- **`ControllerState.h`** — plain-data struct plus the `Effect`/`Palette` enums, their name tables, string parsers, `operator==`, and `sanitizeState()`. Header-only, depends on nothing else.
- **`LedEngine`** — renders state to pixels. Takes `const ControllerState&`; never mutates it.
- **`MatterMapping.h`** — pure conversions between Matter attribute values and `ControllerState` values. Header-only, no project dependencies.
- **`MatterBridge`** — owns the Matter endpoint. Speaks *only* Matter primitives; deliberately does not include `ControllerState.h`.
- **`WebController`** — owns HTTP, Wi-Fi, NVS persistence, and the Matter lifecycle. The *only* writer of `ControllerState`.
- **`web_ui.h`** — the whole UI (HTML/CSS/JS) as one `PROGMEM` raw string literal.

`WS2812B_Rainbow.ino` instantiates the top-level objects and does nothing but pump `webController.loop()` and `ledEngine.render()`.

Everything the sketch owns is cooperative on the single Arduino loop — no RTOS tasks of our own, no `delay()`. Both `loop()` methods must return promptly. Matter is the one exception, and it is quarantined: see below. `LedEngine::render()` self-throttles to a frame interval derived from `speed`; `WebController::loop()` drives the DNS server, HTTP server, reconnect timer, auto-cycle timer, debounced NVS save, and deferred restart off a single `millis()` read.

### Rendering pipeline

`renderEffect()` dispatches to a per-effect method that writes 24-bit colors into `frame_[LED_COUNT]`. Effects address pixels *logically* via `setLogicalPixel()`, which applies segment offset, `reverse`, and `mirror` — so no effect needs to know about those features. `activeLength()` reports the logical length (halved when mirrored).

`outputFrame()` then runs two passes over the buffer: the first sums gamma-corrected channels to estimate current draw, and if that exceeds `currentLimitMa` it scales `effectiveBrightness_` down proportionally; the second pass applies that brightness and pushes to the strip. `effectiveBrightness` and `estimatedCurrentMa` are surfaced through `/api/status`.

Stateful effects (`fire` uses `heat_`, `twinkle`/`confetti` fade the previous frame) rely on `resetEffect()` being called on effect or power change.

### API conventions

Requests are same-origin form-encoded; all responses are JSON built by hand-concatenating `String`. Every handler goes through `sendJson`/`sendError`.

- `allowMutation()` rate-limits writes off a single shared timestamp — 75 ms default, 1000 ms for network and system actions. It sends the 429 itself, so callers just `return` on false.
- **`segmentStart`/`segmentEnd` are 1-based over the wire and 0-based internally.** Conversion happens in `handleSetState()` and `stateJson()`. Don't lose the `± 1`.
- Partial updates: `handleSetState()` copies current state, applies only present args, validates, then commits through `sanitizeState()`. Validation failures return 400 without touching live state.
- Restarts are deferred (`scheduleRestart()` sets a deadline ~1.2 s out) so the response can flush first.

### Persistence

NVS via `Preferences` under namespace `ledctrl`. Keys are abbreviated (`bright`, `segStart`, `currentMa`) because **NVS keys are capped at 15 characters** — keep new ones short. Writes are debounced by `SAVE_DELAY_MS` after `markStateChanged()`.

`SETTINGS_VERSION` gates the load: on mismatch the whole struct resets to defaults. Bump it whenever the persisted shape changes incompatibly.

### Networking

By default runs `WIFI_AP_STA` — the setup hotspot stays up even when connected to home Wi-Fi, so a bad credential save is always recoverable. AP SSID/password derive from the eFuse MAC (`LED-Controller-A1B2C3` / `led-A1B2C3`). A wildcard DNS server plus the `handleNotFound()` redirect form a captive portal. mDNS (`led-controller.local`) is started and torn down as station connectivity changes.

**Matter mode is the exception and inverts most of that** — see below.

### Matter

Opt-in, off by default, stored in the `matterOn` preference. Enabling it costs the always-on hotspot, which is why it is a deliberate user choice rather than automatic.

**Matter and the softAP are mutually exclusive.** esp-matter and Arduino's softAP both try to create the AP netif ([arduino-esp32#10391](https://github.com/espressif/arduino-esp32/issues/10391)), and esp-matter tears the softAP down whenever the station reconnects ([esp-matter#1401](https://github.com/espressif/esp-matter/issues/1401)). Both issues are open upstream. `matterOwnsNetwork()` is the single predicate enforcing the split; `startAccessPoint()` returns early when it is true, so the invariant is structural rather than conventional.

**On plain ESP32, BLE commissioning does not exist.** Espressif ships `CONFIG_ENABLE_CHIPOBLE=n` for this target, so the sketch must connect the station itself and commission on-network via the manual pairing code. That code comes from `Matter.getManualPairingCode()` and is a hardcoded constant shared by every Arduino Matter device — it is not unique to this controller, and the UI says so.

Boot is a non-blocking state machine (`MatterBoot`). `startNetwork()` starts the station and returns; `maintainNetwork()` calls `startMatter()` once `WL_CONNECTED`, or raises the hotspot after `MATTER_STA_TIMEOUT_MS` so stale credentials never strand the device. A bounded blocking wait here would stop `loop()`, so `LedEngine::render()` would never run and the strip would sit dark for the whole timeout.

**Threading — the rule that matters.** Matter attribute callbacks run on the CHIP FreeRTOS task, concurrently with the Arduino loop, and sketch-initiated setters re-enter those same callbacks synchronously on the loop task. So callbacks **only** record an intent into a `portMUX_TYPE`-guarded POD and return; `WebController::applyMatterIntent()` drains it from the loop. That is what keeps "WebController is the only writer of `ControllerState`" true. Never render, allocate, or read shared state from a callback.

Feedback loops are prevented by a **Matter-space shadow** — the exact integers last published or accepted — not by a suppress flag. A flag would be racy (a genuine command arriving mid-window is silently dropped) and would never settle, since RGB→HSV→RGB is lossy and an echo compared in RGB space oscillates forever.

Two upstream quirks are worked around in `MatterMapping.h` / `MatterBridge.cpp`: hue arrives as 0–254 but the core's converter reads `espHsvColor_t::h` as degrees (hence `matterHueToDegrees`), and `getBrightness()` goes stale after controller-initiated dimming because the library updates `colorHSV.v` without updating `brightnessLevel`.

`Matter.decommission()` is a whole-NVS factory reset that reboots inside the call, so it is folded into the existing `factory-reset` action and deferred via `pendingDecommission_` until the response has flushed.

## Working in `web_ui.h`

The file is one raw string delimited by `R"LEDUI(` ... `)LEDUI"`. Content must not contain that delimiter sequence. It is served with a strict CSP allowing only `'self'` and inline styles/scripts.

**No external resources.** No CDN links, no web fonts, no remote images — a test asserts the absence of `src`/`href` URLs, and the CSP would block them anyway.

UI element `id`s are the contract: `stateControls` maps each `id` directly to an API field name, so `collectState()` and `applyState()` need no translation layer. Renaming a control `id` silently breaks state sync *and* trips the test that enumerates required ids.

The canvas preview (`previewPixel`) is an independent visual approximation written in JS — it does **not** share code with `LedEngine`. Changing a C++ effect will not update the preview, and it isn't expected to match pixel-for-pixel.

`syncing` guards `applyState()` from re-triggering `scheduleStateUpdate()` through change events. Writes are debounced 110 ms.

## Adding an effect or palette

Identifier lists are duplicated across files by necessity. Adding one effect means touching all of these:

1. `ControllerState.h` — enum entry, `EFFECT_COUNT`, and the `names[]` table (order must match the enum exactly).
2. `LedEngine.h` / `.cpp` — the `render*` method plus its `switch` case.
3. `web_ui.h` — an `<option>` in `#effect`, an entry in `effectLabels`, and a branch in `previewPixel()`.

Palettes additionally need the 4-color stop array in `LedEngine.cpp`'s `PALETTES[][4]` and a matching hex array in the JS `palettes` object — kept in the same order as the `Palette` enum, since `paletteColor()` indexes `PALETTES` by the enum value.

Auto-cycle walks the enum by index and wraps to `Effect::Solid` (index 0), so new effects join the rotation automatically.

There is no `Effect::Off` — `power` already expresses that, and having both made Matter's on/off ambiguous (the Home app would report "on" while the strip stayed dark). Note that removing an enum entry shifts every persisted effect index, which is why that change required a `SETTINGS_VERSION` bump.

## Tests

`tests/controller_contract.test.mjs` runs on the host under `node --test`. It does **not** execute firmware — it reads the source files and asserts on their text (regex and substring matches). It pins the hardware constants, the route list, required UI control ids, the offline-only constraint, and a few specific behaviors that were previously regressed.

Consequence: renaming a function, control id, or local variable that a test names will fail the suite even though the code is correct. Update the assertion when the rename is intentional; treat an unexpected failure as a real contract break.
