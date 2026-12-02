#include <Arduino.h>
#include "builtin_led.h"
#include "wifimanager.h"
#include "volume_control.h"
#include "websocket.h"
#include "buttons.h"

unsigned long lastVolumeRead = 0;
int lastVolume = -1;
bool wsStarted = false;

void sendVolume(int v)
{
  char buf[32];
  snprintf(buf, sizeof(buf), "{\"t\":\"vol\",\"v\":%d}", v);
  sendWebsocket(buf);
}

void onButton(uint8_t id, bool pressed)
{
  char buf[40];
  snprintf(buf, sizeof(buf), "{\"t\":\"btn\",\"id\":%u,\"s\":%d}", id, pressed ? 1 : 0);
  Serial.println(buf);
  sendWebsocket(buf);
}

void onWsMessage(const char *msg, size_t len)
{
  Serial.printf("From PC: %.*s\n", (int)len, msg);
}

void setup()
{
  Serial.begin(115200);
  initLed();
  initVolumeControl();
  initButtons();
  setButtonHandler(onButton);
  connectWifi();
}

void loop()
{
  updateButtons();

  static bool lastWifi = false;
  bool nowWifi = isWifiConnected();
  if (nowWifi != lastWifi)
  {
    lastWifi = nowWifi;
    setLed(nowWifi);
    Serial.println(nowWifi ? "WiFi up" : "WiFi down");
  }

  if (nowWifi && !wsStarted)
  {
    setWebsocketHandler(onWsMessage);
    initWebsocket(); // port 81
    wsStarted = true;
  }

  if (wsStarted)
  {
    loopWebsocket();

    static bool lastClient = false;
    bool nowClient = websocketHasClient();
    if (nowClient && !lastClient && lastVolume >= 0)
    {
      sendVolume(lastVolume);
    }
    lastClient = nowClient;
  }

  if (millis() - lastVolumeRead >= 30)
  {
    lastVolumeRead = millis();
    int v = readVolume();
    if (abs(v - lastVolume) >= 2)
    {
      lastVolume = v;
      Serial.printf("Volume: %d\n", v);
      sendVolume(v);
    }
  }
}