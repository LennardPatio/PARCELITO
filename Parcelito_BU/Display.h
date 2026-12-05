#pragma once
#include <Arduino.h>

void showMessage(const char* line1, const char* line2, unsigned long holdMs = 0);
void beep(unsigned int duration);

void updateDisplay();

void displayCancelHold();
