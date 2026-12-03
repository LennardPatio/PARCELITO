#include "Reports.h"
#include "Config.h"
#include "Secrets.h"
#include "State.h"
#include "WifiManager.h"
#include <WiFi.h>
#include <HTTPClient.h>


static String deviceId() {
  return String((uint32_t)ESP.getEfuseMac(), HEX);
}

static String jsonNumberOrNull(bool ready, const String& value) {
  return ready ? value : String("null");
}

static int postJson(const String& json, String& body) {
  HTTPClient http;

  http.begin(SERVER_URL);
  http.setTimeout(REPORT_TIMEOUT);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-Key", DEVICE_KEY);

  int code = http.POST(json);

  if (code >= 200 && code < 300) {
    body = http.getString();
  }

  http.end();
  return code;
}

void sendSensorData() {
  if (!wifiConnected()) {
    Serial.println("SERVER: Wi-Fi unavailable");
    return;
  }

  if (!parcelReceived || !doorReceived) {
    Serial.println("SERVER: Waiting for Nano data");
    return;
  }

  String reportID = "esp32-" + deviceId() + "-" + String(esp_random(), HEX) + "-" + String(millis());

  String json = "{";
  json += "\"id\":\"" + reportID + "\",";
  json += "\"type\":\"status\",";
  json += "\"data\":{";
  json += "\"parcel\":\"" + parcelStatus + "\",";
  json += "\"door\":\"" + doorStatus + "\",";
  json += "\"lock\":\"" + lockStatus + "\",";
  json += "\"mode\":\"" + currentMode + "\",";
  json += "\"weight_raw\":" + jsonNumberOrNull(rawWeightReady, String(weightRaw)) + ",";
  json += "\"weight_g\":" + jsonNumberOrNull(gramsReady, String(weightGrams, 1));
  json += "}}";

  Serial.println();
  Serial.println("Sending sensor data to Flask...");
  Serial.println("STATUS JSON BEING SENT:");
  Serial.println(json);

  String body;
  int responseCode = postJson(json, body);

  Serial.print("HTTP RESPONSE: ");
  Serial.println(responseCode);

  if (responseCode >= 200 && responseCode < 300) {
    Serial.println("SENSOR DATA SENT SUCCESSFULLY!");
    Serial.println(body);
  } else {
    Serial.println("Failed to send sensor data.");
  }
}

void sendDataLog() {
  if (!wifiConnected()) {
    Serial.println("LOG: Wi-Fi unavailable");
    return;
  }

  if (!parcelReceived || !doorReceived) {
    Serial.println("LOG: Waiting for Nano data");
    return;
  }

  String reportID = "log-" + deviceId() + "-" + String(millis());

  String json = "{";
  json += "\"id\":\"" + reportID + "\",";
  json += "\"type\":\"log\",";
  json += "\"data\":{";
  json += "\"parcel\":\"" + parcelStatus + "\",";
  json += "\"door\":\"" + doorStatus + "\",";
  json += "\"lock\":\"" + lockStatus + "\",";
  json += "\"weight_g\":" + jsonNumberOrNull(gramsReady, String(weightGrams, 1)) + ",";
  json += "\"weight_raw\":" + jsonNumberOrNull(rawWeightReady, String(weightRaw));
  json += "}}";

  Serial.println();
  Serial.println("Saving 3-minute sensor log...");

  String body;
  int responseCode = postJson(json, body);

  Serial.print("LOG HTTP RESPONSE: ");
  Serial.println(responseCode);

  if (responseCode >= 200 && responseCode < 300) {
    Serial.println("SENSOR LOG SAVED!");
    Serial.println(body);
  } else {
    Serial.println("Failed to save sensor log.");
  }
}


void sendPendingEvent() {

  if (getEventQueueCount() == 0) return;

  if (!wifiConnected()) return;

  static String pendingID = "";
  static unsigned long lastAttempt = 0;

  if (lastAttempt != 0 &&
      millis() - lastAttempt < 3000UL) {
    return;
  }

  lastAttempt = millis();

  String eventName = peekEvent();

  if (eventName.length() == 0) return;

  if (pendingID.length() == 0) {
    eventCounter++;

    pendingID =
      "event-" + deviceId() + "-" +
      String(esp_random(), HEX) + "-" +
      String(eventCounter);
  }

  String json = "{";
  json += "\"id\":\"" + pendingID + "\",";
  json += "\"type\":\"event\",";
  json += "\"kind\":\"" + eventName + "\",";
  json += "\"detail\":\"Reported by Arduino Nano\"";
  json += "}";

  Serial.print("SENDING QUEUED EVENT: ");
  Serial.println(eventName);

  String body;
  int responseCode = postJson(json, body);

  Serial.print("EVENT HTTP RESPONSE: ");
  Serial.println(responseCode);

  if (responseCode >= 200 && responseCode < 300) {
    Serial.println("EVENT SAVED!");

    removeEvent();

    pendingID = "";

    Serial.print("EVENTS REMAINING: ");
    Serial.println(getEventQueueCount());

  } else {

    Serial.println("EVENT NOT SAVED: will retry");
  }
}
