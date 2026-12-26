// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "homing.h"
using namespace tune;

const char* nameOf(Homing::Step s) {
  static const char* n[] = {"looking for the dock", "heading for the dock", "lining up", "crossing to the centre line",
                            "driving in", "nudging", "trying again", "parked"};
  return n[(int)s];
}

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

void Homing::go(Step s, const Inputs& in) { step_ = s; since_ = in.ms; turned_ = 0; phase_ = 0; }

void Homing::begin(const Inputs& in) {
  nudges_ = retries_ = odd_ = blocks_ = 0;
  grace_ = 0;
  lastSeen_ = lastCentre_ = 0;
  seen_ = false;
  for (Echo& e : echoes_) e.until = 0;
  go(Step::Search, in);
}

bool Homing::mustBeEcho(float bearing, const Pose& p, uint32_t now) const {
  if (known_ && hintDistance_ > 1300 && fabsf(wrapAngle(bearing - hintBearing_)) > deg(75)) return true;
  if (known_ && hintDistance_ < 700) return false;
  for (const Echo& e : echoes_) {
    if (!e.until || (int32_t)(now - e.until) > 0) continue;
    const float dx = e.x - p.x, dy = e.y - p.y;
    if (hypotf(dx, dy) < 1300 && fabsf(wrapAngle(atan2f(dy, dx) - p.heading - bearing)) < deg(60)) return true;
  }
  return false;
}

void Homing::rememberEcho(const Pose& p, uint32_t now) {
  echoes_[nextEcho_] = {p.x + 150 * cosf(p.heading), p.y + 150 * sinf(p.heading), now + 120000};
  nextEcho_ = (nextEcho_ + 1) % 4;
}

void Homing::look(const Inputs& in, const Pose& p) {
  // The finders point 30 degrees left, straight ahead and 30 degrees right.
  static const float kFacing[3] = {deg(30.5f), 0, deg(-30.5f)};
  float sum = 0;
  int n = 0;
  uint8_t all = 0;
  for (int i = 0; i < 3; i++) if (in.beacon[i]) { sum += kFacing[i]; n++; all |= in.beacon[i]; }
  if (in.ms - lastRead_ < 60) return;                 // the finders update about 16 times a second
  lastRead_ = in.ms;
  if (n && mustBeEcho(sum / n, p, in.ms)) n = 0;
  streak_ = n > 0 ? streak_ + 1 : 0;
  seen_ = streak_ >= 3 || (n > 0 && in.ms - lastSeen_ < 500);   // once could be a reflection
  if (!seen_) return;
  float b = sum / n;
  if (n == 1 && !in.beacon[1]) b *= 1.45f;            // only a side finder: it's further round
  bearing_ += (b - bearing_) * (in.ms - lastSeen_ > 400 ? 1.0f : 0.25f);
  lastSeen_ = in.ms;
  centre_ = all & kSeesCentre;
  left_ = all & kSeesLeft;
  right_ = all & kSeesRight;
  if (centre_ || (left_ && right_)) lastCentre_ = in.ms;
}

