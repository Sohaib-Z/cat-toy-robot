// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Ten sensors share two wires, and three little loops talk to them at once.
//
// The normal Wire library makes the loops take turns to ask, but it keeps every
// answer in one letterbox. If a second loop asks before the first has picked up its
// answer, the first one reads somebody else's post. For a drop sensor that could mean
// "floor's fine" when it isn't, so here every loop gets a letterbox of its own.
#pragma once
#include <Arduino.h>
#include <Wire.h>

class SharedBus : public TwoWire {
 public:
  SharedBus() : TwoWire(0), turn_(xSemaphoreCreateRecursiveMutex()) {}

  void beginTransmission(uint8_t address) override {
    xSemaphoreTakeRecursive(turn_, portMAX_DELAY);
    TwoWire::beginTransmission(address);
  }
  uint8_t endTransmission(bool stop) override {
    const uint8_t result = TwoWire::endTransmission(stop);
    if (stop) xSemaphoreGiveRecursive(turn_);       // without a stop, requestFrom comes next and finishes it
    return result;
  }
  uint8_t endTransmission() override { return endTransmission(true); }

  size_t requestFrom(uint8_t address, size_t size, bool stop) override {
    xSemaphoreTakeRecursive(turn_, portMAX_DELAY);
    const bool unfinished = nonStop;
    const size_t got = TwoWire::requestFrom(address, size, stop);
    Box* b = box(true);
    b->length = b->at = 0;
    while (b->length < got && b->length < sizeof b->data) b->data[b->length++] = (uint8_t)TwoWire::read();
    xSemaphoreGiveRecursive(turn_);
    if (unfinished) xSemaphoreGiveRecursive(turn_);
    return got;
  }
  size_t requestFrom(uint8_t address, size_t size) override { return requestFrom(address, size, true); }

  int available() override { const Box* b = box(false); return b ? (int)(b->length - b->at) : 0; }
  int read() override { Box* b = box(false); return b && b->at < b->length ? b->data[b->at++] : -1; }
  int peek() override { const Box* b = box(false); return b && b->at < b->length ? b->data[b->at] : -1; }

 private:
  struct Box { TaskHandle_t owner = nullptr; size_t length = 0, at = 0; uint8_t data[I2C_BUFFER_LENGTH]; };
  Box* box(bool make) {
    const TaskHandle_t me = xTaskGetCurrentTaskHandle();
    for (Box& b : boxes_) {
      if (b.owner == me) return &b;
      if (!b.owner && make) { b.owner = me; return &b; }   // only while holding the turn
    }
    return make ? &boxes_[kBoxes - 1] : nullptr;
  }
  static constexpr int kBoxes = 6;
  Box boxes_[kBoxes];
  SemaphoreHandle_t turn_;
};
