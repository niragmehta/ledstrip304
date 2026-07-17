#include "LedEngine.h"

#include <math.h>

namespace {
constexpr uint32_t PALETTES[][4] = {
    {0xF24B3D, 0x20A4A8, 0xF24B3D, 0x20A4A8},
    {0xFF0000, 0x7FFF00, 0x00FFFF, 0x7F00FF},
    {0xFF3B30, 0xFF8C42, 0xFFD166, 0x6D214F},
    {0x001B48, 0x006994, 0x00A8A8, 0x7FDBDA},
    {0x0B3D20, 0x2D6A4F, 0x74C69D, 0xD8F3DC},
    {0xFF4D8D, 0x7B2CBF, 0x00B4D8, 0xFFD166},
    {0xE8FAFF, 0x8EECF5, 0x48CAE4, 0x4361EE},
    {0x180000, 0xB80C09, 0xFF6B00, 0xFFE66D},
};

constexpr float TWO_PI_F = 6.28318530718F;

uint8_t red(uint32_t color) {
  return static_cast<uint8_t>(color >> 16);
}

uint8_t green(uint32_t color) {
  return static_cast<uint8_t>(color >> 8);
}

uint8_t blue(uint32_t color) {
  return static_cast<uint8_t>(color);
}
}  // namespace

LedEngine::LedEngine()
    : strip_(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800) {}

void LedEngine::begin() {
  strip_.begin();
  strip_.clear();
  strip_.show();
  randomSeed(esp_random());
}

void LedEngine::render(const ControllerState& state, unsigned long now) {
  const bool effectChanged = state.effect != previousEffect_;
  const bool powerChanged = state.power != previousPower_;
  if (effectChanged || powerChanged) {
    resetEffect(state);
  }

  const uint16_t frameInterval = max<uint16_t>(10, 210 - state.speed * 2);
  if (!forceRefresh_ && now - previousFrameTime_ < frameInterval) {
    return;
  }

  previousFrameTime_ = now;
  forceRefresh_ = false;
  if (!state.power || state.effect == Effect::Off || state.brightness == 0) {
    clearFrame();
  } else {
    renderEffect(state);
  }
  outputFrame(state);
  ++phase_;
}

void LedEngine::forceRefresh() {
  forceRefresh_ = true;
}

uint8_t LedEngine::effectiveBrightness() const {
  return effectiveBrightness_;
}

uint16_t LedEngine::estimatedCurrentMa() const {
  return estimatedCurrentMa_;
}

void LedEngine::resetEffect(const ControllerState& state) {
  clearFrame();
  memset(heat_, 0, sizeof(heat_));
  phase_ = 0;
  previousEffect_ = state.effect;
  previousPower_ = state.power;
  forceRefresh_ = true;
}

void LedEngine::clearFrame() {
  memset(frame_, 0, sizeof(frame_));
}

void LedEngine::fadeFrame(uint8_t amount) {
  for (uint16_t pixel = 0; pixel < LED_COUNT; ++pixel) {
    frame_[pixel] = scaleColor(frame_[pixel], amount);
  }
}

void LedEngine::renderEffect(const ControllerState& state) {
  switch (state.effect) {
    case Effect::Solid:
      renderSolid(state);
      break;
    case Effect::Rainbow:
      renderRainbow(state);
      break;
    case Effect::Gradient:
      renderGradient(state);
      break;
    case Effect::ColorWipe:
      renderColorWipe(state);
      break;
    case Effect::TheaterChase:
      renderTheaterChase(state);
      break;
    case Effect::Comet:
      renderComet(state);
      break;
    case Effect::Scanner:
      renderScanner(state);
      break;
    case Effect::Twinkle:
      renderTwinkle(state);
      break;
    case Effect::Confetti:
      renderConfetti(state);
      break;
    case Effect::Breathe:
      renderBreathe(state);
      break;
    case Effect::Fire:
      renderFire(state);
      break;
    case Effect::Off:
      clearFrame();
      break;
  }
}

void LedEngine::renderSolid(const ControllerState& state) {
  clearFrame();
  const uint16_t length = activeLength(state);
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    setLogicalPixel(state, pixel, state.primaryColor);
  }
}

void LedEngine::renderRainbow(const ControllerState& state) {
  clearFrame();
  const uint16_t length = activeLength(state);
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    const uint8_t position = static_cast<uint8_t>(
        (static_cast<uint32_t>(pixel) * 255 / max<uint16_t>(length, 1)) +
        phase_ * 2);
    setLogicalPixel(state, pixel, paletteColor(state, position));
  }
}

void LedEngine::renderGradient(const ControllerState& state) {
  clearFrame();
  const uint16_t length = activeLength(state);
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    const uint8_t position = static_cast<uint8_t>(
        static_cast<uint32_t>(pixel) * 255 / max<uint16_t>(length - 1, 1));
    setLogicalPixel(state, pixel, paletteColor(state, position));
  }
}