bool Homing::step(const Inputs& in, Wheels& wheels, float& forward, float& turn) {
  forward = turn = 0;
  if (in.coilV > kCoilOn) { step_ = Step::Parked; wheels.stop(); return true; }

  const Pose& p = wheels.pose;
  look(in, p);
  turned_ += wrapAngle(p.heading - lastHeading_);
  lastHeading_ = p.heading;
  const uint32_t t = in.ms - since_;
  const bool lost = in.ms - lastSeen_ > 1200;
  const bool onLine = in.ms - lastCentre_ < 250;
  const float ahead = in.front[kFrontMiddle];

  switch (step_) {
    case Step::Search:                                 // spin on the spot and look
      if (seen_) { go(Step::Approach, in); break; }
      turn = 1.1f * way_;
      if (fabsf(turned_) > 2 * kPi + 0.3f || t > 9000) { way_ = -way_; grace_ = 0; go(Step::Travel, in); }
      break;

    case Step::Travel:                                 // the brain drives. It just watches
      if (seen_ && t > grace_) go(Step::Approach, in);
      break;

    case Step::Approach:
      if (lost) { go(Step::Search, in); break; }
      if (!onLine) { aim_ = left_ && !right_ ? 1.0f : -1.0f; go(Step::Cross, in); break; }
      turn = clampf(bearing_ * 2.2f, -1.2f, 1.2f);
      forward = (ahead < 500 ? kDockSpeed : 150) * clampf(1.2f - fabsf(bearing_), 0.15f, 1);
      if (ahead < 260 && fabsf(bearing_) < 0.35f) go(Step::DriveIn, in);
      break;

    case Step::Cross: {                                // off to one side: cut across to the line
      if (onLine) { go(Step::Approach, in); break; }
      if (lost) { go(Step::Search, in); break; }
      const float nearest = fminf(ahead, fminf(in.front[0], in.front[2]));
      if (nearest < 170 || t > 12000) {                // furniture in the way: go round it by the map
        if (++blocks_ % 3) { grace_ = 6000; go(Step::Travel, in); } else go(Step::BackOff, in);
        break;
      }
      // Seen from the left side, keep the dock on the toy's left, so it moves right.
      const float want = aim_ * deg(48);
      turn = clampf((bearing_ - want) * 2.0f, -1.2f, 1.2f);
      forward = 140 * clampf(1.2f - fabsf(bearing_ - want), 0.2f, 1);
      break;
    }

    case Step::DriveIn:                                // slowly, into the cradle
      turn = seen_ ? clampf(bearing_ * 0.8f, -0.35f, 0.35f) : 0;
      forward = kDockSpeed;
      // Inside the dock's guide rails there is something close on both sides. If there
      // isn't, that's not the dock in front. It's probably the cat.
      if (ahead < 150 && (in.front[kFrontLeft] > 350 || in.front[kFrontRight] > 350)) { if (++odd_ > 8) { rememberEcho(p, in.ms); go(Step::BackOff, in); break; } }
      else odd_ = 0;
      if (wheels.stalled() || t > 7000) {
        wheels.clearStall();
        startX_ = p.x; startY_ = p.y;
        if (++nudges_ > 3) { nudges_ = 0; rememberEcho(p, in.ms); go(Step::BackOff, in); }
        else go(Step::Nudge, in);
      }
      break;

    case Step::Nudge:                                  // nearly there: back a little, wiggle, go again
      if (phase_ == 0) {
        forward = -60;
        if (hypotf(p.x - startX_, p.y - startY_) > 25 || t > 1200) phase_ = 1;
      } else {
        turn = (nudges_ & 1) ? 0.6f : -0.6f;
        if (t > 1500) go(Step::DriveIn, in);
      }
      break;

    case Step::BackOff:                                // start the approach again from further out
      if (phase_ == 0) { startX_ = p.x; startY_ = p.y; retries_++; phase_ = 1; }
      if (phase_ == 1) {
        forward = -90;
        if (hypotf(p.x - startX_, p.y - startY_) > 130 || t > 2500) { phase_ = 2; turned_ = 0; }
      } else if (phase_ == 2) {                        // turn round
        turn = 1.8f;
        if (fabsf(turned_) > kPi * 0.95f || t > 8000) { phase_ = 3; startX_ = p.x; startY_ = p.y; }
      } else {                                         // and drive away
        forward = 160;
        if (hypotf(p.x - startX_, p.y - startY_) > 550 || ahead < 250 || t > 14000) go(Step::Search, in);
      }
      break;

    case Step::Parked:                                 // lost the charge: someone moved it
      nudges_ = 0;
      go(ahead < 260 ? Step::DriveIn : Step::Search, in);
      break;
  }
  return false;
}
