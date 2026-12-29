#include <Arduino.h>
#include "encoder.h"

static const uint8_t PIN_CLK = D5;
static const uint8_t PIN_DT = D6;

static const int8_t TRANSITIONS[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

static volatile int pendingSteps = 0;
static volatile uint8_t lastState = 3;
static volatile int8_t movement = 0;
static EncoderHandler handler = nullptr;

static void IRAM_ATTR onEncoderChange()
{
  uint8_t state = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);
  movement = movement + TRANSITIONS[(lastState << 2) | state];
  lastState = state;

  if (state == 3 || state == 0)
  {
    if (movement >= 2) pendingSteps = pendingSteps + 1;
    else if (movement <= -2) pendingSteps = pendingSteps - 1;
    movement = 0;
  }
}

void initEncoder()
{
  pinMode(PIN_CLK, INPUT_PULLUP);
  pinMode(PIN_DT, INPUT_PULLUP);
  lastState = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);
  attachInterrupt(digitalPinToInterrupt(PIN_CLK), onEncoderChange, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_DT), onEncoderChange, CHANGE);
}

void updateEncoder()
{
  noInterrupts();
  int steps = pendingSteps;
  pendingSteps = 0;
  interrupts();

  for (int i = 0; i < abs(steps); i++)
  {
    if (handler) handler(steps > 0);
  }
}

void setEncoderHandler(EncoderHandler h) { handler = h; }
