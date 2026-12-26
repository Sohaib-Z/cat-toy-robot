// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "hardware.h"
#include <Adafruit_MLX90640.h>
#include <Arduino.h>
#include <ESP_I2S.h>
#include <VL53L0X.h>
#include "pins.h"
#include "settings.h"
#include "shared_bus.h"
#include "src/brain/beacon.h"
#include "src/brain/sounds.h"

namespace {
SharedBus bus;

// ---- Distance sensors: three look ahead, five look down ----
struct Eye { int wake; uint8_t address; VL53L0X chip = {}; bool ok = false; uint16_t mm = 8190; uint32_t at = 0; };
// They all start out at the same address, so each gets its own. 0x33 is the heat sensor's.
constexpr int kFronts = 3, kEyes = kFronts + tune::kDrops, kAlwaysAwake = -1;
Eye eyes[kEyes] = {{PIN_WAKE_FRONT_LEFT, 0x30}, {PIN_WAKE_FRONT_MIDDLE, 0x31}, {PIN_WAKE_FRONT_RIGHT, 0x32},
                   {PIN_WAKE_DROP_FRONT_LEFT, 0x34}, {PIN_WAKE_DROP_FRONT_RIGHT, 0x35},
                   {PIN_WAKE_DROP_REAR_LEFT, 0x36}, {PIN_WAKE_DROP_REAR_RIGHT, 0x37}, {kAlwaysAwake, 0x38}};

bool answers(uint8_t address) { bus.beginTransmission(address); return bus.endTransmission() == 0; }

void sleepEye(const Eye& e) { digitalWrite(e.wake, LOW); pinMode(e.wake, OUTPUT); digitalWrite(e.wake, LOW); }
bool wakeEye(Eye& e, bool looksDown) {
  e.chip = VL53L0X();                             // start fresh, at the address they all have at first
  e.chip.setBus(&bus);
  if (e.wake != kAlwaysAwake) { pinMode(e.wake, INPUT); delay(5); }   // let go, and it wakes up by itself
  // The always-awake one keeps its new address if only the main board restarted.
  if (e.wake == kAlwaysAwake && answers(e.address)) e.chip.setAddress(e.address);
  e.chip.setTimeout(100);
  e.ok = e.chip.init();
  if (!e.ok) { if (e.wake != kAlwaysAwake) sleepEye(e); return false; }   // a silent one mustn't block the next
  e.chip.setAddress(e.address);
  e.chip.setMeasurementTimingBudget(looksDown ? 20000 : 33000);
  e.chip.startContinuous();
  e.mm = 8190;
  e.at = millis();
  return true;
}

// ---- Motion sensor (MPU-6050) ----
constexpr uint8_t kMotion = 0x68;
bool motionOk = false;
float upSign = 1, restX = 0, restY = 0;
volatile float accelZ = 0, turnRate = 0, worstJolt = 0;
volatile uint32_t motionAt = 0;

bool motionWrite(uint8_t reg, uint8_t value) {
  bus.beginTransmission(kMotion);
  bus.write(reg);
  bus.write(value);
  return bus.endTransmission() == 0;
}
bool motionRead(int16_t* v) {                     // ax ay az temperature gx gy gz
  bus.beginTransmission(kMotion);
  bus.write((uint8_t)0x3B);
  if (bus.endTransmission(false) != 0) return false;
  if (bus.requestFrom(kMotion, (uint8_t)14) != 14) return false;
  for (int i = 0; i < 7; i++) { const int hi = bus.read(), lo = bus.read(); v[i] = (int16_t)(hi << 8 | lo); }
  return true;
}

// ---- Heat sensor (MLX90640). Two pictures, so one can be read while the other fills ----
Adafruit_MLX90640 heatChip;
bool heatOk = false;
float pictures[2][tune::kHeatCols * tune::kHeatRows], turned[tune::kHeatCols * tune::kHeatRows];
volatile int ready = -1;
int filling = 0;

// ---- Wheel counters ----
volatile int32_t countLeft = 0, countRight = 0;
volatile uint8_t wasLeft = 0, wasRight = 0;
// Old two signals and new two signals make a number from 0 to 15. This says which way it moved.
DRAM_ATTR const int8_t kStep[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
void IRAM_ATTR leftCount() {
  const uint8_t now = (uint8_t)(digitalRead(PIN_LEFT_COUNT_1) << 1 | digitalRead(PIN_LEFT_COUNT_2));
  countLeft = countLeft + kStep[wasLeft << 2 | now];
  wasLeft = now;
}
void IRAM_ATTR rightCount() {
  const uint8_t now = (uint8_t)(digitalRead(PIN_RIGHT_COUNT_1) << 1 | digitalRead(PIN_RIGHT_COUNT_2));
  countRight = countRight + kStep[wasRight << 2 | now];
  wasRight = now;
}

// ---- Dock finders ----
beacon::Decoder finders[3];
volatile uint32_t blinkStart[3] = {0, 0, 0};
constexpr int kFinderPin[3] = {PIN_FINDER_LEFT, PIN_FINDER_MIDDLE, PIN_FINDER_RIGHT};
portMUX_TYPE finderLock = portMUX_INITIALIZER_UNLOCKED;
void IRAM_ATTR finder(int i) {                    // the finder's pin goes low while it sees a blink
  const uint32_t now = micros();
  if (digitalRead(kFinderPin[i]) == LOW) { blinkStart[i] = now; return; }
  portENTER_CRITICAL_ISR(&finderLock);
  finders[i].blink(now, now - blinkStart[i]);
  portEXIT_CRITICAL_ISR(&finderLock);
}
void IRAM_ATTR finder0() { finder(0); }
void IRAM_ATTR finder1() { finder(1); }
void IRAM_ATTR finder2() { finder(2); }

// ---- Sound ----
I2SClass speaker;
SoundMaker maker;
volatile int nextSound = 0;

constexpr int kPwmHz = 20000, kPwmBits = 10, kPwmTop = (1 << kPwmBits) - 1;
void motor(int pin1, int pin2, float power, bool flip) {
  if (flip) power = -power;
  power = constrain(power, -1.0f, 1.0f);
  const int gap = kPwmTop - (int)(fabsf(power) * kPwmTop);
  // One side stays on and the other blinks off. Between blinks the motor brakes itself,
  // which makes slow driving smooth. Both on (power 0) is a firm stop.
  ledcWrite(pin1, power >= 0 ? kPwmTop : gap);
  ledcWrite(pin2, power >= 0 ? gap : kPwmTop);
}
}  // namespace

hardware::Report hardware::begin() {
  // Motors first, and off, so nothing twitches while the rest starts.
  for (int pin : {PIN_LEFT_MOTOR_1, PIN_LEFT_MOTOR_2, PIN_RIGHT_MOTOR_1, PIN_RIGHT_MOTOR_2}) ledcAttach(pin, kPwmHz, kPwmBits);
  motorsOff();
  ledcAttach(PIN_TAIL_SERVO, 50, 14);
  ledcWrite(PIN_TAIL_SERVO, 0);

  Report r = {};
  for (Eye& e : eyes) if (e.wake != kAlwaysAwake) sleepEye(e);
  bus.begin(PIN_SDA, PIN_SCL, 400000);
  delay(10);
  for (int i = kEyes - 1; i >= 0; i--) {          // the always-awake one is last in the list, so it goes first
    const bool ok = wakeEye(eyes[i], i >= kFronts);
    (i < kFronts ? r.front[i] : r.drop[i - kFronts]) = ok;
  }

  motionOk = motionWrite(0x6B, 0x01) && motionWrite(0x1A, 0x01) && motionWrite(0x1B, 0x08) && motionWrite(0x1C, 0x08);
  int16_t v[7];                                   // which way up is the board?
  if (motionOk && motionRead(v)) upSign = v[2] < 0 ? -1.0f : 1.0f;
  r.motion = motionOk;

  heatOk = heatChip.begin(MLX90640_I2CADDR_DEFAULT, &bus);
  if (heatOk) {
    heatChip.setMode(MLX90640_CHESS);
    heatChip.setResolution(MLX90640_ADC_18BIT);
    heatChip.setRefreshRate(MLX90640_8_HZ);       // 8 half pictures = 4 whole ones a second
  }
  r.heat = heatOk;

  for (int pin : {PIN_LEFT_COUNT_1, PIN_LEFT_COUNT_2, PIN_RIGHT_COUNT_1, PIN_RIGHT_COUNT_2}) pinMode(pin, INPUT_PULLUP);
  leftCount(); rightCount();
  countLeft = 0;
  countRight = 0;
  attachInterrupt(digitalPinToInterrupt(PIN_LEFT_COUNT_1), leftCount, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_LEFT_COUNT_2), leftCount, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_RIGHT_COUNT_1), rightCount, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_RIGHT_COUNT_2), rightCount, CHANGE);

  for (int pin : kFinderPin) pinMode(pin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_FINDER_LEFT), finder0, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_FINDER_MIDDLE), finder1, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_FINDER_RIGHT), finder2, CHANGE);

  maker.volume = VOLUME;
  speaker.setPins(PIN_SOUND_BCLK, PIN_SOUND_LRC, PIN_SOUND_DIN);
  speaker.begin(I2S_MODE_STD, SoundMaker::kRate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  analogReadResolution(12);
  return r;
}

