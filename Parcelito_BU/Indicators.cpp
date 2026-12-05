#include "Indicators.h"
#include "Config.h"
#include "Sensors.h"

static byte maintenanceLed = 0;
static unsigned long maintenanceLedUntil = 0;

void testLed(byte which) {
  maintenanceLed = which;
  maintenanceLedUntil = millis() + 1000;
}

void updateIndicators() {
  if (maintenanceLed != 0) {
    if ((long)(millis() - maintenanceLedUntil) < 0) {
      digitalWrite(GREEN_LED, maintenanceLed == 1 ? HIGH : LOW);
      digitalWrite(RED_LED, maintenanceLed == 2 ? HIGH : LOW);
      return;
    }
    maintenanceLed = 0;
  }

  // Normal indicator operation
  digitalWrite(GREEN_LED, !doorOpen);
  digitalWrite(RED_LED, doorOpen);
}
