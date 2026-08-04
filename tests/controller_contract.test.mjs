import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import test from 'node:test';

const projectRoot = join(dirname(fileURLToPath(import.meta.url)), '..');
const read = (file) => readFileSync(join(projectRoot, file), 'utf8');
// Several assertions below are about what the code *does*, not what it says.
// Comments in this repo deliberately name the things they forbid (the whole
// point of "this must never touch ControllerState" is to write it down), so
// they have to be stripped before matching or the docs trip their own rules.
const stripComments = (source) =>
  source.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/[^\n]*/g, '');
const firmware = [
  'WS2812B_Rainbow.ino',
  'ControllerState.h',
  'WebController.h',
  'WebController.cpp',
].map(read).join('\n');
const webUiPath = join(projectRoot, 'web_ui.h');
const ledEngine = read('LedEngine.cpp');
const webControllerCpp = read('WebController.cpp');
const matterBridge = read('MatterBridge.cpp');
const matterBridgeCode = stripComments(matterBridge);
const matterBridgeHeaderCode = stripComments(read('MatterBridge.h'));
const matterMapping = read('MatterMapping.h');

test('firmware keeps the confirmed LED hardware configuration', () => {
  assert.match(firmware, /LED_PIN\s*=\s*23/);
  assert.match(firmware, /LED_COUNT\s*=\s*275/);
});

test('firmware exposes the controller, network, and system API', () => {
  for (const route of [
    '/api/state',
    '/api/status',
    '/api/networks',
    '/api/network',
    '/api/matter',
    '/api/system',
  ]) {
    assert.ok(firmware.includes(route), `missing firmware route ${route}`);
  }

  assert.match(firmware, /Preferences/);
  assert.match(firmware, /MDNS\.begin/);
  assert.match(firmware, /softAP/);
  assert.match(firmware, /currentLimitMa/);
});

test('embedded interface is offline-first, responsive, and feature complete', () => {
  const webUi = readFileSync(webUiPath, 'utf8');

  assert.match(webUi, /<meta name="viewport"/);
  assert.match(webUi, /<canvas[^>]+id="ledPreview"/);

  for (const control of [
    'power',
    'effect',
    'palette',
    'brightness',
    'speed',
    'intensity',
    'primaryColor',
    'secondaryColor',
    'reverse',
    'mirror',
    'segmentStart',
    'segmentEnd',
    'autoCycleSeconds',
    'currentLimitMa',
    'matterEnabled',
  ]) {
    assert.ok(webUi.includes(`id="${control}"`), `missing UI control ${control}`);
  }

  assert.doesNotMatch(webUi, /(?:src|href)="https?:\/\//);
  assert.match(webUi, /URLSearchParams/);
  assert.match(webUi, /aria-live="polite"/);
});

test('fire distributes heat sources across the active LED segment', () => {
  assert.match(ledEngine, /sparkCount/);
  assert.match(ledEngine, /random\(length\)/);
});

test('solid effect exposes its color picker on the Effects page', () => {
  const webUi = readFileSync(webUiPath, 'utf8');

  assert.match(webUi, /id="solidColorControl"/);
  assert.match(webUi, /function syncEffectControls/);
  assert.match(webUi, /effect\.value === 'solid'/);
});

test('inactive notification toast is completely hidden', () => {
  const webUi = readFileSync(webUiPath, 'utf8');

  assert.match(webUi, /\.toast \{[^}]*visibility: hidden;/s);
  assert.match(webUi, /\.toast\.show \{[^}]*visibility: visible;/s);
});

test('the redundant Off effect is gone and stored settings were invalidated', () => {
  const webUi = readFileSync(webUiPath, 'utf8');

  // Power already expresses "off"; keeping both made Matter's on/off ambiguous.
  assert.doesNotMatch(ledEngine, /Effect::Off/);
  assert.doesNotMatch(webUi, /value="off"/);
  assert.match(firmware, /EFFECT_COUNT\s*=\s*11/);
  // Removing an enum entry shifts every persisted effect index, so stored
  // settings must be discarded rather than silently reinterpreted.
  assert.match(firmware, /SETTINGS_VERSION\s*=\s*2/);
});

test('Matter callbacks cannot touch controller state or drive the strip', () => {
  // Attribute callbacks run on the CHIP task, concurrently with the Arduino
  // loop. The bridge speaks only Matter primitives so there is no way to read
  // shared state -- or push pixels -- from the wrong thread.
  assert.doesNotMatch(matterBridgeCode, /ledEngine|ControllerState|forceRefresh|render\(/);
  assert.doesNotMatch(matterBridgeHeaderCode, /ControllerState/);
});

test('Matter intent handoff is guarded by balanced critical sections', () => {
  const enter = matterBridge.match(/portENTER_CRITICAL/g) || [];
  const exit = matterBridge.match(/portEXIT_CRITICAL/g) || [];
  assert.ok(enter.length > 0, 'intent handoff is not guarded at all');
  assert.equal(enter.length, exit.length);

  // takeIntent must copy AND clear inside one section, or an intent landing
  // between the two would be lost.
  const takeIntent = matterBridge.slice(matterBridge.indexOf('MatterBridge::takeIntent'));
  assert.match(takeIntent, /portENTER_CRITICAL[\s\S]{0,200}pending_ = Intent\{\}[\s\S]{0,80}portEXIT_CRITICAL/);
});

test('Matter conversions are single-sourced and scale hue correctly', () => {
  for (const fn of [
    'matterHueToDegrees',
    'hsvToPrimaryColor',
    'brightnessToMatterLevel',
    'matterLevelToBrightness',
  ]) {
    assert.ok(matterMapping.includes(fn), `missing conversion ${fn}`);
  }

  // Matter delivers hue as 0..254 but the core's converter reads degrees;
  // without this scaling only ~70% of the hue wheel is reachable.
  assert.match(matterMapping, /360\)?\s*\/\s*\n?\s*MATTER_HUE_MAX|MATTER_HUE_MAX\s*\)\s*\/\s*360/);
});

