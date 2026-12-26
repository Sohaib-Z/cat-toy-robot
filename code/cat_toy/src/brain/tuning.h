// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Every number you might want to tweak, in one place.
//
// Directions in the program are the TOY'S OWN left and right, as if you were
// sitting inside it looking out of its face. (The wiring guide says "right" and
// "left" as you see them when you face the toy, which is the other way round.
// pins.h does the swap, so you never have to think about it here.)
//
// Distances are in millimetres, angles in radians, speeds in mm/s.
#pragma once
#include <math.h>
#include <stdint.h>

namespace tune {

constexpr float kPi = 3.14159265f;
constexpr float deg(float d) { return d * kPi / 180.0f; }

// ---- The toy's body. These come from the 3D model. ----
constexpr float kTrack = 105.8f;          // between the middles of the two tyres
constexpr float kWheelDiameter = 43.0f;
constexpr float kBumperRadius = 75.5f;
// Where the drop sensors look, forward and left of the toy's middle:
// front left, front right, rear left, rear right, front middle
constexpr int kDrops = 5;
constexpr float kDropX[kDrops] = {47.3f, 47.3f, -43.9f, -43.9f, 50};
constexpr float kDropY[kDrops] = {57.9f, -57.9f, 58.8f, -58.8f, 0};
constexpr float kCountsPerTurn = 1400.0f; // encoder edges for one turn of a wheel (check yours!)
constexpr float kMmPerCount = kPi * kWheelDiameter / kCountsPerTurn;

// ---- Speeds ----
constexpr float kMaxSpeed = 400.0f;       // the motors can do about 500 on 5 V
constexpr float kRoamSpeed = 200.0f;
constexpr float kDockSpeed = 80.0f;
constexpr float kMaxTurn = 5.0f;          // rad/s

// ---- Safety ----
constexpr float kDropLimit = 50.0f;       // floor further away than this = a ledge
constexpr uint32_t kSensorTimeoutMs = 250;// a drop sensor this quiet counts as a ledge
constexpr uint32_t kStallMs = 400;        // wheel pushed but not turning: cut it
constexpr uint32_t kStallRestMs = 1500;
constexpr float kLiftTilt = deg(35);      // leaning more than this = picked up or flipped
constexpr uint32_t kMaxPlayMs = 15UL * 60 * 1000;   // then it rests
constexpr uint32_t kRestMs = 10UL * 60 * 1000;
constexpr uint32_t kMaxLostMs = 15UL * 60 * 1000;    // can't get home: park and stay quiet

// ---- Battery (one lithium cell) ----
constexpr float kBatteryGoHome = 3.68f;   // about 15% left
constexpr float kBatteryEmpty = 3.30f;    // stop driving altogether
constexpr float kBatteryFull = 4.10f;     // ready to play again
constexpr float kCoilOn = 3.8f;           // volts on the charging coil = parked properly

// ---- Finding the cat by heat ----
constexpr int kHeatCols = 32;
constexpr int kHeatRows = 24;
constexpr float kHeatFovX = deg(110);
constexpr float kHeatFovY = deg(75);
constexpr float kWarmerBy = 2.2f;         // this many degrees above the room = something warm
constexpr float kTooHot = 40.0f;          // hotter than a cat: a heater, a mug, a lamp

}  // namespace tune
