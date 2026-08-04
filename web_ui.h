#pragma once

#include <Arduino.h>

const char WEB_UI[] PROGMEM = R"LEDUI(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <meta name="theme-color" content="#171a1d">
  <title>Lumen 275</title>
  <style>
    :root {
      color-scheme: light;
      --ink: #171a1d;
      --muted: #626970;
      --paper: #f3f5f2;
      --surface: #ffffff;
      --line: #d8ddd8;
      --coral: #e6533d;
      --teal: #167f82;
      --yellow: #d7a21d;
      --blue: #245d78;
      --green: #387a55;
      --danger: #a62f2f;
      --radius: 6px;
      --shadow: 0 12px 32px rgba(23, 26, 29, .08);
    }

    * { box-sizing: border-box; }

    body {
      margin: 0;
      min-width: 320px;
      color: var(--ink);
      background-color: var(--paper);
      background-image:
        linear-gradient(rgba(23, 26, 29, .035) 1px, transparent 1px),
        linear-gradient(90deg, rgba(23, 26, 29, .035) 1px, transparent 1px);
      background-size: 28px 28px;
      font-family: Bahnschrift, "Trebuchet MS", sans-serif;
      letter-spacing: 0;
    }

    button, input, select { font: inherit; letter-spacing: 0; }
    button, input, select { min-height: 42px; }
    button { cursor: pointer; }
    button:disabled { cursor: wait; opacity: .55; }
    :focus-visible { outline: 3px solid rgba(36, 93, 120, .35); outline-offset: 2px; }

    .app { width: min(1180px, calc(100% - 32px)); margin: 0 auto 48px; }

    .topbar {
      min-height: 86px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 24px;
      border-bottom: 1px solid var(--line);
    }

    .eyebrow {
      margin: 0 0 4px;
      color: var(--teal);
      font-size: 11px;
      font-weight: 800;
      text-transform: uppercase;
    }

    h1 { margin: 0; font-size: 26px; line-height: 1.1; }
    h2 { margin: 0; font-size: 19px; }
    h3 { margin: 0; font-size: 15px; }
    p { margin: 0; }

    .header-actions { display: flex; align-items: center; gap: 16px; }
    .connection { display: inline-flex; align-items: center; gap: 8px; color: var(--muted); font-size: 13px; }
    .connection::before { content: ""; width: 9px; height: 9px; border-radius: 50%; background: var(--yellow); }
    .connection.online::before { background: var(--green); }
    .connection.offline::before { background: var(--danger); }

    .power-wrap { display: flex; align-items: center; gap: 9px; font-weight: 700; }
    .switch { position: relative; width: 48px; height: 26px; flex: 0 0 auto; }
    .switch input { position: absolute; opacity: 0; width: 1px; height: 1px; }
    .switch-track { position: absolute; inset: 0; border-radius: 20px; background: #aab0ad; transition: background .2s; }
    .switch-track::after { content: ""; position: absolute; width: 20px; height: 20px; left: 3px; top: 3px; border-radius: 50%; background: white; transition: transform .2s; box-shadow: 0 1px 4px rgba(0, 0, 0, .25); }
    .switch input:checked + .switch-track { background: var(--coral); }
    .switch input:checked + .switch-track::after { transform: translateX(22px); }

    .preview-band {
      margin: 24px 0 0;
      overflow: hidden;
      border: 1px solid #252a2e;
      border-radius: var(--radius);
      background: #111416;
      box-shadow: var(--shadow);
    }

    #ledPreview { display: block; width: 100%; height: 170px; }

    .preview-meta {
      display: grid;
      grid-template-columns: repeat(4, minmax(0, 1fr));
      gap: 1px;
      background: #30363a;
      border-top: 1px solid #30363a;
    }

    .preview-stat { min-width: 0; padding: 11px 14px; color: #e9eeeb; background: #1b1f22; }
    .preview-stat span { display: block; color: #9da8a2; font-size: 10px; font-weight: 700; text-transform: uppercase; }
    .preview-stat strong { display: block; margin-top: 3px; overflow: hidden; font-size: 14px; text-overflow: ellipsis; white-space: nowrap; }

    .tabs { display: flex; gap: 0; margin-top: 24px; overflow-x: auto; border-bottom: 1px solid var(--line); }
    .tab { min-width: 112px; padding: 13px 16px; border: 0; border-bottom: 3px solid transparent; color: var(--muted); background: transparent; font-weight: 700; }
    .tab[aria-selected="true"] { color: var(--ink); border-color: var(--coral); }

    .tab-panel { display: none; padding-top: 24px; }
    .tab-panel.active { display: block; animation: reveal .28s ease both; }
    @keyframes reveal { from { opacity: 0; transform: translateY(5px); } to { opacity: 1; transform: translateY(0); } }

    .workspace { display: grid; grid-template-columns: minmax(0, 1.25fr) minmax(300px, .75fr); gap: 28px; }
    .section { padding: 0 0 24px; }
    .section + .section { padding-top: 24px; border-top: 1px solid var(--line); }
    .section-head { display: flex; align-items: end; justify-content: space-between; gap: 16px; margin-bottom: 18px; }
    .section-head p { color: var(--muted); font-size: 12px; }
    .note { margin-top: 14px; color: var(--muted); font-size: 12px; line-height: 1.55; }
    .note strong { color: var(--ink); }
    .note code { padding: 1px 5px; border: 1px solid var(--line); border-radius: 4px; background: var(--surface); font-size: 11px; }

    .controls { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 16px; }
    .control { min-width: 0; }
    .control.wide { grid-column: 1 / -1; }
    .control label, .control-label { display: flex; justify-content: space-between; gap: 12px; margin-bottom: 7px; color: var(--muted); font-size: 12px; font-weight: 700; }
    .control output { color: var(--ink); font-variant-numeric: tabular-nums; }
    .control input[type="number"], .control input[type="password"], .control input[type="text"], .control select {
      width: 100%;
      border: 1px solid #bbc2bd;
      border-radius: var(--radius);
      padding: 8px 10px;
      color: var(--ink);
      background: var(--surface);
    }

    input[type="range"] { width: 100%; min-height: 24px; accent-color: var(--coral); }
    input[type="color"] { width: 100%; height: 52px; padding: 4px; border: 1px solid #bbc2bd; border-radius: var(--radius); background: var(--surface); }

    .check-row { display: flex; align-items: center; min-height: 42px; gap: 10px; padding: 8px 10px; border: 1px solid #bbc2bd; border-radius: var(--radius); background: var(--surface); }
    .check-row input { width: 18px; height: 18px; min-height: auto; accent-color: var(--teal); }

    .presets { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 10px; }
    .preset { min-height: 72px; display: grid; grid-template-columns: 38px 1fr; align-items: center; gap: 10px; padding: 10px; border: 1px solid var(--line); border-radius: var(--radius); text-align: left; background: var(--surface); }
    .preset:hover { border-color: var(--teal); transform: translateY(-1px); }
    .preset-swatch { width: 38px; height: 38px; border-radius: 50%; border: 3px solid white; box-shadow: 0 0 0 1px var(--line); }
    .preset strong, .preset small { display: block; }
    .preset small { margin-top: 3px; color: var(--muted); }

    .palette-grid { display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 10px; }
    .palette-button { min-height: 70px; padding: 8px; border: 1px solid var(--line); border-radius: var(--radius); background: var(--surface); }
    .palette-button.active { border-color: var(--ink); box-shadow: inset 0 0 0 1px var(--ink); }
    .palette-strip { display: block; height: 22px; margin-bottom: 8px; border-radius: 3px; }

    .button-row { display: flex; flex-wrap: wrap; gap: 10px; }
    .button { min-width: 116px; border: 1px solid var(--ink); border-radius: var(--radius); padding: 9px 14px; color: white; background: var(--ink); font-weight: 700; }
    .button.secondary { color: var(--ink); border-color: #aab2ad; background: var(--surface); }
    .button.danger { border-color: var(--danger); background: var(--danger); }

    .metrics { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); border: 1px solid var(--line); border-radius: var(--radius); overflow: hidden; }
    .metric { min-width: 0; padding: 16px; background: var(--surface); }
    .metric + .metric { border-left: 1px solid var(--line); }
    .metric span { display: block; color: var(--muted); font-size: 11px; text-transform: uppercase; }
    .metric strong { display: block; margin-top: 5px; overflow-wrap: anywhere; font-size: 16px; }

    .network-list { margin: 14px 0 0; padding: 0; list-style: none; border-top: 1px solid var(--line); }
    .network-list li { display: flex; justify-content: space-between; gap: 16px; padding: 10px 2px; border-bottom: 1px solid var(--line); }

    .toast {
      position: fixed;
      right: 18px;
      bottom: 18px;
      z-index: 10;
      width: min(360px, calc(100% - 36px));
      padding: 12px 14px;
      border-radius: var(--radius);
      color: white;
      background: var(--ink);
      box-shadow: var(--shadow);
      opacity: 0;
      visibility: hidden;
      pointer-events: none;
      transform: translateY(20px);
      transition: transform .24s ease, opacity .24s ease,
                  visibility 0s linear .24s;
    }
    .toast.show {
      opacity: 1;
      visibility: visible;
      pointer-events: auto;
      transform: translateY(0);
      transition-delay: 0s;
    }
    .toast.error { background: var(--danger); }

    @media (max-width: 820px) {
      .workspace { grid-template-columns: 1fr; }
      .palette-grid { grid-template-columns: repeat(2, minmax(0, 1fr)); }
      .metrics { grid-template-columns: 1fr; }
      .metric + .metric { border-left: 0; border-top: 1px solid var(--line); }
    }

    @media (max-width: 560px) {
      .app { width: min(100% - 20px, 1180px); }
      .topbar { align-items: flex-start; padding: 17px 0; }
      .header-actions { align-items: flex-end; flex-direction: column-reverse; gap: 8px; }
      #ledPreview { height: 150px; }
      .preview-meta { grid-template-columns: repeat(2, minmax(0, 1fr)); }
      .controls, .presets { grid-template-columns: 1fr; }
      .tabs { overflow-x: visible; }
      .tab { flex: 1 1 0; min-width: 0; padding-inline: 3px; font-size: 12px; }
    }

    @media (prefers-reduced-motion: reduce) {
      *, *::before, *::after { scroll-behavior: auto !important; transition: none !important; animation: none !important; }
    }
  </style>
</head>
<body>
  <div class="app">
    <header class="topbar">
      <div>
        <p class="eyebrow">Local lighting console</p>
        <h1 id="deviceTitle">Lumen 275</h1>
      </div>
      <div class="header-actions">
        <span id="connectionBadge" class="connection">Connecting</span>
        <div class="power-wrap">
          <span>Power</span>
          <label class="switch" title="LED power">
            <input id="power" type="checkbox" aria-label="LED power">
            <span class="switch-track"></span>
          </label>
        </div>
      </div>
    </header>

    <section class="preview-band" aria-label="LED preview">
      <canvas id="ledPreview" width="1100" height="170"></canvas>
      <div class="preview-meta">
        <div class="preview-stat"><span>Effect</span><strong id="previewEffect">--</strong></div>
        <div class="preview-stat"><span>Output</span><strong id="previewBrightness">--</strong></div>
        <div class="preview-stat"><span>Current</span><strong id="previewCurrent">--</strong></div>
        <div class="preview-stat"><span>Address</span><strong id="previewAddress">--</strong></div>
      </div>
    </section>

    <nav class="tabs" role="tablist" aria-label="Controller sections">
      <button class="tab" role="tab" aria-selected="true" aria-controls="effectsPanel" data-tab="effectsPanel">Effects</button>
      <button class="tab" role="tab" aria-selected="false" aria-controls="colorPanel" data-tab="colorPanel">Color</button>
      <button class="tab" role="tab" aria-selected="false" aria-controls="layoutPanel" data-tab="layoutPanel">Layout</button>
      <button class="tab" role="tab" aria-selected="false" aria-controls="networkPanel" data-tab="networkPanel">Network</button>
      <button class="tab" role="tab" aria-selected="false" aria-controls="matterPanel" data-tab="matterPanel">Matter</button>
      <button class="tab" role="tab" aria-selected="false" aria-controls="systemPanel" data-tab="systemPanel">System</button>
    </nav>

    <main>
      <section id="effectsPanel" class="tab-panel active" role="tabpanel">
        <div class="workspace">
          <div>
            <div class="section">
              <div class="section-head"><div><h2>Motion</h2><p>Live effect controls</p></div></div>
              <div class="controls">
                <div class="control wide">
                  <label for="effect">Effect</label>
                  <select id="effect">
                    <option value="solid">Solid</option>
                    <option value="rainbow">Rainbow sweep</option><option value="gradient">Gradient</option>
                    <option value="color-wipe">Color wipe</option><option value="theater">Theater chase</option>
                    <option value="comet">Comet</option><option value="scanner">Scanner</option>
                    <option value="twinkle">Twinkle</option><option value="confetti">Confetti</option>
                    <option value="breathe">Breathe</option><option value="fire">Fire</option>
                  </select>
                </div>
                <div id="solidColorControl" class="control wide" hidden>
                  <label for="solidPrimaryColor">Solid color</label>
                  <input id="solidPrimaryColor" type="color" value="#f24b3d">
                </div>
                <div class="control wide">
                  <label for="brightness"><span>Brightness</span><output id="brightnessValue">0</output></label>
                  <input id="brightness" type="range" min="0" max="255" value="64">
                </div>
                <div class="control">
                  <label for="speed"><span>Speed</span><output id="speedValue">45</output></label>
                  <input id="speed" type="range" min="1" max="100" value="45">
                </div>
                <div class="control">
                  <label for="intensity"><span>Intensity</span><output id="intensityValue">55</output></label>
                  <input id="intensity" type="range" min="1" max="100" value="55">
                </div>
              </div>
            </div>
          </div>
          <aside class="section">
            <div class="section-head"><div><h2>Scenes</h2><p>One-tap combinations</p></div></div>
            <div id="presets" class="presets"></div>
          </aside>
        </div>
      </section>

      <section id="colorPanel" class="tab-panel" role="tabpanel" hidden>
        <div class="section">
          <div class="section-head"><div><h2>Palette</h2><p>Color source for every compatible effect</p></div></div>
          <div id="paletteButtons" class="palette-grid"></div>
          <select id="palette" hidden aria-label="Palette">
            <option>custom</option><option>rainbow</option><option>sunset</option><option>ocean</option>
            <option>forest</option><option>candy</option><option>ice</option><option>lava</option>
          </select>
        </div>
        <div class="section">
          <div class="controls">
            <div class="control"><label for="primaryColor">Primary color</label><input id="primaryColor" type="color" value="#f24b3d"></div>
            <div class="control"><label for="secondaryColor">Secondary color</label><input id="secondaryColor" type="color" value="#20a4a8"></div>
          </div>
        </div>
      </section>

      <section id="layoutPanel" class="tab-panel" role="tabpanel" hidden>
        <div class="workspace">
          <div class="section">
            <div class="section-head"><div><h2>Pixel layout</h2><p>Address range 1 to 275</p></div></div>
            <div class="controls">
              <div class="control"><label for="segmentStart">First pixel</label><input id="segmentStart" type="number" min="1" max="275" value="1"></div>
              <div class="control"><label for="segmentEnd">Last pixel</label><input id="segmentEnd" type="number" min="1" max="275" value="275"></div>
              <div class="control"><label class="control-label" for="reverse">Direction</label><label class="check-row"><input id="reverse" type="checkbox"> Reverse output</label></div>
              <div class="control"><label class="control-label" for="mirror">Symmetry</label><label class="check-row"><input id="mirror" type="checkbox"> Mirror from center</label></div>
            </div>
          </div>
          <aside class="section">
            <div class="section-head"><div><h2>Automation</h2><p>Timing and electrical guardrail</p></div></div>
            <div class="controls">
              <div class="control wide"><label for="autoCycleSeconds">Scene cycle, seconds</label><input id="autoCycleSeconds" type="number" min="0" max="3600" value="0"></div>
              <div class="control wide"><label for="currentLimitMa">Current limit, mA</label><input id="currentLimitMa" type="number" min="500" max="20000" step="100" value="4000"></div>
            </div>
          </aside>
        </div>
      </section>

      <section id="networkPanel" class="tab-panel" role="tabpanel" hidden>
        <div class="section">
          <div class="section-head"><div><h2>Connections</h2><p>Controller access points</p></div><button id="scanNetworks" class="button secondary" type="button">Scan networks</button></div>
          <div class="metrics">
            <div class="metric"><span>Wi-Fi</span><strong id="stationStatus">--</strong></div>
            <div class="metric"><span>Controller hotspot</span><strong id="apStatus">--</strong></div>
            <div class="metric"><span>Local hostname</span><strong>led-controller.local</strong></div>
          </div>
          <ul id="networkList" class="network-list"></ul>
        </div>
        <div class="section">
          <div class="section-head"><div><h2>Join Wi-Fi</h2><p>Credentials remain on this ESP32</p></div></div>
          <form id="networkForm" class="controls">
            <div class="control"><label for="wifiSsid">Network name</label><input id="wifiSsid" name="ssid" type="text" maxlength="32" list="networkOptions" required><datalist id="networkOptions"></datalist></div>
            <div class="control"><label for="wifiPassword">Password</label><input id="wifiPassword" name="password" type="password" minlength="8" maxlength="63" autocomplete="current-password"></div>
            <div class="control wide button-row"><button class="button" type="submit">Save and reconnect</button><button id="forgetNetwork" class="button secondary" type="button">Forget Wi-Fi</button></div>
          </form>
        </div>
      </section>

      <section id="matterPanel" class="tab-panel" role="tabpanel" hidden>
        <div class="section">
          <div class="section-head"><div><h2>Matter</h2><p>Apple Home, Alexa, and Google Home</p></div></div>
          <div class="metrics">
            <div class="metric"><span>Status</span><strong id="matterStatus">--</strong></div>
            <div class="metric"><span>Paired</span><strong id="matterCommissioned">--</strong></div>
            <div class="metric"><span>Pairing code</span><strong id="matterPairingCode">--</strong></div>
          </div>
          <p class="note">The controller appears as a colour light. Setting a colour from a smart home app switches the strip to the Solid effect so the colour is actually visible. Brightness and on/off leave the current effect alone.</p>
        </div>
        <div class="section">
          <div class="section-head"><div><h2>Enable Matter</h2><p>Requires a saved Wi-Fi network</p></div></div>
          <form id="matterForm" class="controls">
            <div class="control"><label class="control-label" for="matterEnabled">Matter support</label><label class="check-row"><input id="matterEnabled" type="checkbox"> Expose this controller to smart home apps</label></div>
            <div class="control wide button-row"><button class="button" type="submit">Save and restart</button></div>
          </form>
          <p class="note"><strong>The setup hotspot is turned off while Matter is on.</strong> Matter and the hotspot cannot share the radio, so the controller boots straight onto your Wi-Fi. If it cannot connect within 20 seconds it raises the hotspot again automatically, so a bad network never strands it. <code>led-controller.local</code> is also unavailable in Matter mode &mdash; reach the controller by its IP address.</p>
          <p class="note">Turning this off is the safe way to stop advertising: the pairing is left intact and the accessory simply goes unreachable, ready to remove from your smart home app. A factory reset erases the pairing, the saved Wi-Fi network, and every lighting setting.</p>
          <p class="note" id="matterCycleNote" hidden>Auto-cycle is running. Colours set from a smart home app will be overwritten the next time the effect rotates.</p>
          <p class="note">The pairing code is built into the Matter library and is <strong>not unique to this controller</strong>. Anyone on your network can pair with it while it is unpaired, so pair it as soon as you enable Matter.</p>
        </div>
      </section>

      <section id="systemPanel" class="tab-panel" role="tabpanel" hidden>
        <div class="section">
          <div class="section-head"><div><h2>Diagnostics</h2><p>Live controller health</p></div></div>
          <div class="metrics">
            <div class="metric"><span>Uptime</span><strong id="uptime">--</strong></div>
            <div class="metric"><span>Free memory</span><strong id="freeHeap">--</strong></div>
            <div class="metric"><span>Signal</span><strong id="signal">--</strong></div>
          </div>
        </div>
        <div class="section">
          <div class="section-head"><div><h2>Controller</h2><p>Maintenance actions</p></div></div>
          <div class="button-row"><button id="restart" class="button secondary" type="button">Restart ESP32</button><button id="factoryReset" class="button danger" type="button">Factory reset</button></div>
        </div>
      </section>
    </main>
  </div>

  <div id="toast" class="toast" role="status" aria-live="polite"></div>

  <script>
    const byId = (id) => document.getElementById(id);
    const stateControls = ['power', 'effect', 'palette', 'brightness', 'speed', 'intensity', 'primaryColor', 'secondaryColor', 'reverse', 'mirror', 'segmentStart', 'segmentEnd', 'autoCycleSeconds', 'currentLimitMa'];
    const effectLabels = { solid: 'Solid', rainbow: 'Rainbow sweep', gradient: 'Gradient', 'color-wipe': 'Color wipe', theater: 'Theater chase', comet: 'Comet', scanner: 'Scanner', twinkle: 'Twinkle', confetti: 'Confetti', breathe: 'Breathe', fire: 'Fire' };
    const palettes = {
      custom: ['#f24b3d', '#20a4a8'], rainbow: ['#ff0000', '#7fff00', '#00ffff', '#7f00ff'],
      sunset: ['#ff3b30', '#ff8c42', '#ffd166', '#6d214f'], ocean: ['#001b48', '#006994', '#00a8a8', '#7fdbda'],
      forest: ['#0b3d20', '#2d6a4f', '#74c69d', '#d8f3dc'], candy: ['#ff4d8d', '#7b2cbf', '#00b4d8', '#ffd166'],
      ice: ['#e8faff', '#8eecf5', '#48cae4', '#4361ee'], lava: ['#180000', '#b80c09', '#ff6b00', '#ffe66d']
    };
    const presets = [
      { name: 'Spectrum', detail: 'Rainbow / fluid', effect: 'rainbow', palette: 'rainbow', speed: 42, intensity: 58 },
      { name: 'Ember', detail: 'Fire / warm', effect: 'fire', palette: 'lava', speed: 58, intensity: 72 },
      { name: 'Deep water', detail: 'Gradient / cool', effect: 'gradient', palette: 'ocean', speed: 30, intensity: 50 },
      { name: 'Aurora', detail: 'Comet / forest', effect: 'comet', palette: 'forest', speed: 48, intensity: 67 },
      { name: 'Arcade', detail: 'Theater / candy', effect: 'theater', palette: 'candy', speed: 70, intensity: 80 },
      { name: 'Frost', detail: 'Twinkle / ice', effect: 'twinkle', palette: 'ice', speed: 24, intensity: 42 },
      { name: 'Pulse', detail: 'Breathe / custom', effect: 'breathe', palette: 'custom', speed: 38, intensity: 50 },
      { name: 'Blackout', detail: 'Output off', effect: 'solid', palette: 'custom', speed: 45, intensity: 55, power: false }
    ];

    let controllerState = null;
    let controllerStatus = null;
    let updateTimer = 0;
    let toastTimer = 0;
    let syncing = false;
    // Set once the user touches the Matter toggle, so the 4 s status poll does
    // not reset the checkbox out from under them before they press Save.
    let matterDirty = false;

    async function requestJson(path, options = {}) {
      const response = await fetch(path, { cache: 'no-store', ...options });
      const payload = await response.json().catch(() => ({}));
      if (!response.ok && response.status !== 202) throw new Error(payload.error || `Request failed (${response.status})`);
      return payload;
    }

    function formOptions(values) {
      return { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8' }, body: new URLSearchParams(values) };
    }

    function showToast(message, isError = false) {
      const toast = byId('toast');
      toast.textContent = message;
      toast.classList.toggle('error', isError);
      toast.classList.add('show');
      clearTimeout(toastTimer);
      toastTimer = setTimeout(() => toast.classList.remove('show'), 3200);
    }

    function setOnline(isOnline) {
      const badge = byId('connectionBadge');
      badge.textContent = isOnline ? 'Controller online' : 'Controller offline';
      badge.className = `connection ${isOnline ? 'online' : 'offline'}`;
    }

    function syncOutputs() {
      byId('brightnessValue').textContent = byId('brightness').value;
      byId('speedValue').textContent = byId('speed').value;
      byId('intensityValue').textContent = byId('intensity').value;
    }

    function syncEffectControls() {
      const effect = byId('effect');
      const isSolid = effect.value === 'solid';
      byId('solidColorControl').hidden = !isSolid;
      byId('solidPrimaryColor').value = byId('primaryColor').value;
    }

    function applyState(state) {
      syncing = true;
      controllerState = state;
      for (const id of stateControls) {
        const control = byId(id);
        const value = state[id];
        if (control.type === 'checkbox') control.checked = Boolean(value);
        else if (value !== undefined) control.value = value;
      }
      syncOutputs();
      syncEffectControls();
      renderPaletteButtons();
      byId('previewEffect').textContent = effectLabels[state.effect] || state.effect;
      syncing = false;
    }

    function collectState() {
      return Object.fromEntries(stateControls.map((id) => {
        const control = byId(id);
        return [id, control.type === 'checkbox' ? (control.checked ? '1' : '0') : control.value];
      }));
    }

    function scheduleStateUpdate() {
      if (syncing) return;
      syncOutputs();
      syncEffectControls();
      clearTimeout(updateTimer);
      updateTimer = setTimeout(updateState, 110);
    }

    async function updateState() {
      try {
        const state = await requestJson('/api/state', formOptions(collectState()));
        applyState(state);
        setOnline(true);
      } catch (error) {
        showToast(error.message, true);
        setOnline(false);
      }
    }

    async function refreshState() {
      try {
        applyState(await requestJson('/api/state'));
        setOnline(true);
      } catch (error) {
        setOnline(false);
      }
    }

    function formatUptime(seconds) {
      const days = Math.floor(seconds / 86400);
      const hours = Math.floor((seconds % 86400) / 3600);
      const minutes = Math.floor((seconds % 3600) / 60);
      return days ? `${days}d ${hours}h` : `${hours}h ${minutes}m`;
    }

    function applyStatus(status) {
      controllerStatus = status;
      byId('deviceTitle').textContent = status.deviceName || 'Lumen 275';
      byId('previewBrightness').textContent = `${status.effectiveBrightness} / 255`;
      byId('previewCurrent').textContent = `${status.estimatedCurrentMa} mA`;
      byId('previewAddress').textContent = status.stationConnected ? status.stationIp : status.apIp;
      byId('stationStatus').textContent = status.stationConnected ? `${status.stationSsid} / ${status.stationIp}` : 'Not connected';
      byId('apStatus').textContent = `${status.apSsid} / ${status.apIp}`;
      byId('uptime').textContent = formatUptime(status.uptimeSeconds);
      byId('freeHeap').textContent = `${Math.round(status.freeHeap / 1024)} KB`;
      byId('signal').textContent = status.stationConnected ? `${status.rssi} dBm` : 'Access point mode';
      applyMatterStatus(status);
    }

    function applyMatterStatus(status) {
      if (!matterDirty) byId('matterEnabled').checked = Boolean(status.matterEnabled);
      byId('matterStatus').textContent = !status.matterEnabled ? 'Off'
        : status.matterActive ? 'Running' : 'Enabled / waiting for Wi-Fi';
      byId('matterCommissioned').textContent = !status.matterActive ? '--'
        : status.matterCommissioned ? 'Paired' : 'Ready to pair';
      byId('matterPairingCode').textContent = status.matterPairingCode || '--';
      byId('matterCycleNote').hidden = !(status.matterActive && Number(byId('autoCycleSeconds').value) > 0);
    }

    async function refreshStatus() {
      try { applyStatus(await requestJson('/api/status')); setOnline(true); } catch (error) { setOnline(false); }
    }

    function renderPresets() {
      byId('presets').innerHTML = presets.map((preset, index) => {
        const colors = palettes[preset.palette];
        const swatch = `linear-gradient(135deg, ${colors.join(',')})`;
        return `<button class="preset" type="button" data-preset="${index}"><span class="preset-swatch" style="background:${swatch}"></span><span><strong>${preset.name}</strong><small>${preset.detail}</small></span></button>`;
      }).join('');
      byId('presets').addEventListener('click', (event) => {
        const button = event.target.closest('[data-preset]');
        if (!button) return;
        const preset = presets[Number(button.dataset.preset)];
        for (const [key, value] of Object.entries(preset)) if (key !== 'power' && byId(key)) byId(key).value = value;
        byId('power').checked = preset.power !== false;
        syncEffectControls();
        scheduleStateUpdate();
      });
    }

    function renderPaletteButtons() {
      byId('paletteButtons').innerHTML = Object.entries(palettes).map(([name, colors]) => {
        const active = byId('palette').value === name ? ' active' : '';
        return `<button class="palette-button${active}" type="button" data-palette="${name}"><span class="palette-strip" style="background:linear-gradient(90deg,${colors.join(',')})"></span>${name[0].toUpperCase() + name.slice(1)}</button>`;
      }).join('');
    }

    function selectTab(tabId) {
      document.querySelectorAll('.tab').forEach((tab) => tab.setAttribute('aria-selected', String(tab.dataset.tab === tabId)));
      document.querySelectorAll('.tab-panel').forEach((panel) => {
        const active = panel.id === tabId;
        panel.classList.toggle('active', active);
        panel.hidden = !active;
      });
    }

    async function scanNetworks() {
      const button = byId('scanNetworks');
      button.disabled = true;
      try {
        let result = await requestJson('/api/networks');
        if (result.scanning) {
          showToast('Scanning Wi-Fi networks');
          await new Promise((resolve) => setTimeout(resolve, 1800));
          result = await requestJson('/api/networks');
        }
        const networks = result.networks || [];
        byId('networkOptions').innerHTML = networks.map((network) => `<option value="${network.ssid.replaceAll('&', '&amp;').replaceAll('"', '&quot;')}"></option>`).join('');
        byId('networkList').innerHTML = networks.slice(0, 8).map((network) => `<li><span>${network.ssid}</span><strong>${network.rssi} dBm${network.secure ? ' / secured' : ''}</strong></li>`).join('');
        showToast(`${networks.length} network${networks.length === 1 ? '' : 's'} found`);
      } catch (error) { showToast(error.message, true); }
      finally { button.disabled = false; }
    }

    function hexToRgb(hex) {
      const value = Number.parseInt(hex.slice(1), 16);
      return [(value >> 16) & 255, (value >> 8) & 255, value & 255];
    }

    function mix(first, second, amount) {
      return first.map((channel, index) => Math.round(channel + (second[index] - channel) * amount));
    }

    function hsv(hue, saturation = 1, value = 1) {
      const section = hue * 6;
      const chroma = value * saturation;
      const middle = chroma * (1 - Math.abs(section % 2 - 1));
      const pairs = [[chroma, middle, 0], [middle, chroma, 0], [0, chroma, middle], [0, middle, chroma], [middle, 0, chroma], [chroma, 0, middle]];
      const rgb = pairs[Math.floor(section) % 6];
      const offset = value - chroma;
      return rgb.map((channel) => Math.round((channel + offset) * 255));
    }

    function paletteRgb(position) {
      if (!controllerState) return [30, 30, 30];
      if (controllerState.palette === 'custom') return mix(hexToRgb(controllerState.primaryColor), hexToRgb(controllerState.secondaryColor), (Math.sin(position * Math.PI * 2) + 1) / 2);
      if (controllerState.palette === 'rainbow') return hsv((position % 1 + 1) % 1);
      const colors = palettes[controllerState.palette].map(hexToRgb);
      const scaled = ((position % 1 + 1) % 1) * colors.length;
      return mix(colors[Math.floor(scaled) % colors.length], colors[(Math.floor(scaled) + 1) % colors.length], scaled % 1);
    }

    function previewPixel(index, time) {
      if (!controllerState || !controllerState.power) return [10, 12, 13];
      const position = index / 275;
      const motion = time * (controllerState.speed / 100) * .00025;
      let color = paletteRgb(position + motion);
      const head = (motion * 14) % 1;
      if (controllerState.effect === 'solid') color = hexToRgb(controllerState.primaryColor);
      if (controllerState.effect === 'gradient') color = paletteRgb(position);
      if (controllerState.effect === 'color-wipe' && position > (head * 2) % 1) color = [8, 10, 11];
      if (controllerState.effect === 'theater' && (index + Math.floor(time / 100)) % 4 !== 0) color = [8, 10, 11];
      if (controllerState.effect === 'comet') color = mix([8, 10, 11], color, Math.max(0, 1 - (((head - position) + 1) % 1) * 10));
      if (controllerState.effect === 'scanner') color = mix([8, 10, 11], color, Math.max(0, 1 - Math.abs((Math.sin(motion * Math.PI * 2) + 1) / 2 - position) * 18));
      if (controllerState.effect === 'twinkle' || controllerState.effect === 'confetti') color = mix([8, 10, 11], color, ((index * 41 + Math.floor(time / 180) * 17) % 101) < controllerState.intensity ? 1 : .08);
      if (controllerState.effect === 'breathe') color = mix([3, 4, 5], hexToRgb(controllerState.primaryColor), (Math.sin(motion * Math.PI * 8) + 1) / 2);
      if (controllerState.effect === 'fire') color = paletteRgb(.72 + Math.sin(index * 2.1 + time * .006) * .22);
      const level = controllerState.brightness / 255;
      return color.map((channel) => Math.round(channel * level));
    }

    function drawPreview(time) {
      const canvas = byId('ledPreview');
      const ratio = Math.min(devicePixelRatio || 1, 2);
      const width = Math.max(320, canvas.clientWidth);
      const height = canvas.clientHeight;
      if (canvas.width !== width * ratio || canvas.height !== height * ratio) {
        canvas.width = width * ratio; canvas.height = height * ratio;
      }
      const context = canvas.getContext('2d');
      context.setTransform(ratio, 0, 0, ratio, 0, 0);
      context.fillStyle = '#111416'; context.fillRect(0, 0, width, height);
      const columns = 55, rows = 5, gap = 3;
      const cellWidth = (width - gap * (columns + 1)) / columns;
      const cellHeight = (height - gap * (rows + 1)) / rows;
      for (let index = 0; index < 275; index += 1) {
        const [red, green, blue] = previewPixel(index, time);
        const x = gap + (index % columns) * (cellWidth + gap);
        const y = gap + Math.floor(index / columns) * (cellHeight + gap);
        context.fillStyle = `rgb(${red},${green},${blue})`;
        context.fillRect(x, y, Math.max(1, cellWidth), Math.max(1, cellHeight));
      }
      requestAnimationFrame(drawPreview);
    }

    function bindEvents() {
      stateControls.forEach((id) => {
        const control = byId(id);
        control.addEventListener(control.type === 'range' ? 'input' : 'change', scheduleStateUpdate);
      });
      byId('solidPrimaryColor').addEventListener('input', () => {
        byId('primaryColor').value = byId('solidPrimaryColor').value;
        scheduleStateUpdate();
      });
      document.querySelector('.tabs').addEventListener('click', (event) => { const tab = event.target.closest('[data-tab]'); if (tab) selectTab(tab.dataset.tab); });
      byId('paletteButtons').addEventListener('click', (event) => { const button = event.target.closest('[data-palette]'); if (!button) return; byId('palette').value = button.dataset.palette; renderPaletteButtons(); scheduleStateUpdate(); });
      byId('scanNetworks').addEventListener('click', scanNetworks);
      byId('networkForm').addEventListener('submit', async (event) => {
        event.preventDefault();
        try { await requestJson('/api/network', formOptions({ ssid: byId('wifiSsid').value, password: byId('wifiPassword').value })); showToast('Wi-Fi saved. Controller is restarting.'); }
        catch (error) { showToast(error.message, true); }
      });
      byId('matterEnabled').addEventListener('change', () => { matterDirty = true; });
      byId('matterForm').addEventListener('submit', async (event) => {
        event.preventDefault();
        const enabled = byId('matterEnabled').checked;
        if (enabled && !confirm('Enabling Matter turns off the setup hotspot and restarts the controller. Continue?')) return;
        try {
          await requestJson('/api/matter', formOptions({ enabled: enabled ? '1' : '0' }));
          matterDirty = false;
          showToast('Matter setting saved. Controller is restarting.');
        } catch (error) { showToast(error.message, true); }
      });
      byId('forgetNetwork').addEventListener('click', () => systemAction('forget-network', 'Forget the saved Wi-Fi network?'));
      byId('restart').addEventListener('click', () => systemAction('restart', 'Restart the ESP32 controller?'));
      byId('factoryReset').addEventListener('click', () => systemAction('factory-reset', 'This erases all lighting settings, the saved Wi-Fi network, and any Matter pairing. The controller will restart into setup hotspot mode. Continue?'));
    }

    async function systemAction(action, message) {
      if (!confirm(message)) return;
      try { await requestJson('/api/system', formOptions({ action })); showToast('Controller is restarting.'); }
      catch (error) { showToast(error.message, true); }
    }

    async function start() {
      renderPresets(); renderPaletteButtons(); bindEvents(); syncOutputs();
      await Promise.all([refreshState(), refreshStatus()]);
      setInterval(refreshStatus, 4000);
      setInterval(refreshState, 15000);
      requestAnimationFrame(drawPreview);
    }

    start();
  </script>
</body>
</html>
)LEDUI";