#include <Arduino.h>
#include <ESP8266WiFi.h>
#include "wifimanager.h"
#include "wifi_config.h"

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
                                          { Serial.printf("\n[WiFi Event] Disconnected, reason = %d\n", e.reason); });

  Serial.printf("Trying SSID: [%s]\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED)
  {
    if (millis() - start > WIFI_TIMEOUT_MS)
    {
      Serial.printf("\nFailed, status = %d\n", WiFi.status());
      return false;
    }
    delay(250);
    Serial.print(".");
  }

  Serial.print("\nIP: ");
  Serial.println(WiFi.localIP());
  return true;
}

bool isWifiConnected()
{
  return WiFi.status() == WL_CONNECTED;
}