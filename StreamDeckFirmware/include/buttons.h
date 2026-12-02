#pragma once

#include <Arduino.h>

typedef void (*ButtonHandler)(uint8_t id, bool pressed);

void initButtons();
void updateButtons();                 
void setButtonHandler(ButtonHandler h);
uint8_t buttonCount();