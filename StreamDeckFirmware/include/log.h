#pragma once

#include <Arduino.h>
#include <stdarg.h>

inline void logPrintf(const char *fmt, ...)
{
  char buf[128];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  Serial.printf("[%8lu] %s\n", millis(), buf);
}
