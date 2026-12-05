#pragma once
#include <Wire.h>
#include <SPI.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Keypad_I2C.h>
#include <HX711.h>
#include <MFRC522.h>

extern LiquidCrystal_I2C lcd;
extern Keypad_I2C keypad;
extern HX711 scale;
extern MFRC522 rfid;

void initKeypad();
