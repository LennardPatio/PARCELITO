#include "State.h"

String parcelStatus = "UNKNOWN";
String doorStatus = "UNKNOWN";
String lockStatus = "UNKNOWN";
String currentMode = "UNKNOWN";

long weightRaw = 0;
float weightGrams = 0.0f;
bool rawWeightReady = false;
bool gramsReady = false;

bool parcelReceived = false;
bool doorReceived = false;

String pendingEvent = "";
unsigned long eventCounter = 0;

static String eventQueue[EVENT_QUEUE_SIZE];
static byte eventQueueCount = 0;

bool enqueueEvent(const String& eventName) {
  if (eventName.length() == 0) return false;

  if (eventQueueCount >= EVENT_QUEUE_SIZE) {
    Serial.println("EVENT QUEUE FULL");
    return false;
  }

  eventQueue[eventQueueCount] = eventName;
  eventQueueCount++;

  Serial.print("EVENT QUEUED: ");
  Serial.println(eventName);

  return true;
}

String peekEvent() {
  if (eventQueueCount == 0) return "";
  return eventQueue[0];
}

void removeEvent() {
  if (eventQueueCount == 0) return;

  for (byte i = 1; i < eventQueueCount; i++) {
    eventQueue[i - 1] = eventQueue[i];
  }

  eventQueueCount--;
  eventQueue[eventQueueCount] = "";
}

byte getEventQueueCount() {
  return eventQueueCount;
}

