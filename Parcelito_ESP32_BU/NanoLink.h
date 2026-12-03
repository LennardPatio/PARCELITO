#pragma once
#include <Arduino.h>

void initNanoLink();                     
void receiveNanoData();                   
void sendNanoCommand(const String& cmd);  
