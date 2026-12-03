#include <WiFi.h>
#include <HTTPClient.h>

#include "Config.h"
#include "State.h"
#include "NanoLink.h"
#include "WifiManager.h"
#include "Reports.h"
#include "Commands.h"
#include "WakeControl.h"

unsigned long lastUpload = 0;
unsigned long lastLog = 0;
unsigned long lastCommandCheck = 0;

void setup() {
  Serial.begin(115200);

  initWakeControl();

  initNanoLink();

  Serial.println();
  Serial.println("PARCELITO ESP32 STARTING");

  initWiFi();
}


void loop() {

  updateWakePulse();
  receiveNanoData();

  sendPendingEvent();

  checkWiFi();

  if (millis() - lastUpload >= UPLOAD_INTERVAL) {
    lastUpload = millis();
    sendSensorData();
  }

  if (millis() - lastLog >= LOG_INTERVAL) {
    lastLog = millis();
    sendDataLog();
  }

  if (millis() - lastCommandCheck >= COMMAND_INTERVAL) {
    lastCommandCheck = millis();
    checkWebsiteCommands();
  }
}
