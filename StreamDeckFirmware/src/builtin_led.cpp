#include <Arduino.h>
#include "builtin_led.h"

void initLed() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void setLed(bool state) {
  digitalWrite(LED_BUILTIN, state ? LOW : HIGH);
}