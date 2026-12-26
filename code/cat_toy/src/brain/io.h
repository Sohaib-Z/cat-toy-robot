// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// What the brain can sense and what it can do. Nothing in the brain touches the
// hardware directly. The real toy and the simulator both fill in Inputs, call
// Brain::step(), and act on Outputs. That is why the same brain runs in both.
#pragma once
#include <stdint.h>
#include "tuning.h"

// Which of the dock's three lights a dock finder can see. Left and right are as
// you see them when you face the dock, so a toy that sees only the left light is
// left of the dock's centre line and has to move right.
enum BeaconBits : uint8_t { kSeesLeft = 1, kSeesCentre = 2, kSeesRight = 4 };

enum FrontSensor { kFrontLeft, kFrontMiddle, kFrontRight };
enum DropSensor { kDropFrontLeft, kDropFrontRight, kDropRearLeft, kDropRearRight, kDropFrontMiddle };

struct Inputs {
  uint32_t ms = 0;                      // time since power-on

  float front[3] = {2000, 2000, 2000};  // clear distance ahead: left, middle, right
  float drop[tune::kDrops] = {15, 15, 15, 15, 15};     // distance to the floor
  uint32_t dropAgeMs[tune::kDrops] = {0}; // how old each of those readings is

  int32_t countLeft = 0;                // wheel counters, forward is up
  int32_t countRight = 0;

  float accel[3] = {0, 0, 1};           // in g: x forward, y left, z up
  float gyroZ = 0;                      // turning speed in rad/s, left is positive
  float jolt = 0;                       // sharpest knock since the last step, in g

  const float* heat = nullptr;          // a new 32 x 24 heat picture in deg C, or null
  uint8_t beacon[3] = {0, 0, 0};        // BeaconBits for the left, middle and right finder

  float batteryV = 3.9f;
  float coilV = 0;

  bool askedToStop = false;             // from the phone or web page
  bool quietHours = false;              // night time, if the toy knows the time
};

enum class Sound : uint8_t { None, Chirp, Crinkle, Squeak, Hello, Sleepy, Oops };

struct Outputs {
  float motorLeft = 0;                  // -1 to 1
  float motorRight = 0;
  float tailDeg = 90;                   // 90 is straight back
  bool tailOn = false;                  // off between wags, so it can't cook itself
  Sound sound = Sound::None;            // start this sound now
};