void hardware::read(Inputs& in) {
  const uint32_t now = millis();
  in.ms = now;
  for (int i = 0; i < kEyes; i++) {
    Eye& e = eyes[i];
    if (e.ok && (e.chip.readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 0x07)) {   // a new reading is waiting
      e.mm = e.chip.readReg16Bit((uint8_t)(VL53L0X::RESULT_RANGE_STATUS + 10));
      e.chip.writeReg(VL53L0X::SYSTEM_INTERRUPT_CLEAR, 0x01);
      e.at = now;
    }
    const bool nothing = e.mm > 1200;             // too far to say, or no echo at all
    if (i < kFronts) in.front[i] = !e.ok || nothing ? 2000 : e.mm;
    else { in.drop[i - kFronts] = nothing ? 400 : e.mm; in.dropAgeMs[i - kFronts] = e.ok ? now - e.at : 60000; }
  }
  in.countLeft = FLIP_LEFT_COUNT ? -countLeft : countLeft;
  in.countRight = FLIP_RIGHT_COUNT ? -countRight : countRight;

  // No news from the motion sensor means it can't tell if it's been picked up. Then the
  // brain is told it's upside down, which keeps the motors off.
  const bool fresh = motionOk && now - motionAt < 200;
  in.accel[2] = fresh ? accelZ : -1;
  in.gyroZ = fresh ? turnRate : 0;
  in.jolt = worstJolt;
  worstJolt = 0;

  in.heat = ready >= 0 ? pictures[ready] : nullptr;
  ready = -1;
  const uint32_t us = micros();
  for (int i = 0; i < 3; i++) {
    portENTER_CRITICAL(&finderLock);
    in.beacon[i] = finders[i].read(us);
    portEXIT_CRITICAL(&finderLock);
  }
  in.batteryV = analogReadMilliVolts(PIN_BATTERY_GAUGE) * 2 / 1000.0f;
  in.coilV = analogReadMilliVolts(PIN_COIL_GAUGE) * 2 / 1000.0f;
}

