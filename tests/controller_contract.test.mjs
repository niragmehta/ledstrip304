import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import test from 'node:test';

const projectRoot = join(dirname(fileURLToPath(import.meta.url)), '..');
const firmware = [
  'WS2812B_Rainbow.ino',
  'ControllerState.h',
  'WebController.h',
  'WebController.cpp',
].map((file) => readFileSync(join(projectRoot, file), 'utf8')).join('\n');
const webUiPath = join(projectRoot, 'web_ui.h');
const ledEngine = readFileSync(join(projectRoot, 'LedEngine.cpp'), 'utf8');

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