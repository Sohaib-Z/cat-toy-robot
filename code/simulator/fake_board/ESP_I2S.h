// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#pragma once
#include "Arduino.h"
enum { I2S_MODE_STD, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO };
class I2SClass {
 public:
  void setPins(int bclk, int lrc, int din) { ok = bclk == 47 && lrc == 21 && din == 3; }
  bool begin(int, uint32_t, int, int) { return ok; }
  size_t write(uint8_t* data, size_t size);
  bool ok = false;
};
