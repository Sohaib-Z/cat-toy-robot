// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#pragma once
#include "Wire.h"
#define MLX90640_I2CADDR_DEFAULT 0x33
enum { MLX90640_CHESS, MLX90640_ADC_18BIT, MLX90640_8_HZ };
class Adafruit_MLX90640 {
 public:
  bool begin(uint8_t address, TwoWire*) { return address == 0x33; }
  void setMode(int) {}
  void setResolution(int) {}
  void setRefreshRate(int) {}
  int getFrame(float* t);
};
