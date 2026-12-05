#include "Input.h"
#include "Config.h"
#include "Hardware.h"
#include "Display.h"
#include "Lock.h"

static char enteredPIN[PIN_MAX_LENGTH + 1] = "";
static byte pinLength = 0;

void clearPIN() {
  pinLength = 0;
  enteredPIN[0] = '\0';
}

bool pinInProgress() {
  return pinLength > 0;
}

// keypad
void handleKeypad() {
  char key = keypad.getKey();
  if (!key) return;

  if (isAccessSessionActive()) return;

  if (key >= '0' && key <= '9') {
    if (pinLength < PIN_MAX_LENGTH) {
      enteredPIN[pinLength++] = key;
      enteredPIN[pinLength] = '\0';
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Enter PIN:");
    lcd.setCursor(0, 1);

    for (byte i = 0; i < pinLength; i++) {
      lcd.print('*');
    }

    displayCancelHold();
  }

  if (key == '*') {
    clearPIN();
    showMessage("PIN CLEARED", "Enter PIN", 1000);
  }

  if (key == '#') {
    if (strcmp(enteredPIN, DELIVERY_PIN) == 0) {
      Serial.println(F("EVENT=PIN_AUTHORIZED"));
      unlockDoor();
    } else {
      Serial.println(F("EVENT=PIN_DENIED"));
      digitalWrite(RED_LED, HIGH);
      beep(450);
      showMessage("INVALID PIN", "Try Again", 1500);
    }

    clearPIN();
  }
}

// rfid

static bool isOwnerCard() {
  if (rfid.uid.size != 4) return false;

  bool match1 = true;
  bool match2 = true;

  for (byte i = 0; i < 4; i++) {
    if (rfid.uid.uidByte[i] != ownerUID1[i]) match1 = false;
    if (rfid.uid.uidByte[i] != ownerUID2[i]) match2 = false;
  }

  return match1 || match2;
}

void handleRFID() {
  if (isAccessSessionActive()) return;

  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  Serial.print(F("RFID_UID="));

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) Serial.print('0');

    Serial.print(rfid.uid.uidByte[i], HEX);
    if (i + 1 < rfid.uid.size) Serial.print(':');
  }

  Serial.println();

  bool authorized = isOwnerCard();

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  if (authorized) {
    Serial.println(F("EVENT=RFID_AUTHORIZED"));
    unlockDoor();
  } else {
    Serial.println(F("EVENT=RFID_DENIED"));
    beep(450);
    showMessage("RFID DENIED", "Unknown Card", 1500);
  }
}
