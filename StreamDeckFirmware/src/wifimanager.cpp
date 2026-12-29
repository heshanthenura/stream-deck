#include <Arduino.h>
#include <ESP8266WiFi.h>
#include "wifimanager.h"
#include "wifi_config.h"
#include "builtin_led.h"
#include "log.h"

static WiFiEventHandler onDisc;

bool connectWifi()
{
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setAutoReconnect(true);
  WiFi.disconnect();
  delay(100);

  onDisc = WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected &e)
                                          { logPrintf("[WiFi Event] Disconnected, reason = %d", e.reason); });

  logPrintf("Trying SSID: [%s]", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  logPrintf("LED: slow blink (connecting)");
  setBlink(400);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED)
  {
    updateLed();
    if (millis() - start > WIFI_TIMEOUT_MS)
    {
      logPrintf("Failed, status = %d", WiFi.status());
      logPrintf("LED: fast blink (failed to connect)");
      setBlink(120);
      return false;
    }
    delay(250);
  }

  logPrintf("LED: solid on (connected)");
  setLed(true);
  logPrintf("IP: %s", WiFi.localIP().toString().c_str());
  return true;
}

bool isWifiConnected()
{
  return WiFi.status() == WL_CONNECTED;
}