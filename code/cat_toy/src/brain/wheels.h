// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Turns "drive at this speed" into motor power, measures what the wheels really
// did, and cuts a wheel that is being pushed but isn't turning.
#pragma once
#include "io.h"

struct Pose { float x = 0, y = 0, heading = 0; };   // where the toy thinks it is

float wrapAngle(float a);

class Wheels {
 public:
  void step(const Inputs& in, float dt);            // read the counters
  void drive(float forward, float turn, float dt);  // mm/s and rad/s
  void stop();
  void apply(Outputs& out) const;

  Pose pose;
  bool undisturbed = false;                         // set by the brain: no cat close by
  float speedLeft = 0, speedRight = 0;              // measured, mm/s
  float forwardSpeed() const { return (speedLeft + speedRight) / 2; }
  bool stalled() const { return stallCount_ > 0; }
  uint32_t stallsSeen() const { return stallsTotal_; }
  void clearStall() { stallCount_ = 0; restUntil_ = 0; }

 private:
  struct Side { float power = 0, integral = 0, target = 0, ramp = 0; uint32_t pushedMs = 0; };
  void side(Side& s, float target, float speed, float dt);
  Side left_, right_;
  int32_t lastLeft_ = 0, lastRight_ = 0;
  bool first_ = true;
  float creep_ = 0, stillFor_ = 0;
  uint32_t now_ = 0, restUntil_ = 0;
  int stallCount_ = 0;
  uint32_t stallsTotal_ = 0;
};
