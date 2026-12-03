#include "NanoLink.h"
#include "Config.h"
#include "State.h"

static String nanoBuffer = "";

void initNanoLink() {
  Serial2.begin(NANO_BAUD, SERIAL_8N1, ESP_RX, ESP_TX);
}

void sendNanoCommand(const String& cmd) {
  Serial2.println(cmd);
}

static void handleNanoData(String message) {
  message.trim();
  if (message.length() == 0) return;

  Serial.print("NANO: ");
  Serial.println(message);

  if (message.startsWith("PARCEL=")) {
    String value = message.substring(7);
    if (value == "DETECTED" || value == "NOT_DETECTED") {
      parcelStatus = value;
      parcelReceived = true;
    }
  }

  else if (message.startsWith("DOOR=")) {
    String value = message.substring(5);
    if (value == "OPEN" || value == "CLOSED") {
      doorStatus = value;
      doorReceived = true;
    }
  }

  else if (message.startsWith("WEIGHT_RAW=")) {
    weightRaw = message.substring(11).toInt();
    rawWeightReady = true;
  }

  else if (message.startsWith("WEIGHT_G=")) {
    weightGrams = message.substring(9).toFloat();
    gramsReady = true;

    Serial.print("CALIBRATED WEIGHT: ");
    Serial.print(weightGrams, 1);
    Serial.println(" g");
  }

  else if (message == "WEIGHT=NOT_READY") {
    rawWeightReady = false;
    gramsReady = false;
  }

  else if (message.startsWith("LOCK=")) {
    lockStatus = message.substring(5);
  }

  else if (message.startsWith("MODE=")) {
    String value = message.substring(5);

    if (value == "AUTO" || value == "MAINTENANCE" || value == "SLEEP") {
      currentMode = value;

      Serial.print("CURRENT NANO MODE: ");
      Serial.println(currentMode);
    }
  }

  else if (message.startsWith("EVENT=")) {
    String eventName = message.substring(6);
    eventName.trim();

    if (eventName.length() > 0) {
      Serial.println();
      Serial.print("PARCELITO HARDWARE EVENT: ");
      Serial.println(eventName);

      if (!enqueueEvent(eventName)) {
        Serial.println("WARNING: Hardware event queue full");
      
      }
    }
  }
}

void receiveNanoData() {
  while (Serial2.available()) {
    char incoming = Serial2.read();

    if (incoming == '\n') {
      handleNanoData(nanoBuffer);
      nanoBuffer = "";
    } else if (incoming != '\r') {
      if (nanoBuffer.length() < 100) {
        nanoBuffer += incoming;
      } else {
        nanoBuffer = "";
      }
    }
  }
}
