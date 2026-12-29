#include <Arduino.h>
#include "builtin_led.h"
#include "wifimanager.h"
#include "encoder.h"
#include "websocket.h"
#include "buttons.h"
#include "log.h"

bool wsStarted = false;

void onEncoder(bool clockwise)
{
  const char *msg = clockwise ? "{\"t\":\"enc\",\"d\":\"+\"}" : "{\"t\":\"enc\",\"d\":\"-\"}";
  logPrintf("%s", msg);
  sendWebsocket(msg);
}

void onButton(uint8_t id, bool pressed)
{
  char buf[40];
  snprintf(buf, sizeof(buf), "{\"t\":\"btn\",\"id\":%u,\"s\":%d}", id, pressed ? 1 : 0);
  logPrintf("%s", buf);
  sendWebsocket(buf);
}

void onWsMessage(const char *msg, size_t len)
{
  logPrintf("From PC: %.*s", (int)len, msg);
}

void setup()
{
  Serial.begin(115200);
  initLed();
  initEncoder();
  setEncoderHandler(onEncoder);
  initButtons();
  setButtonHandler(onButton);
  connectWifi();
}

void loop()
{
  updateButtons();
  updateEncoder();

  static bool lastWifi = false;
  bool nowWifi = isWifiConnected();
  if (nowWifi != lastWifi)
  {
    lastWifi = nowWifi;
    if (nowWifi) {
      logPrintf("LED: solid on (connected)");
      setLed(true);
    } else {
      logPrintf("LED: fast blink (disconnected)");
      setBlink(120);
    }
    logPrintf(nowWifi ? "WiFi up" : "WiFi down");
  }
  updateLed();

  if (nowWifi && !wsStarted)
  {
    setWebsocketHandler(onWsMessage);
    initWebsocket();
    wsStarted = true;
  }

  if (wsStarted)
  {
    loopWebsocket();
  }
}
