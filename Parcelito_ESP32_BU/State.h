#pragma once
#include <Arduino.h>

extern String parcelStatus;
extern String doorStatus;
extern String lockStatus;
extern String currentMode;

extern long weightRaw;
extern float weightGrams;
extern bool rawWeightReady;
extern bool gramsReady;

extern bool parcelReceived;
extern bool doorReceived;

extern String pendingEvent;
extern unsigned long eventCounter;

const byte EVENT_QUEUE_SIZE = 12;

bool enqueueEvent(const String& eventName);
String peekEvent();
void removeEvent();
byte getEventQueueCount();

