#pragma once

#include <Adafruit_NeoPixel.h>

#include "ControllerState.h"

class LedEngine {
 public:
  LedEngine();

  void begin();
  void render(const ControllerState& state, unsigned long now);
  void forceRefresh();
  uint8_t effectiveBrightness() const;
  uint16_t estimatedCurrentMa() const;

 private:
  Adafruit_NeoPixel strip_;
  uint32_t frame_[LED_COUNT] = {};
  uint8_t heat_[LED_COUNT] = {};
  unsigned long previousFrameTime_ = 0;
  uint32_t phase_ = 0;
  Effect previousEffect_ = Effect::Solid;
  bool previousPower_ = false;
  bool initialized_ = false;
  bool forceRefresh_ = true;
  uint8_t effectiveBrightness_ = 0;
  uint16_t estimatedCurrentMa_ = 0;

  void resetEffect(const ControllerState& state);
  void clearFrame();
  void fadeFrame(uint8_t amount);
  void renderEffect(const ControllerState& state);
  void renderSolid(const ControllerState& state);
  void renderRainbow(const ControllerState& state);
  void renderGradient(const ControllerState& state);
  void renderColorWipe(const ControllerState& state);
  void renderTheaterChase(const ControllerState& state);
  void renderComet(const ControllerState& state);
  void renderScanner(const ControllerState& state);
  void renderTwinkle(const ControllerState& state);
  void renderConfetti(const ControllerState& state);
  void renderBreathe(const ControllerState& state);
  void renderFire(const ControllerState& state);
  void outputFrame(const ControllerState& state);

  uint16_t activeLength(const ControllerState& state) const;
  void setLogicalPixel(const ControllerState& state,
                       uint16_t logicalIndex,
                       uint32_t color);
  uint32_t paletteColor(const ControllerState& state, uint8_t index) const;
  static uint32_t blendColor(uint32_t first, uint32_t second, uint8_t amount);
  static uint32_t scaleColor(uint32_t color, uint8_t scale);
};