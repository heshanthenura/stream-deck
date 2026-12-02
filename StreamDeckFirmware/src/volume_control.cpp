#include <Arduino.h>
#include "volume_control.h"

void initVolumeControl() {
  pinMode(A0, INPUT);
}


int readVolume() {
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(A0);
  }
  int raw = sum / 8;                       
  return map(raw, 0, 1023, 0, 100);       
}