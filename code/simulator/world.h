// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// A pretend house, a pretend toy and a pretend cat, for testing the real brain.
//
// The brain can't tell the difference: it gets the same kind of messy sensor
// readings it would get on the real toy, and it drives motors that slip, stall
// and lag. This file is only used on a computer. It never goes on the toy.
#pragma once
#include <string>
#include <vector>
#include "../cat_toy/src/brain/brain.h"

struct V2 { float x = 0, y = 0; };

// Everything solid is a line with a thickness (a "capsule"). Four of them make a box.
struct Wall { V2 a, b; float r; bool low; };          // low: too low for the distance sensors
struct Box { float x, y, w, h, angle, height; int kind; };   // for drawing. kind: see world.cpp
struct Rect { float x0, y0, x1, y1; };

struct HouseOptions {
  bool stairs = true, furniture = true, rug = true, heater = true, sunPatch = true;
  float sensorNoise = 1;       // 1 is normal, 2 is a bad day
  float beaconRange = 6000;    // how far away the dock's lights can be seen
};

struct Cat {
  float x = 0, y = 0, heading = 0, speed = 0;
  float excitement = 0;        // 0 asleep to 1 pouncing
  float bored = 0;
  bool lying = true;
  int swats = 0;
  float swatIn = 0, wanderIn = 60, goX = 0, goY = 0;
  bool walking = false;
  float likesMotion[kMotions], likesPace[kPaces], likesNoise[kNoises], lazy = 0.5f;
  float likes(const Move& m) const;     // 0 to 1. The toy never gets to see this
};

class World {
 public:
  explicit World(uint32_t seed, HouseOptions o = {});
  void step(float seconds);              // runs the house, the toy and the brain

  Brain brain;
  void (*board)(World&) = nullptr;       // see fake_board: takes over between the house and the brain
  Outputs out;
  Inputs in;
  Cat cat;

  // The toy as it really is (the brain only has a guess)
  float x = 0, y = 0, heading = 0, vx = 0, vy = 0, spin = 0;
  float battery = 1;                     // 1 is full
  bool fell = false, parked = false, held = false;
  double seconds = 0;
  float drainPerHour = 0.28f;
  Sound newSound = Sound::None;          // the last sound that started (reader clears it)

  // The house
  V2 dock; float dockHeading = 0;        // the way its mouth faces
  std::vector<Wall> walls;
  std::vector<Wall> rooms;               // just the walls of the house, for drawing
  std::vector<Box> boxes;
  std::vector<Rect> stairs, rugs;
  Rect floor{0, 0, 0, 0};
  std::vector<V2> catSpots;
  Rect sun{0, 0, 0, 0};
  V2 heater{0, 0}; bool hasHeater = false;
  float heat[tune::kHeatCols * tune::kHeatRows];

  void placeToy(float px, float py, float h) { x = px; y = py; heading = h; vx = vy = spin = 0; }
  void lift(bool up) { held = up; }
  bool jamLeft = false, jamRight = false, deadDropSensor = false;
  bool useCat = true;
  bool overStairs(float px, float py) const;
  V2 fromDock(float out, float side) const;   // a point measured from the parked spot

 private:
  void physics(float dt);
  void sense();
  void moveCat(float dt);
  void drawHeat();
  float ray(float px, float py, float a, float limit, bool distanceSensor, bool ignoreDock) const;
  void box(float cx, float cy, float w, float h, float angle, float height, int kind);
  HouseOptions opt_;
  Dice dice_;
  float wheelL_ = 0, wheelR_ = 0, turnsL_ = 0, turnsR_ = 0, jolt_ = 0, slowVx_ = 0, slowVy_ = 0;
  float kick_ = 0, kickX_ = 0, kickY_ = 0;
  uint32_t ms_ = 0;
  size_t dockWalls_ = 0;
  uint32_t dropAt_[tune::kDrops] = {0};
  float gyroDrift_ = 0;
};
