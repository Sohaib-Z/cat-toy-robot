// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "fake_board.h"
#include <vector>
#include "../../cat_toy/src/brain/beacon.h"
#include "Adafruit_MLX90640.h"
#include "ESP_I2S.h"
#include "VL53L0X.h"

int locksHeld = 0;
TaskHandle_t currentTask = "loop";

namespace {
World* toy = nullptr;
Dice dice(5);
uint64_t clockUs = 1000000;                 // micros() rolls over every 71 minutes, just like the real one

// ---- The wires, straight out of guide/wiring.md. "Right" and "left" there are as you see
// them when you face the toy, so its right is the toy's own left. This list is written
// from the guide, not from pins.h, so the two check each other. ----
constexpr int kRightMotorAin1 = 10, kRightMotorAin2 = 11, kLeftMotorBin1 = 12, kLeftMotorBin2 = 13;
constexpr int kRightCountC1 = 42, kRightCountC2 = 41, kLeftCountC1 = 40, kLeftCountC2 = 39;
constexpr int kTail = 14, kFinderMiddle = 16, kFinderRight = 17, kFinderLeft = 18, kBattery = 1, kParked = 2;

struct Chip { int wake; const char* what; uint8_t address = 0x29; bool running = false, fresh = false; uint64_t doneAt = 0; uint32_t takes = 33000; uint16_t mm = 8190; bool bad = false; };
Chip chips[8] = {{5, "front middle"}, {6, "front right"}, {7, "front left"}, {4, "drop front right"}, {15, "drop front left"},
                 {38, "drop rear right"}, {48, "drop rear left"}, {-1, "drop front middle"}};

int mode[50], level[50], bits[50];
uint32_t duty[50];
void (*onChange[50])() = {nullptr};
int32_t countsSent[2] = {0, 0};
int quad[2] = {2, 2};
int blinkOf = 0;
uint64_t nextBlink = 0;
float knock = 0;

bool awake(const Chip& c) { return !c.bad && (c.wake < 0 || !(mode[c.wake] == OUTPUT && level[c.wake] == LOW)); }
Chip* at(uint8_t address) {
  Chip* found = nullptr;
  for (Chip& c : chips) if (awake(c) && c.address == address) { if (found) fake::conflict = true; found = &c; }
  return found;
}
void setPin(int pin, int v) { if (level[pin] == v) return; level[pin] = v; if (onChange[pin]) onChange[pin](); }

// What each distance sensor really points at
float distanceFor(int i) {
  const Inputs& t = toy->in;
  switch (i) {
    case 0: return t.front[kFrontMiddle];
    case 1: return t.front[kFrontLeft];            // seen on the right = its own left
    case 2: return t.front[kFrontRight];
    case 3: return t.drop[kDropFrontLeft];
    case 4: return t.drop[kDropFrontRight];
    case 5: return t.drop[kDropRearLeft];
    case 6: return t.drop[kDropRearRight];
    default: return t.drop[kDropFrontMiddle];
  }
}
void updateChips() {
  for (int i = 0; i < 8; i++) {
    Chip& c = chips[i];
    c.bad = i == fake::silentEye;
    if (!awake(c)) { c.address = 0x29; c.running = c.fresh = false; continue; }     // loses its name when it sleeps
    if (c.running && !c.fresh && clockUs >= c.doneAt) {
      const float d = distanceFor(i);
      c.mm = d >= 1300 ? 8190 : (uint16_t)std::max(0.0f, d);
      c.fresh = true;
      c.doneAt = clockUs + c.takes;
    }
  }
}
}  // namespace

bool fake::conflict = false;
int fake::silentEye = -1;
bool fake::silentMotion = false;

// ---------------------------------------------------------------- Arduino basics
uint32_t millis() { return (uint32_t)(clockUs / 1000); }
uint32_t micros() { return (uint32_t)clockUs; }
void delay(uint32_t ms) { clockUs += (uint64_t)ms * 1000; updateChips(); }
void pinMode(int pin, int m) { mode[pin] = m; if (m == INPUT_PULLUP) level[pin] = HIGH; updateChips(); }
void digitalWrite(int pin, int v) { level[pin] = v; updateChips(); }
int digitalRead(int pin) { return level[pin]; }
void attachInterrupt(int pin, void (*f)(), int) { onChange[pin] = f; }
void analogReadResolution(int) {}
uint32_t analogReadMilliVolts(int pin) {
  const float v = pin == kBattery ? toy->in.batteryV : pin == kParked ? toy->in.coilV : 0;
  return (uint32_t)(v / 2 * 1000 + 0.5f);          // two equal resistors halve it
}
bool ledcAttach(int pin, uint32_t, int b) { bits[pin] = b; duty[pin] = 0; return true; }
bool ledcWrite(int pin, uint32_t d) { duty[pin] = d; return bits[pin] > 0; }

