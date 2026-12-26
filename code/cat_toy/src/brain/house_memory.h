// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The toy's own memory of the house, measured from the dock.
//
// It has no camera and nobody gives it a floor plan. It draws a rough map as it
// drives: squares it has been through or can see across are clear, squares where
// a distance sensor stopped or a wheel jammed are blocked, and a ledge is never
// forgotten. It uses that to find its way to places it hasn't checked, to the
// spots where the cat likes to be, and back home.
#pragma once
#include <stddef.h>
#include "wheels.h"
#include "noise.h"

class HouseMemory {
 public:
  static constexpr int kSize = 64;                // 64 x 15 cm = 9.6 m across
  static constexpr int kBehind = 8;               // the dock stands against a wall, so most of the map is in front
  static constexpr float kSquare = 150;
  static constexpr int kCoarse = 16;              // 16 x 60 cm, for where the cat likes to be

  void look(const Inputs& in, const Pose& p);     // add what the sensors see right now
  void bumped(float x, float y) { mark(x, y, 30); }
  void ledge(float x, float y);
  void sawCat(float x, float y);
  void visited(float x, float y);                 // had a look there, so try somewhere else next
  void newTrip();                                 // things get moved, so trust old notes less

  // Lost, or carried somewhere else: put the good map in a drawer and start a fresh one.
  // Once it's back on the dock, it knows where it is again and takes the good one out.
  void setAside();
  void bringBack();
  void doubt();                                   // nothing adds up: trust the blocked squares less

  // Picks somewhere worth going: new places, and places the cat likes.
  bool pickTarget(const Pose& from, Dice& dice, float& x, float& y);
  // The next point to steer for on the way there. False if there's no way through.
  bool wayTo(const Pose& from, float x, float y, float& nextX, float& nextY);
  bool nearLedge(float x, float y) const;
  bool driven(float x, float y) const;            // has it rolled over this square on this trip?

  int at(int col, int row) const { return map_[row * kSize + col]; }       // <0 clear, >0 blocked
  float catHere(int col, int row) const { return cat_[row * kCoarse + col] / 255.0f; }

  static constexpr size_t savedSize() { return kSize * kSize + kCoarse * kCoarse; }
  void save(uint8_t* to) const;
  void load(const uint8_t* from);

  static float middleX(int c) { return (c - kBehind + 0.5f) * kSquare; }    // where a square is, in mm from the dock
  static float middleY(int r) { return (r - kSize / 2 + 0.5f) * kSquare; }

 private:
  static constexpr int8_t kLedge = 127;
  static constexpr int kCells = kSize * kSize;
  static int col(float x) { return (int)floorf(x / kSquare) + kBehind; }
  static int row(float y) { return (int)floorf(y / kSquare) + kSize / 2; }
  static int coarse(float x, float y) {            // -1 if it's off the map
    const int c = col(x), r = row(y);
    return c < 0 || r < 0 || c >= kSize || r >= kSize ? -1 : r / 4 * kCoarse + c / 4;
  }
  static int index(float x, float y) {
    const int c = col(x), r = row(y);
    return c < 1 || r < 1 || c >= kSize - 1 || r >= kSize - 1 ? -1 : r * kSize + c;
  }
  void mark(float x, float y, int by);
  int cost(int i) const;                          // how hard it is to cross a square, 0 = can't
  void spread(int start);                         // how far is everywhere from here?
  int8_t map_[kCells] = {0}, drawer_[kCells] = {0};
  bool inDrawer_ = false;
  uint8_t cat_[kCoarse * kCoarse] = {0};
  uint8_t been_[kCells / 8] = {0};                // had a look there
  uint8_t driven_[kCells / 8] = {0};              // rolled over it, so the floor is really there
  uint16_t far_[kCells];
  int16_t next_[kCells];
  uint8_t from_[kCells];
};

// Learns the best way out when something is in the way. There are eight kinds of
// "blocked" (which of the three front sensors see something) and four ways to turn.
class EscapeLearner {
 public:
  static constexpr int kWays = 4;
  static float angle(int way) { static const float a[] = {70, -70, 140, -140}; return tune::deg(a[way]); }
  static int kind(const float* front) { return (front[0] < 350) | (front[1] < 300) << 1 | (front[2] < 350) << 2; }

  int choose(int kind, Dice& dice) const {
    if (dice.chance(0.10f)) return dice.pick(kWays);
    int best = 0;
    for (int w = 1; w < kWays; w++) if (value_[kind][w] > value_[kind][best]) best = w;
    return best;
  }
  // Better the further it got before it was blocked again.
  void learn(int kind, int way, float mmTravelled) {
    const float score = mmTravelled > 1200 ? 1 : mmTravelled / 1200;
    value_[kind][way] += 0.2f * (score - value_[kind][way]);
  }
  float value(int kind, int way) const { return value_[kind][way]; }

 private:
  // Starts out hopeful, and leaning away from the blocked side.
  float value_[8][kWays] = {{.8f, .8f, .7f, .7f}, {.5f, .9f, .5f, .8f}, {.8f, .8f, .8f, .8f}, {.5f, .9f, .6f, .9f},
                            {.9f, .5f, .8f, .5f}, {.7f, .7f, .9f, .9f}, {.9f, .5f, .9f, .6f}, {.6f, .6f, .9f, .9f}};
};
