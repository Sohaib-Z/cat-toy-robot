// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Finds the cat in the heat sensor's 32 x 24 dots. No camera, no picture: just
// "something cat-sized and warm is over there, and it's moving".
#pragma once
#include "wheels.h"

struct CatSighting {
  bool seen = false;        // in the latest heat picture (and the one before)
  float bearing = 0;        // where it is, relative to the toy's face. Left is positive
  float distance = 0;       // a rough guess from how big it looks
  float activity = 0;       // 0 = asleep, 1 = leaping about
  float x = 0, y = 0;       // where that is in the house
  uint32_t lastSeenMs = 0;
  bool ever = false;
};

class CatFinder {
 public:
  void step(const Inputs& in, const Pose& pose);
  const CatSighting& cat() const { return cat_; }
  uint32_t msSinceSeen(uint32_t now) const { return cat_.ever ? now - cat_.lastSeenMs : 0xFFFFFFFFu; }
  void ignore(float x, float y, uint32_t until);   // leave whatever is there alone for a while
  float roomTemp() const { return room_; }
  int warmDots() const { return dots_; }

 private:
  struct Blob { int dots = 0; float col = 0, row = 0, heat = 0, peak = 0; int top = 99, bottom = -1, left = 99, right = -1; bool hot = false; };
  struct Spot { float x = 0, y = 0; uint32_t until = 0; };
  static float looks(const Blob& g);
  Blob best(const float* t, const Pose& pose, uint32_t now);
  bool ignored(float bearing, float distance, const Pose& p, uint32_t now) const;
  Spot spots_[4];
  int nextSpot_ = 0;
  CatSighting cat_;
  float room_ = 21;
  int dots_ = 0, streak_ = 0;
  float lastWorld_ = 0, lastSize_ = 0;
  uint32_t lastFrameMs_ = 0;
  int8_t mark_[tune::kHeatCols * tune::kHeatRows];
  int16_t todo_[tune::kHeatCols * tune::kHeatRows];
};