// ---------------------------------------------------------------- the sensor bus
void TwoWire::beginTransmission(uint8_t a) { to_ = a; sentLength_ = 0; nonStop = false; }
size_t TwoWire::write(uint8_t b) { if (sentLength_ < 8) sent_[sentLength_++] = b; return 1; }
uint8_t TwoWire::endTransmission(bool stop) {
  if (!stop) { nonStop = true; return 0; }
  updateChips();
  return to_ == 0x68 ? (fake::silentMotion ? 2 : 0) : to_ == 0x33 ? 0 : at(to_) ? 0 : 2;
}
size_t TwoWire::requestFrom(uint8_t a, size_t n, bool) {
  nonStop = false;
  length_ = at_ = 0;
  if (a != 0x68 || fake::silentMotion || sent_[0] != 0x3B) return 0;
  // The board lies flat with its parts facing up: z is up, and turning left is positive.
  const Inputs& t = toy->in;
  const float v[7] = {(t.accel[0] + knock) * 8192, t.accel[1] * 8192, t.accel[2] * 8192, 0, 0, 0, t.gyroZ * 57.29578f * 65.5f};
  for (float f : v) { const int16_t s = (int16_t)constrain(f, -32768.0f, 32767.0f); data_[length_++] = (uint8_t)(s >> 8); data_[length_++] = (uint8_t)s; }
  return n;
}

// ---------------------------------------------------------------- the distance sensors
void VL53L0X::setAddress(uint8_t a) { if (Chip* c = at(address_)) c->address = a; address_ = a; }
bool VL53L0X::init() { updateChips(); return bus_ && at(address_) != nullptr; }
bool VL53L0X::setMeasurementTimingBudget(uint32_t us) { Chip* c = at(address_); if (c) c->takes = us; return c; }
void VL53L0X::startContinuous() { if (Chip* c = at(address_)) { c->running = true; c->fresh = false; c->doneAt = clockUs + c->takes; } }
uint8_t VL53L0X::readReg(uint8_t reg) { updateChips(); const Chip* c = at(address_); return reg == RESULT_INTERRUPT_STATUS && c && c->fresh ? 0x44 : 0x40; }
uint16_t VL53L0X::readReg16Bit(uint8_t reg) { const Chip* c = at(address_); return c && reg == RESULT_RANGE_STATUS + 10 ? c->mm : 0xFFFF; }
void VL53L0X::writeReg(uint8_t reg, uint8_t) { Chip* c = at(address_); if (c && reg == SYSTEM_INTERRUPT_CLEAR) c->fresh = false; }

int Adafruit_MLX90640::getFrame(float* t) {        // the chip numbers its columns the other way round
  for (int r = 0; r < tune::kHeatRows; r++)
    for (int c = 0; c < tune::kHeatCols; c++) t[r * tune::kHeatCols + c] = toy->heat[r * tune::kHeatCols + tune::kHeatCols - 1 - c];
  return 0;
}
size_t I2SClass::write(uint8_t*, size_t size) { return size; }

// ---------------------------------------------------------------- between the house and the pins
void fake::plugInto(World* w) {
  toy = w;
  for (Chip& c : chips) { c.address = 0x29; c.running = c.fresh = false; }
  for (int i = 0; i < 50; i++) { mode[i] = INPUT; level[i] = HIGH; duty[i] = 0; onChange[i] = nullptr; }
  countsSent[0] = countsSent[1] = 0;
  quad[0] = quad[1] = 2;                        // both signals high, like the pull-ups leave them
  conflict = false;
  nextBlink = clockUs;
  blinkOf = 0;
}

void fake::moveWires() {
  const uint64_t end = clockUs + 20000;
  const Inputs& t = toy->in;

  // Wheel counters: two signals a quarter turn apart
  const int32_t want[2] = {t.countLeft, t.countRight};
  const int pins[2][2] = {{kRightCountC1, kRightCountC2}, {kLeftCountC1, kLeftCountC2}};
  static const int kC1[4] = {0, 1, 1, 0}, kC2[4] = {0, 0, 1, 1};
  for (int w = 0; w < 2; w++)
    while (countsSent[w] != want[w]) {
      const int d = want[w] > countsSent[w] ? 1 : -1;
      countsSent[w] += d;
      quad[w] = (quad[w] + d) & 3;
      setPin(pins[w][0], kC1[quad[w]]);
      setPin(pins[w][1], kC2[quad[w]]);
    }

  // The dock's real blinks, stretched and squeezed the way a real light receiver does it
  const int finderPin[3] = {kFinderRight, kFinderMiddle, kFinderLeft};     // its own left, middle, right
  while (nextBlink < end - 2500) {
    const uint64_t start = nextBlink;
    const uint32_t length = (uint32_t)((float)beacon::kBlinkUs[blinkOf] + (dice.unit() - 0.45f) * 280);
    for (int f = 0; f < 3; f++) {
      if (!(t.beacon[f] & (1 << blinkOf))) continue;
      clockUs = start;
      setPin(finderPin[f], LOW);
      clockUs = start + length;
      setPin(finderPin[f], HIGH);
    }
    nextBlink = start + beacon::kBlinkUs[blinkOf] + beacon::kGapUs + (blinkOf == 2 ? beacon::kRestUs : 0);
    blinkOf = (blinkOf + 1) % 3;
  }
  knock = t.jolt > 0.12f ? t.jolt : 0;
  clockUs = end;
  updateChips();
}

void fake::wheelsFromPins(Outputs& out) {
  // The DRV8833 drives the motor while exactly one of its two inputs is on.
  auto power = [](int in1, int in2) { return bits[in1] ? ((float)duty[in1] - (float)duty[in2]) / (float)((1 << bits[in1]) - 1) : 0.0f; };
  out.motorLeft = power(kRightMotorAin1, kRightMotorAin2);                 // seen on the right = its own left
  out.motorRight = power(kLeftMotorBin1, kLeftMotorBin2);
}
float fake::tailPulseMs() { return (float)duty[kTail] / 16383.0f * 20; }
