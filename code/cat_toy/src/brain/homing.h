// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Finds the dock by its three infrared lights and parks on the charging pad.
//
// The left light shines to the left of the dock, the right light to the right,
// and the narrow middle light only along the centre line. So which lights the
// toy can see says which side of the line it is on, and which of its three
// finders sees them says which way it is facing.
//
// Light bounces, so a wall or a table leg opposite the dock can look like a second dock.
// Two things sort that out: the toy's own map says roughly where the dock should be, and
// a "dock" that turned out to be a wall is remembered and ignored for a while.
#pragma once
#include "wheels.h"

class Homing {
 public:
  enum class Step : uint8_t { Search, Travel, Approach, Cross, DriveIn, Nudge, BackOff, Parked };

  void begin(const Inputs& in);
  // Where the map says the dock is. Bearing is from the toy's face, left is positive.
  void hint(bool known, float bearing, float distance) { known_ = known; hintBearing_ = bearing; hintDistance_ = distance; }
  // Works out how to drive this moment. Returns true once it is parked and charging.
  bool step(const Inputs& in, Wheels& wheels, float& forward, float& turn);
  Step now() const { return step_; }
  bool ignoreObstacles() const { return step_ == Step::DriveIn || step_ == Step::Nudge; }
  bool wantsToTravel() const { return step_ == Step::Travel; }
  void doneTravelling(const Inputs& in) { go(Step::Search, in); }
  bool seesDock() const { return seen_; }
  int retries() const { return retries_; }

 private:
  void go(Step s, const Inputs& in);
  void look(const Inputs& in, const Pose& p);
  bool mustBeEcho(float bearing, const Pose& p, uint32_t now) const;
  void rememberEcho(const Pose& p, uint32_t now);
  Step step_ = Step::Search;
  uint32_t since_ = 0, lastSeen_ = 0, lastCentre_ = 0, lastRead_ = 0;
  float bearing_ = 0, turned_ = 0, lastHeading_ = 0, startX_ = 0, startY_ = 0, aim_ = 0, way_ = 1;
  bool seen_ = false, centre_ = false, left_ = false, right_ = false;
  int nudges_ = 0, retries_ = 0, streak_ = 0, odd_ = 0, blocks_ = 0;
  uint32_t grace_ = 0;
  uint8_t phase_ = 0;
  bool known_ = false;
  float hintBearing_ = 0, hintDistance_ = 0;
  struct Echo { float x = 0, y = 0; uint32_t until = 0; } echoes_[4];
  int nextEcho_ = 0;
};
const char* nameOf(Homing::Step s);
