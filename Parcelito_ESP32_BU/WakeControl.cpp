#include "WakeControl.h"
#include "Config.h"

#include "esp_timer.h"
#include "driver/gpio.h"

static esp_timer_handle_t wakeTimer = nullptr;
static bool wakeReady = false;

static void finishWakePulse(void* arg) {

  gpio_set_level((gpio_num_t)WAKE_OUTPUT, 0);
}

void initWakeControl() {

  digitalWrite(WAKE_OUTPUT, LOW);
  pinMode(WAKE_OUTPUT, OUTPUT);

  esp_timer_create_args_t timerConfig = {};
  timerConfig.callback = &finishWakePulse;
  timerConfig.name = "parcelito_wake";

  esp_err_t result =
      esp_timer_create(&timerConfig, &wakeTimer);

  wakeReady = (result == ESP_OK);

  if (wakeReady) {
    Serial.println("BC547 WAKE CONTROL READY");
  } else {
    Serial.println("ERROR: WAKE TIMER FAILED");
  }
}

void startWakePulse() {
  if (!wakeReady) return;

  if (esp_timer_is_active(wakeTimer)) return;

  esp_err_t result =
      esp_timer_start_once(wakeTimer, 150000);

  if (result != ESP_OK) {
    digitalWrite(WAKE_OUTPUT, LOW);
    Serial.println("ERROR: WAKE PULSE FAILED");
    return;
  }

  digitalWrite(WAKE_OUTPUT, HIGH);
  Serial.println("WAKE PULSE STARTED");
}

void updateWakePulse() {

}
