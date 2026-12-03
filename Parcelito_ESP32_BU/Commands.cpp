#include "Commands.h"
#include "Config.h"
#include "Secrets.h"
#include "WifiManager.h"
#include "NanoLink.h"
#include <HTTPClient.h>
#include "WakeControl.h"

static const char* const SUPPORTED_ACTIONS[] = {
  "AUTO",
  "MAINTENANCE",
  "SLEEP",
  "CHECK",
  "TEST_LED_GREEN",
  "TEST_LED_RED",
  "TEST_BUZZER"
};
static const byte ACTION_COUNT = sizeof(SUPPORTED_ACTIONS) / sizeof(SUPPORTED_ACTIONS[0]);


static void forwardCommand(const String& response) {

  if (response.indexOf("\"action\":\"WAKE\"") >= 0) {
    startWakePulse();
    Serial.println("WEBSITE WAKE COMMAND RECEIVED");
    return;
  }

  for (byte i = 0; i < ACTION_COUNT; i++) {

    String pattern =
      String("\"action\":\"") +
      SUPPORTED_ACTIONS[i] +
      "\"";

    if (response.indexOf(pattern) >= 0) {

      String cmd =
        String("CMD=") + SUPPORTED_ACTIONS[i];

      sendNanoCommand(cmd);

      Serial.println(cmd + " SENT TO NANO");
      return;
    }
  }

  Serial.println(
    "Command not forwarded: unsupported action"
  );
}

void checkWebsiteCommands() {
  if (!wifiConnected()) return;

  HTTPClient http;

  http.begin(COMMAND_URL);
  http.setTimeout(COMMAND_TIMEOUT);
  http.addHeader("X-Device-Key", DEVICE_KEY);

  int responseCode = http.GET();

  if (responseCode == 200) {
    String response = http.getString();

    if (response.indexOf("\"command\":null") >= 0 ||
        response.indexOf("\"command\": null") >= 0) {
      http.end();
      return;
    }

    Serial.println();
    Serial.println("WEBSITE COMMAND RECEIVED:");
    Serial.println(response);

    forwardCommand(response);
  } else {
    Serial.print("COMMAND HTTP ERROR: ");
    Serial.println(responseCode);
  }

  http.end();
}
