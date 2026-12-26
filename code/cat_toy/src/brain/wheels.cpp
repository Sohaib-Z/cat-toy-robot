// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "wheels.h"
using namespace tune;

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

float wrapAngle(float a) {
  while (a > kPi) a -= 2 * kPi;
  while (a < -kPi) a += 2 * kPi;
  return a;
}

void Wheels::step(const Inputs& in, float dt) {
  now_ = in.ms;
  if (first_) { lastLeft_ = in.countLeft; lastRight_ = in.countRight; first_ = false; }
  const float dl = (in.countLeft - lastLeft_) * kMmPerCount;
  const float dr = (in.countRight - lastRight_) * kMmPerCount;
  lastLeft_ = in.countLeft;
  lastRight_ = in.countRight;

  // One count is a tenth of a millimetre, so smooth the speed a little.
  const float mix = clampf(dt / 0.03f, 0, 1);
  speedLeft += (dl / dt - speedLeft) * mix;
  speedRight += (dr / dt - speedRight) * mix;

  // The gyro is much better at turning angles than the wheels, which slip. But it
  // creeps a little even when nothing moves, so learn that creep whenever it's still.
  // Only when nothing can be nudging it, though: a paw turns it without turning the wheels.
  const bool still = dl == 0 && dr == 0 && left_.power == 0 && right_.power == 0;
  if (still && undisturbed && fabsf(in.gyroZ) < 0.05f && in.jolt < 0.2f) stillFor_ += dt;
  else stillFor_ = 0;
  if (stillFor_ > 1.0f) creep_ = clampf(creep_ + (in.gyroZ - creep_) * dt * 0.15f, -0.02f, 0.02f);
  const float byWheels = (dr - dl) / kTrack;
  const float turned = 0.99f * (in.gyroZ - creep_) * dt + 0.01f * byWheels;
  const float mid = pose.heading + turned / 2;
  pose.x += (dl + dr) / 2 * cosf(mid);
  pose.y += (dl + dr) / 2 * sinf(mid);
  pose.heading = wrapAngle(pose.heading + turned);

  // Pushed hard but hardly turning? Count how long that goes on.
  auto watch = [&](Side& s, float speed) {
    const bool pushing = fabsf(s.power) > 0.30f && fabsf(s.target) > 20;
    if (pushing && fabsf(speed) < 0.12f * fabsf(s.target) + 3) s.pushedMs += (uint32_t)(dt * 1000);
    else s.pushedMs = 0;
    if (s.pushedMs >= kStallMs) {
      s.pushedMs = 0;
      stallCount_++;
      stallsTotal_++;
      restUntil_ = now_ + kStallRestMs;
      stop();
    }
  };
  watch(left_, speedLeft);
  watch(right_, speedRight);
}

void Wheels::side(Side& s, float target, float speed, float dt) {
  if (target * s.target < 0) s.integral = s.ramp = 0;
  s.target = target;
  if (fabsf(target) < 1) { s.power = 0; s.integral = s.ramp = 0; return; }
  // Speed up over a fifth of a second or so. Asking for it all at once made it overshoot.
  s.ramp = fabsf(target) < fabsf(s.ramp) ? target : clampf(target, s.ramp - 2200 * dt, s.ramp + 2200 * dt);
  target = s.ramp;
  // Most of the power comes from a plain guess. The rest corrects what's left over.
  const float guess = target / 520.0f + (target > 0 ? 0.07f : -0.07f);
  const float error = target - speed;
  s.integral = clampf(s.integral + error * dt * 0.006f, -0.30f, 0.30f);
  // Never push much harder than the guess. Then a blocked wheel stops, which it can
  // feel, instead of spinning on the floor, which it can't.
  const float extra = clampf(error * 0.0012f + s.integral, -0.30f, 0.30f);
  s.power = clampf(guess + extra, -1, 1);
}

void Wheels::drive(float forward, float turn, float dt) {
  if ((int32_t)(restUntil_ - now_) > 0) { stop(); return; }   // letting a jammed wheel cool
  turn = clampf(turn, -kMaxTurn, kMaxTurn);
  float l = forward - turn * kTrack / 2;
  float r = forward + turn * kTrack / 2;
  // If one wheel would be too fast, slow both, so the path keeps its shape.
  const float top = fmaxf(fabsf(l), fabsf(r));
  if (top > kMaxSpeed) { l *= kMaxSpeed / top; r *= kMaxSpeed / top; }
  side(left_, l, speedLeft, dt);
  side(right_, r, speedRight, dt);
}

void Wheels::stop() {
  left_.power = right_.power = 0;
  left_.integral = right_.integral = 0;
  left_.target = right_.target = 0;
  left_.ramp = right_.ramp = 0;
}

void Wheels::apply(Outputs& out) const {
  out.motorLeft = left_.power;
  out.motorRight = right_.power;
}
