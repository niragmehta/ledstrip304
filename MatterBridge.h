#pragma once

// Owns the Matter endpoint and translates between it and the rest of the
// controller.
//
// This class deliberately does NOT include ControllerState.h. Matter attribute
// callbacks are invoked on the CHIP FreeRTOS task, concurrently with the
// Arduino loop, so anything reachable from here is reachable from another
// thread. Keeping the bridge fluent only in Matter primitives means there is
// no way for a future change to quietly start reading shared controller state
// -- or driving the LED strip -- from the wrong task.
//
// The contract is: callbacks record an intent and return. WebController drains
// the intent from the Arduino loop and remains the only writer of
// ControllerState.

#include <Arduino.h>
#include <Matter.h>

class MatterBridge {
 public:
  // A coalesced snapshot of what Matter wants. Last-writer-wins per field is
  // correct here: Matter attributes are level-triggered state, not events, so
  // queueing them would replay stale dimmer positions and make the strip lag
  // behind the slider.
  struct Intent {
    bool hasPower = false;
    bool hasBrightness = false;
    bool hasColor = false;
    bool power = false;
    uint8_t level = 0;
    uint16_t hue = 0;
    uint8_t saturation = 0;
  };

  // All values are in Matter space: level 1..254, hue 0..254, saturation 0..254.
  bool begin(bool power, uint8_t level, uint16_t hue, uint8_t saturation);
  void publish(bool power, uint8_t level, uint16_t hue, uint8_t saturation);
  bool takeIntent(Intent& intent);

  bool active() const;
  bool isCommissioned() const;
  static String pairingCode();
  // Note: this factory-resets the whole NVS partition and reboots inside the
  // call. Callers must defer it past their HTTP response.
  void decommission();

 private:
  MatterEnhancedColorLight light_;
  portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  Intent pending_;

  // The exact Matter-space integers last published by us or last accepted from
  // a callback. An incoming intent equal to the shadow is an echo of our own
  // write and is dropped.
  //
  // This is why there is no "suppress callbacks" flag: a bool would be racy
  // (a genuine command arriving from a controller during the suppression
  // window would be silently discarded) and it would not actually terminate,
  // because RGB->HSV->RGB is lossy and an echo compared in RGB space never
  // settles. Comparing the verbatim integers we stored is race-free and
  // converges in one step. Touched only from the Arduino loop.
  bool shadowPower_ = false;
  uint8_t shadowLevel_ = 0;
  uint16_t shadowHue_ = 0;
  uint8_t shadowSaturation_ = 0;
  bool active_ = false;

  void attachCallbacks();
};
