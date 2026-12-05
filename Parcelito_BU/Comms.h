#pragma once
#include <Arduino.h>

enum SystemMode {
  MODE_AUTO,
  MODE_MAINTENANCE,
  MODE_SLEEP
};

extern SystemMode currentMode;
extern bool sleepRequested;

void sendStatus();          
void checkESP32Command();
