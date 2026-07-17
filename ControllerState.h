#pragma once

#include <Arduino.h>

constexpr uint8_t LED_PIN = 23;
constexpr uint16_t LED_COUNT = 275;
constexpr uint16_t MIN_CURRENT_LIMIT_MA = 500;
constexpr uint16_t MAX_CURRENT_LIMIT_MA = 20000;

enum class Effect : uint8_t {
  Off,
  Solid,
  Rainbow,
  Gradient,
  ColorWipe,
  TheaterChase,
  Comet,
  Scanner,
  Twinkle,
  Confetti,
  Breathe,
  Fire,
};

enum class Palette : uint8_t {
  Custom,
  Rainbow,
  Sunset,
  Ocean,
  Forest,
  Candy,
  Ice,
  Lava,
};

constexpr uint8_t EFFECT_COUNT = 12;
constexpr uint8_t PALETTE_COUNT = 8;

struct ControllerState {
  bool power = true;
  Effect effect = Effect::Rainbow;
  Palette palette = Palette::Rainbow;
  uint32_t primaryColor = 0xF24B3D;
  uint32_t secondaryColor = 0x20A4A8;
  uint8_t brightness = 64;
  uint8_t speed = 45;
  uint8_t intensity = 55;
  bool reverse = false;
  bool mirror = false;
  uint16_t segmentStart = 0;
  uint16_t segmentEnd = LED_COUNT - 1;
  uint16_t autoCycleSeconds = 0;
  uint16_t currentLimitMa = 4000;
};

inline const char* effectName(Effect effect) {
  static const char* const names[EFFECT_COUNT] = {
      "off",       "solid",  "rainbow", "gradient",
      "color-wipe", "theater", "comet",   "scanner",
      "twinkle",   "confetti", "breathe", "fire",
  };
  const uint8_t index = static_cast<uint8_t>(effect);
  return index < EFFECT_COUNT ? names[index] : names[0];
}

inline const char* paletteName(Palette palette) {
  static const char* const names[PALETTE_COUNT] = {
      "custom", "rainbow", "sunset", "ocean",
      "forest", "candy",   "ice",    "lava",
  };
  const uint8_t index = static_cast<uint8_t>(palette);
  return index < PALETTE_COUNT ? names[index] : names[0];
}

inline bool parseEffect(const String& value, Effect& result) {
  for (uint8_t index = 0; index < EFFECT_COUNT; ++index) {
    const Effect candidate = static_cast<Effect>(index);
    if (value.equalsIgnoreCase(effectName(candidate))) {
      result = candidate;
      return true;
    }
  }
  return false;
}

inline bool parsePalette(const String& value, Palette& result) {
  for (uint8_t index = 0; index < PALETTE_COUNT; ++index) {
    const Palette candidate = static_cast<Palette>(index);
    if (value.equalsIgnoreCase(paletteName(candidate))) {
      result = candidate;
      return true;
    }
  }
  return false;
}

inline ControllerState sanitizeState(const ControllerState& input) {
  ControllerState result = input;
  if (static_cast<uint8_t>(result.effect) >= EFFECT_COUNT) {
    result.effect = Effect::Rainbow;
  }
  if (static_cast<uint8_t>(result.palette) >= PALETTE_COUNT) {
    result.palette = Palette::Rainbow;
  }
  result.speed = constrain(result.speed, 1, 100);
  result.intensity = constrain(result.intensity, 1, 100);
  result.segmentStart = min<uint16_t>(result.segmentStart, LED_COUNT - 1);
  result.segmentEnd = min<uint16_t>(result.segmentEnd, LED_COUNT - 1);
  if (result.segmentStart > result.segmentEnd) {
    const uint16_t previousStart = result.segmentStart;
    result.segmentStart = result.segmentEnd;
    result.segmentEnd = previousStart;
  }
  result.autoCycleSeconds = min<uint16_t>(result.autoCycleSeconds, 3600);
  result.currentLimitMa = constrain(result.currentLimitMa,
                                    MIN_CURRENT_LIMIT_MA,
                                    MAX_CURRENT_LIMIT_MA);
  return result;
}