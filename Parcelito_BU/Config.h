#pragma once
#include <Arduino.h>

// pins 
#define WAKE_PIN    2
#define HX_DT       3
#define HX_SCK      4
#define IR_PIN      5
#define GREEN_LED   6
#define BUZZER_PIN  7
#define LOCK_PIN    8
#define REED_PIN    9
#define RFID_SS     10
#define RFID_RST    A2
#define RED_LED     A0

// i2c addresses
#define LCD_ADDR     0x27
#define KEYPAD_ADDR  0x20

// 4x4 keypad
#define KEYPAD_ROWS 4
#define KEYPAD_COLS 4

static const unsigned long UNLOCK_TIME      = 3000;
static const unsigned long ACCESS_TIMEOUT   = 8000;
static const unsigned long STATUS_INTERVAL  = 2000;
static const unsigned long WARNING_INTERVAL = 30000;
static const unsigned long WEIGHT_INTERVAL  = 3000;
static const unsigned long DISPLAY_INTERVAL = 2000;

//load cell calibration
static const float WEIGHT_SCALE_FACTOR = 448.56;

// rfid 
static const byte ownerUID1[] = { 0xAA, 0xEC, 0x8F, 0x32 };
static const byte ownerUID2[] = { 0xCA, 0x70, 0xD3, 0x3E };

// delivery PIN
static const char DELIVERY_PIN[] = "1234";
#define PIN_MAX_LENGTH 6
