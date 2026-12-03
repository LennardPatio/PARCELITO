#include "WifiManager.h"
#include "Config.h"
#include "Secrets.h"
#include <WiFi.h>

static unsigned long lastWiFiCheck = 0;

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Connecting to Wi-Fi...");
}

bool wifiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

void checkWiFi() {
  if (millis() - lastWiFiCheck < WIFI_CHECK_INTERVAL) return;
  lastWiFiCheck = millis();

  if (wifiConnected()) {
    Serial.print("Wi-Fi CONNECTED | IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi disconnected");
    WiFi.reconnect();
  }
}
