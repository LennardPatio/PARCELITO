#pragma once
#include <Arduino.h>

extern bool parcelDetected;
extern bool doorOpen;
extern long weightRaw;
extern float weightGrams;
extern bool hxReady;

void initSensors();       // reads initial ir/reed state
void updateSensors();     // ir + reed switch
void updateWeight();      // hx711
void checkDoorWarning();  // door open too long alert
