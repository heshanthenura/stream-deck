#include <Arduino.h>
#include "builtin_led.h"

void initButtons() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void toggleBtn(bool state) {
  digitalWrite(LED_BUILTIN, state ? HIGH : LOW);
}
