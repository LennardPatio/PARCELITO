#pragma once

#include <Arduino.h>

namespace PowerManager {
  void begin();
  bool sleepNow();
  bool wasWoken();
}
