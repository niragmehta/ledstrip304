#pragma once

// Pure conversions between Matter attribute values and ControllerState values.
//
// These live in one header on purpose: each of them encodes a unit mismatch
// that is easy to get subtly wrong, and having three call sites each apply
// their own rounding is how the hue wheel ends up truncated. Nothing here
// touches ControllerState, the LED strip, or the Matter endpoint -- these are
// arithmetic helpers and must stay that way so they remain safe to call from
// either the Arduino loop or the Matter task.

#include <Arduino.h>
#include <ColorFormat.h>

// Matter carries hue as 0..254 (ColorControl::CurrentHue), but the core's
// espHsvColorToRgbColor() reads espHsvColor_t::h as degrees 0..360. Feeding a
// raw Matter hue straight into the converter reaches only ~70% of the wheel,
// so every crossing of that boundary has to scale.
constexpr uint16_t MATTER_HUE_MAX = 254;
constexpr uint8_t MATTER_SATURATION_MAX = 254;
// Level 0 is reserved and 255 means "undefined" in the LevelControl cluster
// with the Lighting feature, so real controllers only ever use 1..254.
constexpr uint8_t MATTER_LEVEL_MIN = 1;
constexpr uint8_t MATTER_LEVEL_MAX = 254;

inline uint16_t matterHueToDegrees(uint16_t matterHue) {
  if (matterHue >= MATTER_HUE_MAX) {
    return 360;
  }
  return static_cast<uint16_t>((static_cast<uint32_t>(matterHue) * 360) /
                               MATTER_HUE_MAX);
}

inline uint16_t degreesToMatterHue(uint16_t degrees) {
  if (degrees >= 360) {
    return MATTER_HUE_MAX;
  }
  return static_cast<uint16_t>((static_cast<uint32_t>(degrees) *
                                MATTER_HUE_MAX) / 360);
}

// Builds the stored primary color at FULL value. Matter's ColorControl cluster
// has no value attribute -- the `v` handed to the HSV callback is synthesised
// from the current LevelControl level, so letting it through here would make
// dimming permanently darken the saved color instead of just the output.
inline uint32_t hsvToPrimaryColor(uint16_t matterHue, uint8_t saturation) {
  espHsvColor_t hsv;
  hsv.h = matterHueToDegrees(matterHue);
  hsv.s = saturation;
  hsv.v = 255;
  const espRgbColor_t rgb = espHsvColorToRgbColor(hsv);
  return (static_cast<uint32_t>(rgb.r) << 16) |
         (static_cast<uint32_t>(rgb.g) << 8) |
         static_cast<uint32_t>(rgb.b);
}

inline void primaryColorToMatterHsv(uint32_t color,
                                    uint16_t& matterHue,
                                    uint8_t& saturation) {
  espRgbColor_t rgb;
  rgb.r = static_cast<uint8_t>((color >> 16) & 0xFF);
  rgb.g = static_cast<uint8_t>((color >> 8) & 0xFF);
  rgb.b = static_cast<uint8_t>(color & 0xFF);
  const espHsvColor_t hsv = espRgbColorToHsvColor(rgb);
  matterHue = degreesToMatterHue(hsv.h);
  saturation = min<uint8_t>(hsv.s, MATTER_SATURATION_MAX);
}

// ControllerState keeps brightness over the full 0..255 range; Matter's floor
// is 1. A strip dimmed to 0 locally is reported as 1 -- Home shows 1% against
// a dark strip, which is the closest honest representation available.
inline uint8_t brightnessToMatterLevel(uint8_t brightness) {
  const uint16_t scaled =
      static_cast<uint16_t>((static_cast<uint32_t>(brightness) *
                             MATTER_LEVEL_MAX) / 255);
  return static_cast<uint8_t>(max<uint16_t>(scaled, MATTER_LEVEL_MIN));
}

inline uint8_t matterLevelToBrightness(uint8_t level) {
  const uint16_t scaled =
      static_cast<uint16_t>((static_cast<uint32_t>(level) * 255) /
                            MATTER_LEVEL_MAX);
  return static_cast<uint8_t>(min<uint16_t>(scaled, 255));
}
