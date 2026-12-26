// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#pragma once
#include "Wire.h"

class VL53L0X {
 public:
  enum { SYSTEM_INTERRUPT_CLEAR = 0x0B, RESULT_INTERRUPT_STATUS = 0x13, RESULT_RANGE_STATUS = 0x14 };
  void setBus(TwoWire* b) { bus_ = b; }
  void setTimeout(uint16_t) {}
  void setAddress(uint8_t a);
  bool init();
  bool setMeasurementTimingBudget(uint32_t us);
  void startContinuous();
  uint8_t readReg(uint8_t reg);
  uint16_t readReg16Bit(uint8_t reg);
  void writeReg(uint8_t reg, uint8_t value);

 private:
  TwoWire* bus_ = nullptr;
  uint8_t address_ = 0x29;
};
