#include "Hardware.h"
#include "Config.h"

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

static char keys[KEYPAD_ROWS][KEYPAD_COLS] = {
  { '1', '2', '3', 'A' },
  { '4', '5', '6', 'B' },
  { '7', '8', '9', 'C' },
  { '*', '0', '#', 'D' }
};

static byte rowPins[KEYPAD_ROWS] = { 0, 1, 2, 3 };
static byte colPins[KEYPAD_COLS] = { 4, 5, 6, 7 };

Keypad_I2C keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  KEYPAD_ROWS,
  KEYPAD_COLS,
  KEYPAD_ADDR,
  PCF8574);

HX711 scale;
MFRC522 rfid(RFID_SS, RFID_RST);

void initKeypad() {
  keypad.begin(makeKeymap(keys));
}