void LedEngine::renderColorWipe(const ControllerState& state) {
  clearFrame();
  const uint16_t length = activeLength(state);
  const uint16_t cycleLength = max<uint16_t>(length * 2, 1);
  const uint16_t progress = phase_ % cycleLength;
  const uint16_t litCount = progress <= length ? progress : cycleLength - progress;
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    if (pixel < litCount) {
      setLogicalPixel(state, pixel,
                      paletteColor(state, static_cast<uint8_t>(pixel + phase_)));
    }
  }
}

void LedEngine::renderTheaterChase(const ControllerState& state) {
  clearFrame();
  const uint16_t length = activeLength(state);
  const uint8_t spacing = map(state.intensity, 1, 100, 8, 2);
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    if ((pixel + phase_) % spacing == 0) {
      setLogicalPixel(state, pixel,
                      paletteColor(state, static_cast<uint8_t>(pixel * 5)));
    }
  }
}

void LedEngine::renderComet(const ControllerState& state) {
  clearFrame();
  const uint16_t length = activeLength(state);
  const uint16_t head = phase_ % max<uint16_t>(length, 1);
  const uint16_t tail = map(state.intensity, 1, 100, 3,
                            max<uint16_t>(4, length / 2));
  for (uint16_t offset = 0; offset < min<uint16_t>(tail, length); ++offset) {
    const uint16_t pixel = (head + length - offset) % length;
    const uint8_t level = 255 - (static_cast<uint32_t>(offset) * 255 / tail);
    setLogicalPixel(state, pixel,
                    scaleColor(paletteColor(state, phase_ * 3), level));
  }
}

void LedEngine::renderScanner(const ControllerState& state) {
  clearFrame();
  const uint16_t length = activeLength(state);
  if (length == 0) {
    return;
  }
  const uint16_t pathLength = max<uint16_t>(1, length * 2 - 2);
  const uint16_t travel = phase_ % pathLength;
  const uint16_t head = travel < length ? travel : pathLength - travel;
  const uint16_t tail = map(state.intensity, 1, 100, 2,
                            max<uint16_t>(3, length / 3));
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    const uint16_t distance = abs(static_cast<int>(pixel) - static_cast<int>(head));
    if (distance < tail) {
      const uint8_t level = 255 - (static_cast<uint32_t>(distance) * 255 / tail);
      setLogicalPixel(state, pixel, scaleColor(state.primaryColor, level));
    }
  }
}

void LedEngine::renderTwinkle(const ControllerState& state) {
  fadeFrame(map(state.intensity, 1, 100, 205, 238));
  const uint16_t length = activeLength(state);
  const uint8_t sparks = map(state.intensity, 1, 100, 1, 8);
  for (uint8_t spark = 0; spark < sparks; ++spark) {
    if (random(100) < state.intensity) {
      const uint16_t pixel = random(max<uint16_t>(length, 1));
      setLogicalPixel(state, pixel, paletteColor(state, random(256)));
    }
  }
}

void LedEngine::renderConfetti(const ControllerState& state) {
  fadeFrame(235);
  const uint16_t length = activeLength(state);
  const uint8_t pieces = map(state.intensity, 1, 100, 1, 12);
  for (uint8_t piece = 0; piece < pieces; ++piece) {
    const uint16_t pixel = random(max<uint16_t>(length, 1));
    setLogicalPixel(state, pixel,
                    paletteColor(state, static_cast<uint8_t>(phase_ + random(96))));
  }
}

void LedEngine::renderBreathe(const ControllerState& state) {
  clearFrame();
  const float wave = (sinf(phase_ * TWO_PI_F / 120.0F) + 1.0F) * 0.5F;
  const uint8_t level = static_cast<uint8_t>(8 + wave * 247);
  const uint16_t length = activeLength(state);
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    setLogicalPixel(state, pixel, scaleColor(state.primaryColor, level));
  }
}

void LedEngine::renderFire(const ControllerState& state) {
  clearFrame();
  const uint16_t length = activeLength(state);
  if (length == 0) {
    return;
  }
  const uint8_t cooling = map(state.intensity, 1, 100, 100, 30);
  const uint8_t coolingRange = max<uint16_t>(2, cooling * 10UL / length + 2);
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    const uint8_t coolingAmount = random(coolingRange);
    heat_[pixel] = heat_[pixel] > coolingAmount
                       ? heat_[pixel] - coolingAmount
                       : 0;
  }
  for (int pixel = length - 1; pixel >= 2; --pixel) {
    heat_[pixel] = (heat_[pixel - 1] + heat_[pixel - 2] +
                    heat_[pixel - 2]) /
                   3;
  }
  const uint8_t sparkCount = map(state.intensity, 1, 100, 2,
                                 max<uint16_t>(3, length / 18));
  for (uint8_t sparkIndex = 0; sparkIndex < sparkCount; ++sparkIndex) {
    if (random(100) < state.intensity) {
      const uint16_t spark = random(length);
      const uint16_t sparkHeat = heat_[spark] + random(160, 255);
      heat_[spark] = min<uint16_t>(255, sparkHeat);
    }
  }
  for (uint16_t pixel = 0; pixel < length; ++pixel) {
    setLogicalPixel(state, pixel, paletteColor(state, heat_[pixel]));
  }
}