void hardware::write(const Outputs& out) {
  motor(PIN_LEFT_MOTOR_1, PIN_LEFT_MOTOR_2, out.motorLeft, FLIP_LEFT_MOTOR);
  motor(PIN_RIGHT_MOTOR_1, PIN_RIGHT_MOTOR_2, out.motorRight, FLIP_RIGHT_MOTOR);
  // A servo wants a pulse of 1 to 2 ms, 50 times a second. No pulse at all lets it rest.
  const float ms = 1.0f + constrain(out.tailDeg, 30.0f, 150.0f) / 180.0f;
  ledcWrite(PIN_TAIL_SERVO, out.tailOn ? (uint32_t)(ms / 20.0f * 16383) : 0);
  if (out.sound != Sound::None) nextSound = (int)out.sound;
}

void hardware::motorsOff() {
  for (int pin : {PIN_LEFT_MOTOR_1, PIN_LEFT_MOTOR_2, PIN_RIGHT_MOTOR_1, PIN_RIGHT_MOTOR_2}) ledcWrite(pin, 0);
}

void hardware::deadManTick(uint32_t lastStepMs) {
  if (millis() - lastStepMs > 250) motorsOff();
}

void hardware::motionTick() {
  if (!motionOk) return;
  int16_t v[7];
  if (!motionRead(v)) return;
  const float ax = v[0] / 8192.0f, ay = v[1] / 8192.0f;              // the +/-4 g range
  restX += (ax - restX) * 0.15f;                                     // steady lean and gentle pushes
  restY += (ay - restY) * 0.15f;
  const float jolt = hypotf(ax - restX, ay - restY);
  if (jolt > worstJolt) worstJolt = jolt;
  accelZ = upSign * v[2] / 8192.0f;
  turnRate = upSign * v[6] / 65.5f * (float)DEG_TO_RAD;              // the +/-500 degrees a second range
  motionAt = millis();
}

void hardware::heatTick() {
  if (!heatOk) { delay(500); return; }
  if (heatChip.getFrame(turned) != 0) { delay(20); return; }
  // The brain wants the picture the way the toy sees it: top left first.
  for (int r = 0; r < tune::kHeatRows; r++)
    for (int c = 0; c < tune::kHeatCols; c++) {
      const int fromRow = FLIP_HEAT_UP_DOWN ? tune::kHeatRows - 1 - r : r, fromCol = FLIP_HEAT_SIDEWAYS ? tune::kHeatCols - 1 - c : c;
      pictures[filling][r * tune::kHeatCols + c] = turned[fromRow * tune::kHeatCols + fromCol];
    }
  ready = filling;
  filling = 1 - filling;
}

void hardware::soundTick() {
  static int16_t samples[256];
  if (nextSound) { maker.play((Sound)nextSound); nextSound = 0; }
  maker.fill(samples, 256);
  speaker.write((uint8_t*)samples, sizeof samples);                  // waits until the speaker has room
}
