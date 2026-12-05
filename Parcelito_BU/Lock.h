#pragma once
#include <Arduino.h>

void unlockDoor();
void updateLock();

bool isLockPulseActive();
bool isAccessSessionActive();

void markDoorOpened();
