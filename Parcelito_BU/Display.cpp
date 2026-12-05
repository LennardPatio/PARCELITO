#include "Display.h"
#include "Config.h"
#include "Hardware.h"
#include "Input.h"
#include "Sensors.h"

static unsigned long messageUntil = 0;

void showMessage(const char* line1, const char* line2, unsigned long holdMs) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);

  messageUntil = holdMs ? millis() + holdMs : 0;
}

void beep(unsigned int duration) {
  tone(BUZZER_PIN, 2000, duration);
}

void updateDisplay() {
  if (pinInProgress()) return;

  if (messageUntil != 0) {
    if ((long)(millis() - messageUntil) < 0) return;
    messageUntil = 0;
  }

  static unsigned long lastDisplay = 0;
  if (millis() - lastDisplay < DISPLAY_INTERVAL) return;
  lastDisplay = millis();

  if (doorOpen)
    showMessage("DOOR OPEN", "Please Close");
  else if (parcelDetected)
    showMessage("PARCEL DETECTED", "Scan RFID");
  else
    showMessage("PARCELITO READY", "Enter PIN");
}

void displayCancelHold() {
  messageUntil = 0;
}
