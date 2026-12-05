
#include "PowerManager.h"
#include "Config.h"

#include <avr/sleep.h>
#include <avr/interrupt.h>

namespace {
volatile bool wakeFlag = false;

void wakeISR() {
  wakeFlag = true;
}
}

void PowerManager::begin() {
  pinMode(WAKE_PIN, INPUT_PULLUP);
}

bool PowerManager::sleepNow() {
  wakeFlag = false;

  Serial.flush();

  noInterrupts();

  if (digitalRead(WAKE_PIN) == LOW) {
    interrupts();
    return false;
  }

  attachInterrupt(
    digitalPinToInterrupt(WAKE_PIN),
    wakeISR,
    LOW);

  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();

  sleep_bod_disable();

  sei();
  sleep_cpu();

  noInterrupts();

  sleep_disable();
  detachInterrupt(digitalPinToInterrupt(WAKE_PIN));

  interrupts();

  return wakeFlag;
}

bool PowerManager::wasWoken() {
  return wakeFlag;
}
