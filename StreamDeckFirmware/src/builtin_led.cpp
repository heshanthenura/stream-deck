#include <Arduino.h>
#include "builtin_led.h"

static unsigned long blinkPeriod = 0;
static unsigned long lastToggle = 0;
static bool ledOn = false;

void initLed() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void setLed(bool state) {
  blinkPeriod = 0;
  ledOn = state;
  digitalWrite(LED_BUILTIN, state ? LOW : HIGH);
}

void setBlink(unsigned long periodMs) {
  blinkPeriod = periodMs;
  lastToggle = millis();
}

void updateLed() {
  if (blinkPeriod == 0) return;
  unsigned long now = millis();
  if (now - lastToggle >= blinkPeriod) {
    lastToggle = now;
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN, ledOn ? LOW : HIGH);
  }
}