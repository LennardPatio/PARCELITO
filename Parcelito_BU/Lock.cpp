#include "Lock.h"
#include "Config.h"
#include "Display.h"
#include "Sensors.h"

static bool lockPulseActive = false;
static bool accessSession = false;
static bool doorWasOpened = false;

static unsigned long unlockStarted = 0;
static unsigned long accessStarted = 0;

bool isLockPulseActive()     { return lockPulseActive; }
bool isAccessSessionActive() { return accessSession; }
void markDoorOpened()        { doorWasOpened = true; }

void unlockDoor() {
  if (lockPulseActive || accessSession) return;

  digitalWrite(LOCK_PIN, HIGH);

  lockPulseActive = true;
  accessSession = true;
  doorWasOpened = false;

  unlockStarted = millis();
  accessStarted = millis();

  digitalWrite(GREEN_LED, HIGH);
  beep(150);

  showMessage("ACCESS GRANTED", "Door Unlocked", 2000);

  Serial.println(F("EVENT=UNLOCKED"));
}

void updateLock() {
  unsigned long now = millis();

  if (lockPulseActive && now - unlockStarted >= UNLOCK_TIME) {
    digitalWrite(LOCK_PIN, LOW);
    lockPulseActive = false;
    Serial.println(F("EVENT=LOCK_PULSE_OFF"));
  }

  if (accessSession && !doorWasOpened && now - accessStarted >= ACCESS_TIMEOUT) {
    accessSession = false;
    Serial.println(F("EVENT=ACCESS_TIMEOUT"));
  }

  if (accessSession && doorWasOpened && !doorOpen) {
    accessSession = false;
    Serial.println(F("EVENT=DOOR_CLOSED"));
  }
}
