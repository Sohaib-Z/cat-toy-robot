// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#pragma once
#include "Arduino.h"
#define I2C_BUFFER_LENGTH 128

class TwoWire {
 public:
  explicit TwoWire(int) {}
  virtual ~TwoWire() {}
  bool begin(int sda, int scl, uint32_t) { return sda == 8 && scl == 9; }
  virtual void beginTransmission(uint8_t address);
  virtual uint8_t endTransmission(bool stop);
  virtual uint8_t endTransmission() { return endTransmission(true); }
  virtual size_t requestFrom(uint8_t address, size_t size, bool stop);
  virtual size_t requestFrom(uint8_t address, size_t size) { return requestFrom(address, size, true); }
  size_t write(uint8_t b);
  virtual int available() { return length_ - at_; }
  virtual int read() { return at_ < length_ ? data_[at_++] : -1; }
  virtual int peek() { return at_ < length_ ? data_[at_] : -1; }

 protected:
  bool nonStop = false;

 private:
  uint8_t to_ = 0, sent_[8] = {0}, data_[128] = {0};
  int sentLength_ = 0, length_ = 0, at_ = 0;
};
