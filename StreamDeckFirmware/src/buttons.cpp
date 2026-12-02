#include <Arduino.h>
#include "buttons.h"

static const uint8_t BUTTON_PINS[] = {D1, D2, D5, D6, D7};
static const unsigned long DEBOUNCE_MS = 20;

static const uint8_t COUNT = sizeof(BUTTON_PINS) / sizeof(BUTTON_PINS[0]);

static bool stableState[COUNT];
static bool lastRaw[COUNT];
static unsigned long lastChange[COUNT];
static ButtonHandler handler = nullptr;

void initButtons() {
  for (uint8_t i = 0; i < COUNT; i++) {
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
    stableState[i] = false;
    lastRaw[i] = false;
    lastChange[i] = 0;
  }
}

void updateButtons() {
  unsigned long now = millis();
  for (uint8_t i = 0; i < COUNT; i++) {
    bool raw = (digitalRead(BUTTON_PINS[i]) == LOW);  

    if (raw != lastRaw[i]) {
      lastRaw[i] = raw;
      lastChange[i] = now;
    }

    if (raw != stableState[i] && now - lastChange[i] >= DEBOUNCE_MS) {
      stableState[i] = raw;
      if (handler) handler(i, raw);
    }
  }
}

void setButtonHandler(ButtonHandler h) { handler = h; }
uint8_t buttonCount() { return COUNT; }