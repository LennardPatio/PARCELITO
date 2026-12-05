#include "Comms.h"
#include "Config.h"
#include "Display.h"
#include "Indicators.h"
#include "Input.h"
#include "Lock.h"
#include "Sensors.h"

SystemMode currentMode = MODE_AUTO;
bool sleepRequested = false;

void sendStatus() {
  Serial.print(F("PARCEL="));
  Serial.println(parcelDetected ? F("DETECTED") : F("NOT_DETECTED"));

  Serial.print(F("DOOR="));
  Serial.println(doorOpen ? F("OPEN") : F("CLOSED"));

  if (hxReady) {
    Serial.print(F("WEIGHT_RAW="));
    Serial.println(weightRaw);

    Serial.print(F("WEIGHT_G="));
    Serial.println(weightGrams, 1);
  } else {
    Serial.println(F("WEIGHT=NOT_READY"));
  }

  Serial.print(F("LOCK="));
  Serial.println(isLockPulseActive() ? F("PULSE_ON") : F("PULSE_OFF"));

  Serial.print(F("MODE="));
  switch (currentMode) {
    case MODE_AUTO: Serial.println(F("AUTO")); break;
    case MODE_MAINTENANCE: Serial.println(F("MAINTENANCE")); break;
    case MODE_SLEEP: Serial.println(F("SLEEP")); break;
  }
}

static void handleCommand(const char* cmd) {
  if (strcmp(cmd, "CMD=AUTO") == 0) {
    sleepRequested = false;
    currentMode = MODE_AUTO;
    Serial.println(F("EVENT=MODE_AUTO"));
  } else if (strcmp(cmd, "CMD=MAINTENANCE") == 0) {
    if (!isAccessSessionActive() && !isLockPulseActive()) {
      clearPIN();
      currentMode = MODE_MAINTENANCE;
      Serial.println(F("EVENT=MODE_MAINTENANCE"));
    } else {
      Serial.println(F("EVENT=MAINTENANCE_BUSY"));
    }
  }

  else if (strcmp(cmd, "CMD=SLEEP") == 0) {
    if (!isAccessSessionActive() && !isLockPulseActive()) {

      sleepRequested = true;
      Serial.println(F("EVENT=SLEEP_REQUESTED"));

    } else {
      sleepRequested = false;
      Serial.println(F("EVENT=SLEEP_BUSY"));
    }
  }

  else if (strcmp(cmd, "CMD=CHECK") == 0) {
    if (currentMode == MODE_MAINTENANCE) {
      updateSensors();
      updateWeight();
      sendStatus();
      Serial.println(F("EVENT=SENSOR_CHECK_COMPLETE"));
    }
  } else if (strcmp(cmd, "CMD=TEST_LED_GREEN") == 0) {
    if (currentMode == MODE_MAINTENANCE) {
      testLed(1);
      Serial.println(F("EVENT=TEST_LED_GREEN"));
    }
  } else if (strcmp(cmd, "CMD=TEST_LED_RED") == 0) {
    if (currentMode == MODE_MAINTENANCE) {
      testLed(2);
      Serial.println(F("EVENT=TEST_LED_RED"));
    }
  } else if (strcmp(cmd, "CMD=TEST_BUZZER") == 0) {
    if (currentMode == MODE_MAINTENANCE) {
      beep(300);
      Serial.println(F("EVENT=TEST_BUZZER"));
    }
  }
}

void checkESP32Command() {
  static char buffer[24];
  static byte index = 0;

  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n') {
      buffer[index] = '\0';
      handleCommand(buffer);
      index = 0;
    } else if (c != '\r') {
      if (index < sizeof(buffer) - 1) {
        buffer[index++] = c;
      } else {
        index = 0;
      }
    }
  }
}
