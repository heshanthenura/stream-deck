#include <Arduino.h>
#include "builtin_led.h"

void setup() {
  Serial.begin(115200);
  initButtons();
}

void loop() {
  toggleBtn(true);
  delay(500);
  toggleBtn(false);
  delay(500);
}
