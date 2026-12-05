#include <Wire.h>
#include <SPI.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Keypad_I2C.h>
#include <HX711.h>
#include <MFRC522.h>

#include "Config.h"
#include "Hardware.h"
#include "Display.h"
#include "Lock.h"
#include "Input.h"
#include "Sensors.h"
#include "Indicators.h"
#include "Comms.h"
#include "PowerManager.h"

void setup() {
  Serial.begin(9600);

  pinMode(IR_PIN, INPUT);

  pinMode(WAKE_PIN, INPUT_PULLUP);
  PowerManager::begin();

  pinMode(REED_PIN, INPUT_PULLUP);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LOCK_PIN, OUTPUT);

  digitalWrite(LOCK_PIN, LOW);

  Wire.begin();

  lcd.init();
  lcd.backlight();
  initKeypad();

  showMessage("PARCELITO", "Starting...");

  scale.begin(HX_DT, HX_SCK);
  if (scale.is_ready()) {
    scale.tare(5);
  }

  SPI.begin();
  rfid.PCD_Init();

  initSensors();

  Serial.println(F("EVENT=SYSTEM_READY"));

  showMessage("PARCELITO READY", "Enter PIN");
}

void loop() {

  static bool previousWakeLevel = HIGH;
  bool currentWakeLevel = digitalRead(WAKE_PIN);

  if (currentWakeLevel != previousWakeLevel) {
    previousWakeLevel = currentWakeLevel;

    Serial.print(F("WAKE_D2="));
    Serial.println(currentWakeLevel == LOW ? F("LOW") : F("HIGH"));
  }

  checkESP32Command();

  if (sleepRequested) {
    sleepRequested = false;

    if (!isAccessSessionActive() && !isLockPulseActive() && digitalRead(WAKE_PIN) == HIGH) {

      digitalWrite(LOCK_PIN, LOW);

      currentMode = MODE_SLEEP;

      Serial.println(F("EVENT=SLEEP_STARTED"));
      sendStatus();

      // turn off LCD display and backlight before sleep
      lcd.noDisplay();
      lcd.noBacklight();

      // blocks here until D2 interrupt wakes nano
      bool wokeUp = PowerManager::sleepNow();

      // restore LCD after waking
      lcd.display();
      lcd.backlight();

      currentMode = MODE_AUTO;


      if (wokeUp) {
        Serial.println(F("EVENT=WAKE_COMPLETE"));
      } else {
        Serial.println(F("EVENT=WAKE_UNEXPECTED"));
      }

      Serial.println(F("EVENT=MODE_AUTO"));
      sendStatus();

    } else {
      Serial.println(F("EVENT=SLEEP_BUSY"));
    }

  }

  updateSensors();

  if (currentMode == MODE_AUTO) {
    handleKeypad();
    handleRFID();
  }

  updateLock();
  updateIndicators();
  checkDoorWarning();

  static unsigned long lastWeight = 0;
  if (millis() - lastWeight >= WEIGHT_INTERVAL) {
    lastWeight = millis();
    updateWeight();
  }

  static unsigned long lastStatus = 0;
  if (millis() - lastStatus >= STATUS_INTERVAL) {
    lastStatus = millis();
    sendStatus();
  }

  updateDisplay();
}