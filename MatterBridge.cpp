#include "MatterBridge.h"

#include "MatterMapping.h"

bool MatterBridge::begin(bool power,
                         uint8_t level,
                         uint16_t hue,
                         uint8_t saturation) {
  // Seed the shadow before anything can fire, so the first controller poll is
  // not mistaken for a change originating at the other end.
  shadowPower_ = power;
  shadowLevel_ = level;
  shadowHue_ = hue;
  shadowSaturation_ = saturation;

  espHsvColor_t hsv;
  hsv.h = hue;
  hsv.s = saturation;
  hsv.v = level;

  // Ordering is load-bearing: the endpoint creates the Matter node, so it must
  // exist before Matter.begin(), and callbacks are attached in between so that
  // nothing fires while the endpoint is being constructed.
  if (!light_.begin(power, hsv, level)) {
    Serial.println("Matter endpoint failed to start.");
    return false;
  }
  attachCallbacks();
  // Matter.begin() returns void -- the endpoint's begin() above is the only
  // failure signal the library gives us at startup.
  Matter.begin();

  active_ = true;
  return true;
}

void MatterBridge::attachCallbacks() {
  // Every callback below runs on the CHIP task. They must stay allocation-free
  // and must never render: driving 275 WS2812Bs takes ~8 ms of timing-critical
  // output, and doing that here would stall the Matter event loop while it
  // holds the CHIP stack lock. Record and return.
  light_.onChangeOnOff([this](bool power) {
    portENTER_CRITICAL(&mux_);
    pending_.power = power;
    pending_.hasPower = true;
    portEXIT_CRITICAL(&mux_);
    return true;
  });

  light_.onChangeBrightness([this](uint8_t level) {
    portENTER_CRITICAL(&mux_);
    pending_.level = level;
    pending_.hasBrightness = true;
    portEXIT_CRITICAL(&mux_);
    return true;
  });

  light_.onChangeColorHSV([this](espHsvColor_t color) {
    // `v` is deliberately ignored. ColorControl has no value attribute -- the
    // library synthesises it from the current level, so treating it as new
    // information would make a pure hue change also rewrite brightness.
    portENTER_CRITICAL(&mux_);
    pending_.hue = color.h;
    pending_.saturation = color.s;
    pending_.hasColor = true;
    portEXIT_CRITICAL(&mux_);
    return true;
  });

  // An Extended Color Light advertises a colour-temperature slider, so leaving
  // this unhandled would ship a control that visibly does nothing. Fold it
  // into the same colour intent rather than tracking a separate CCT attribute.
  light_.onChangeColorTemperature([this](uint16_t mireds) {
    const espRgbColor_t rgb = espCTToRgbColor(mireds);
    const espHsvColor_t hsv = espRgbColorToHsvColor(rgb);
    const uint16_t hue = degreesToMatterHue(hsv.h);
    portENTER_CRITICAL(&mux_);
    pending_.hue = hue;
    pending_.saturation = hsv.s;
    pending_.hasColor = true;
    portEXIT_CRITICAL(&mux_);
    return true;
  });
}

bool MatterBridge::takeIntent(Intent& intent) {
  if (!active_) {
    return false;
  }

  // Copy and clear inside one critical section. Splitting them would drop any
  // intent that landed between the two.
  portENTER_CRITICAL(&mux_);
  intent = pending_;
  pending_ = Intent{};
  portEXIT_CRITICAL(&mux_);

  // Drop fields that merely echo our own last write.
  if (intent.hasPower) {
    if (intent.power == shadowPower_) {
      intent.hasPower = false;
    } else {
      shadowPower_ = intent.power;
    }
  }
  if (intent.hasBrightness) {
    if (intent.level == shadowLevel_) {
      intent.hasBrightness = false;
    } else {
      shadowLevel_ = intent.level;
    }
  }
  if (intent.hasColor) {
    if (intent.hue == shadowHue_ && intent.saturation == shadowSaturation_) {
      intent.hasColor = false;
    } else {
      shadowHue_ = intent.hue;
      shadowSaturation_ = intent.saturation;
    }
  }

  return intent.hasPower || intent.hasBrightness || intent.hasColor;
}

void MatterBridge::publish(bool power,
                           uint8_t level,
                           uint16_t hue,
                           uint8_t saturation) {
  if (!active_) {
    return;
  }

  // Each setter re-enters our own callbacks synchronously on this task, and
  // setColorHSV() issues three attribute updates. Updating the shadow first
  // means those echoes are already recognised by the time they arrive.
  if (power != shadowPower_) {
    shadowPower_ = power;
    light_.setOnOff(power);
  }
  if (hue != shadowHue_ || saturation != shadowSaturation_) {
    shadowHue_ = hue;
    shadowSaturation_ = saturation;
    espHsvColor_t hsv;
    hsv.h = hue;
    hsv.s = saturation;
    hsv.v = level;
    light_.setColorHSV(hsv);
  }
  if (level != shadowLevel_) {
    shadowLevel_ = level;
    light_.setBrightness(level);
  }
}

bool MatterBridge::active() const {
  return active_;
}

bool MatterBridge::isCommissioned() const {
  return active_ && Matter.isDeviceCommissioned();
}

String MatterBridge::pairingCode() {
  return Matter.getManualPairingCode();
}

void MatterBridge::decommission() {
  if (!active_) {
    return;
  }
  Matter.decommission();
}
