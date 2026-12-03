#pragma once
#include <Arduino.h>

#define ESP_RX 16
#define ESP_TX 17
#define NANO_BAUD 9600

#define WAKE_OUTPUT 25

// Timers (ms)
static const unsigned long UPLOAD_INTERVAL     = 5000;
static const unsigned long LOG_INTERVAL        = 180000;
static const unsigned long WIFI_CHECK_INTERVAL = 10000;
static const unsigned long COMMAND_INTERVAL    = 3000;

// HTTP timeouts (ms)
static const uint16_t REPORT_TIMEOUT  = 4000;
static const uint16_t COMMAND_TIMEOUT = 3000;
