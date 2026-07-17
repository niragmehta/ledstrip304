#include "ControllerState.h"
#include "LedEngine.h"
#include "WebController.h"

ControllerState controllerState;
LedEngine ledEngine;
WebController webController(controllerState, ledEngine);

void setup() {
  Serial.begin(115200);
  ledEngine.begin();
  if (!webController.begin()) {
    Serial.println("Controller startup failed; LEDs remain locally active.");
  }
}

void loop() {
  webController.loop();
  ledEngine.render(controllerState, millis());
}