void LedEngine::outputFrame(const ControllerState& state) {
  const uint8_t requestedBrightness = state.power ? state.brightness : 0;
  uint32_t channelTotal = 0;
  for (uint16_t pixel = 0; pixel < LED_COUNT; ++pixel) {
    const uint32_t scaled = scaleColor(frame_[pixel], requestedBrightness);
    channelTotal += strip_.gamma8(red(scaled));
    channelTotal += strip_.gamma8(green(scaled));
    channelTotal += strip_.gamma8(blue(scaled));
  }

  const uint32_t requestedCurrent = channelTotal * 20UL / 255UL;
  effectiveBrightness_ = requestedBrightness;
  if (requestedCurrent > state.currentLimitMa && requestedCurrent > 0) {
    effectiveBrightness_ = static_cast<uint8_t>(
        static_cast<uint32_t>(requestedBrightness) * state.currentLimitMa /
        requestedCurrent);
  }

  channelTotal = 0;
  for (uint16_t pixel = 0; pixel < LED_COUNT; ++pixel) {
    const uint32_t scaled = scaleColor(frame_[pixel], effectiveBrightness_);
    const uint8_t outputRed = strip_.gamma8(red(scaled));
    const uint8_t outputGreen = strip_.gamma8(green(scaled));
    const uint8_t outputBlue = strip_.gamma8(blue(scaled));
    channelTotal += outputRed + outputGreen + outputBlue;
    strip_.setPixelColor(pixel, outputRed, outputGreen, outputBlue);
  }
  estimatedCurrentMa_ = min<uint32_t>(65535, channelTotal * 20UL / 255UL);
  strip_.show();
}

uint16_t LedEngine::activeLength(const ControllerState& state) const {
  const uint16_t segmentLength = state.segmentEnd - state.segmentStart + 1;
  return state.mirror ? (segmentLength + 1) / 2 : segmentLength;
}

void LedEngine::setLogicalPixel(const ControllerState& state,
                                uint16_t logicalIndex,
                                uint32_t color) {
  const uint16_t segmentLength = state.segmentEnd - state.segmentStart + 1;
  if (logicalIndex >= activeLength(state)) {
    return;
  }
  const uint16_t firstOffset = state.reverse
                                   ? segmentLength - 1 - logicalIndex
                                   : logicalIndex;
  frame_[state.segmentStart + firstOffset] = color;
  if (state.mirror) {
    const uint16_t mirrorOffset = segmentLength - 1 - firstOffset;
    frame_[state.segmentStart + mirrorOffset] = color;
  }
}

uint32_t LedEngine::paletteColor(const ControllerState& state,
                                 uint8_t index) const {
  if (state.palette == Palette::Rainbow) {
    return strip_.ColorHSV(static_cast<uint16_t>(index) * 257U);
  }
  if (state.palette == Palette::Custom) {
    const uint8_t triangle = index < 128 ? index * 2 : (255 - index) * 2;
    return blendColor(state.primaryColor, state.secondaryColor, triangle);
  }

  const uint8_t paletteIndex = static_cast<uint8_t>(state.palette);
  const uint8_t section = index >> 6;
  const uint8_t amount = (index & 0x3F) * 4;
  return blendColor(PALETTES[paletteIndex][section],
                    PALETTES[paletteIndex][(section + 1) % 4], amount);
}

uint32_t LedEngine::blendColor(uint32_t first,
                               uint32_t second,
                               uint8_t amount) {
  const uint16_t inverse = 255 - amount;
  const uint8_t outputRed = (red(first) * inverse + red(second) * amount) / 255;
  const uint8_t outputGreen =
      (green(first) * inverse + green(second) * amount) / 255;
  const uint8_t outputBlue =
      (blue(first) * inverse + blue(second) * amount) / 255;
  return (static_cast<uint32_t>(outputRed) << 16) |
         (static_cast<uint32_t>(outputGreen) << 8) | outputBlue;
}

uint32_t LedEngine::scaleColor(uint32_t color, uint8_t scale) {
  const uint8_t outputRed = static_cast<uint16_t>(red(color)) * scale / 255;
  const uint8_t outputGreen = static_cast<uint16_t>(green(color)) * scale / 255;
  const uint8_t outputBlue = static_cast<uint16_t>(blue(color)) * scale / 255;
  return (static_cast<uint32_t>(outputRed) << 16) |
         (static_cast<uint32_t>(outputGreen) << 8) | outputBlue;
}