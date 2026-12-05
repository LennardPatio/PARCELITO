#include "Sensors.h"
#include "Config.h"
#include "Hardware.h"
#include "Display.h"
#include "Lock.h"

bool parcelDetected = false;
bool doorOpen = false;

long weightRaw = 0;
float weightGrams = 0.0;
bool hxReady = false;

static unsigned long lastWarning = 0;

void initSensors() {
  parcelDetected = (digitalRead(IR_PIN) == LOW);
  doorOpen = (digitalRead(REED_PIN) == HIGH);
  lastWarning = millis();
}

void updateSensors() {
  bool newParcel = (digitalRead(IR_PIN) == LOW);
  bool newDoor = (digitalRead(REED_PIN) == HIGH);

  if (newParcel != parcelDetected) {
    parcelDetected = newParcel;
  }

  if (newDoor != doorOpen) {
    doorOpen = newDoor;

    if (doorOpen) {
      lastWarning = millis();

      if (isAccessSessionActive()) {
        markDoorOpened();
      } else {
        Serial.println(F("EVENT=UNAUTHORIZED_OPEN"));
        beep(500);
      }
    }

    Serial.print(F("DOOR="));
    Serial.println(doorOpen ? F("OPEN") : F("CLOSED"));
  }
}

void updateWeight() {
  hxReady = scale.is_ready();

  if (hxReady) {
    weightRaw = scale.get_value(1);

    weightGrams = weightRaw / WEIGHT_SCALE_FACTOR;
  }
}

void checkDoorWarning() {
  if (doorOpen && millis() - lastWarning >= WARNING_INTERVAL) {
    lastWarning = millis();
    Serial.println(F("EVENT=DOOR_OPEN_TOO_LONG"));
    beep(200);
  }
}