test('Matter brightness is read from the field the library actually updates', () => {
  // getBrightness() goes stale after controller-initiated dimming: the
  // LevelControl branch updates colorHSV.v but never brightnessLevel.
  assert.doesNotMatch(matterBridgeCode, /getBrightness\s*\(/);
});

test('Matter starts only after Wi-Fi, and never alongside the hotspot', () => {
  assert.match(webControllerCpp, /WL_CONNECTED[\s\S]{0,400}startMatter\(\)/);
  // One named predicate gates the hotspot, mDNS, and scanning.
  const uses = webControllerCpp.match(/matterOwnsNetwork/g) || [];
  assert.ok(uses.length >= 3, `matterOwnsNetwork used only ${uses.length} times`);
  assert.match(webControllerCpp, /startAccessPoint\(\)\s*\{\s*[\s\S]{0,200}matterOwnsNetwork\(\)/);
});

test('decommission is deferred past the HTTP response', () => {
  // Matter.decommission() factory resets NVS and reboots inside the call, so
  // calling it inline would mean the response never flushes.
  assert.doesNotMatch(webControllerCpp, /Matter\.decommission\(\);[\s\S]{0,120}sendJson/);
  assert.match(webControllerCpp, /pendingDecommission_/);
});

test('the Matter toggle is not posted to the lighting state endpoint', () => {
  const webUi = readFileSync(webUiPath, 'utf8');
  const match = webUi.match(/const stateControls = \[([^\]]*)\]/);
  assert.ok(match, 'stateControls array not found');
  assert.ok(
    !match[1].includes('matterEnabled'),
    'matterEnabled must not be in stateControls; it POSTs to /api/matter',
  );
});

test('tab layout does not hardcode the number of tabs', () => {
  const webUi = readFileSync(webUiPath, 'utf8');
  const tabs = webUi.match(/data-tab=/g) || [];
  assert.ok(tabs.length >= 6, `expected at least 6 tabs, found ${tabs.length}`);
  assert.doesNotMatch(webUi, /\.tab \{ flex: 1 1 \d+%/);
});

test('every NVS key stays within the 15 character limit', () => {
  const keys = [...webControllerCpp.matchAll(/preferences_\.(?:get|put|remove)\w*\("([^"]+)"/g)]
    .map((entry) => entry[1]);
  assert.ok(keys.length > 0, 'no preference keys found');
  for (const key of keys) {
    assert.ok(key.length <= 15, `NVS key "${key}" exceeds 15 characters`);
  }
});
