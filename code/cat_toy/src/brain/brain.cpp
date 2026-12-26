// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "brain.h"
using namespace tune;

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static bool after(uint32_t now, uint32_t then) { return (int32_t)(now - then) >= 0; }

const char* nameOf(Mode m) {
  static const char* n[] = {"charging", "leaving the dock", "exploring", "sneaking up", "playing",
                            "going home", "backing away from a ledge", "picked up", "jammed", "needs help"};
  return n[(int)m];
}

const char* Brain::doing() const {
  if (mode_ == Mode::GoHome) return nameOf(homing_.now());
  if (mode_ == Mode::Play && watching_) return "watching the cat";
  return nameOf(mode_);
}

Brain::Brain(uint32_t seed) : dice_(seed), learner_(seed * 31 + 7) {}

void Brain::enter(Mode m, const Inputs& in) {
  mode_ = m;
  since_ = phaseSince_ = in.ms;
  phase_ = 0;
  escapePhase_ = 0;
  mark();
  if (m == Mode::GoHome) { homing_.begin(in); homeSince_ = in.ms; homeMisses_ = 0; }
  if (m == Mode::Play) { playSince_ = in.ms; todos_ = 0; watching_ = false; dullRounds_ = 0; }
}

void Brain::startInTheMiddle() {                   // no idea where it is, so leave room on every side of the map
  wheels_.pose.x = lastX_ = HouseMemory::middleX(HouseMemory::kSize / 2);
  wheels_.pose.y = lastY_ = 0;
  mark();
}

bool Brain::wantsHome(const Inputs& in) const {
  return battery_ < kBatteryGoHome || in.askedToStop || in.quietHours || !after(in.ms, restUntil_);
}

// ---------------------------------------------------------------- every step

void Brain::step(const Inputs& in, Outputs& out) {
  out = Outputs();
  if (!started_) { started_ = true; last_ = in.ms - 20; battery_ = in.batteryV; if (in.coilV < kCoilOn) startInTheMiddle(); enter(in.coilV > kCoilOn ? Mode::Charging : Mode::Roam, in); }
  const float dt = clampf((in.ms - last_) / 1000.0f, 0.001f, 0.1f);
  dt_ = dt;
  last_ = in.ms;

  wheels_.undisturbed = mode_ == Mode::Charging || (mode_ != Mode::Play && mode_ != Mode::Stalk && finder_.msSinceSeen(in.ms) > 10000);
  wheels_.step(in, dt);
  finder_.step(in, wheels_.pose);
  battery_ += (in.batteryV - battery_) * clampf(dt / 4, 0, 1);      // ignore short dips under load
  const Pose& p = wheels_.pose;
  turned_ += wrapAngle(p.heading - lastHeading_);
  lastHeading_ = p.heading;

  // "Never back up further than it just came forward": keep count of that ground.
  const float along = (p.x - lastX_) * cosf(p.heading) + (p.y - lastY_) * sinf(p.heading);
  lastX_ = p.x; lastY_ = p.y;
  credit_ = clampf(credit_ + along, 0, 500);

  if (in.ms - lastNote_ > 1000) {                                    // once a second
    lastNote_ = in.ms;
    if (finder_.cat().seen && knowsWhere_) memory_.sawCat(finder_.cat().x, finder_.cat().y);
  }

  if (mode_ != Mode::Charging && mode_ != Mode::Lifted && in.ms - lastLook_ > 100) {
    lastLook_ = in.ms;
    memory_.look(in, p);
  }

  float forward = 0, turn = 0;
  if (!reflexes(in, forward, turn)) {
    switch (mode_) {
      case Mode::Charging: charging(in, out); break;
      case Mode::LeaveDock: leaveDock(in, forward, turn); break;
      case Mode::Roam: roam(in, forward, turn); break;
      case Mode::Stalk: stalk(in, forward, turn); break;
      case Mode::Play: play(in, out, forward, turn); break;
      case Mode::GoHome: goHome(in, out, forward, turn); break;
      default: break;
    }
  }
  if (mode_ == Mode::Jammed && phase_ == 0) { out.sound = Sound::Oops; phase_ = 1; }

  // The last word belongs to the drop sensors, whatever was decided above.
  bool lost[kDrops];
  for (int i = 0; i < kDrops; i++) lost[i] = in.drop[i] > kDropLimit || in.dropAgeMs[i] > kSensorTimeoutMs;
  if (forward > 0 && (lost[kDropFrontLeft] || lost[kDropFrontRight] || lost[kDropFrontMiddle])) forward = 0;
  if (forward < 0 && (lost[kDropRearLeft] || lost[kDropRearRight])) forward = 0;
  const bool still = mode_ == Mode::Lifted || mode_ == Mode::Jammed || mode_ == Mode::NeedsHelp || mode_ == Mode::Charging;
  if (still || (forward == 0 && turn == 0)) wheels_.stop();
  else wheels_.drive(forward, turn, dt);
  wheels_.apply(out);
}

// ---------------------------------------------------------------- reflexes

bool Brain::reflexes(const Inputs& in, float& forward, float& turn) {
  // Picked up or flipped: everything off until it has sat flat for a moment.
  tilt_ += (in.accel[2] - tilt_) * 0.25f;
  bool lost[kDrops], all = true;
  for (int i = 0; i < kDrops; i++) { lost[i] = in.drop[i] > kDropLimit || in.dropAgeMs[i] > kSensorTimeoutMs; all = all && lost[i]; }
  const bool tipped = tilt_ < cosf(kLiftTilt) || all;
  if (!tipped) tiltedSince_ = in.ms;
  if (in.ms - tiltedSince_ > 150 && mode_ != Mode::Lifted) enter(Mode::Lifted, in);
  if (mode_ == Mode::Lifted) {
    if (tipped) uprightSince_ = in.ms;
    if (in.ms - uprightSince_ > 1500) {
      knowsWhere_ = false;                       // it could be anywhere now
      memory_.setAside();
      startInTheMiddle();
      jams_ = 0;
      enter(in.coilV > kCoilOn ? Mode::Charging : wantsHome(in) ? Mode::GoHome : Mode::Roam, in);
    }
    return true;
  }
  if (mode_ == Mode::Charging) return false;

  // Battery nearly flat: stop, so the battery isn't harmed.
  if (battery_ > kBatteryEmpty) batteryLowSince_ = in.ms;
  if (in.ms - batteryLowSince_ > 3000 && mode_ != Mode::NeedsHelp) enter(Mode::NeedsHelp, in);
  if (mode_ == Mode::NeedsHelp) {
    if (in.coilV > kCoilOn) enter(Mode::Charging, in);
    return true;
  }

  // At a ledge: stop, go back the way it came, turn away.
  const bool front = lost[kDropFrontLeft] || lost[kDropFrontRight] || lost[kDropFrontMiddle];
  const bool rear = lost[kDropRearLeft] || lost[kDropRearRight];
  if ((front || (rear && wheels_.forwardSpeed() < 20)) && mode_ != Mode::Ledge) {
    before_ = mode_ == Mode::GoHome || mode_ == Mode::Jammed ? Mode::GoHome : Mode::Roam;
    ledgeRear_ = !front;
    ledgeLeft_ = front ? lost[kDropFrontLeft] : lost[kDropRearLeft];
    ledges_++;
    const Pose& p = wheels_.pose;                // remember every spot where the floor was missing
    for (int i = 0; i < kDrops; i++) if (lost[i]) memory_.ledge(p.x + kDropX[i] * cosf(p.heading) - kDropY[i] * sinf(p.heading), p.y + kDropX[i] * sinf(p.heading) + kDropY[i] * cosf(p.heading));
    enter(Mode::Ledge, in);
  }
  if (mode_ == Mode::Ledge) {
    const uint32_t t = in.ms - phaseSince_;
    if (phase_ == 0) {                           // stop dead
      if (t > 200) { phase_ = 1; phaseSince_ = in.ms; mark(); }
    } else if (phase_ == 1) {                    // away from the edge
      forward = ledgeRear_ ? 90 : -110;
      const bool clear = moved() > (ledgeRear_ ? 90 : 140);
      const bool stuck = t > 700 && moved() < 12;
      if (!clear && (stuck || t > 2500 || (ledgeRear_ ? front : rear))) {
        // Something's behind it, maybe the cat. Turning here could swing a wheel over the
        // edge, so it waits on the spot and tries again.
        if (front || rear || moved() < 60) { forward = 0; phase_ = 3; phaseSince_ = in.ms; return true; }
      }
      if (clear || t > 2500) { phase_ = 2; phaseSince_ = in.ms; mark(); }
    } else if (phase_ == 3) {
      if (t > 1500) { ledgeRear_ = !front && rear; phase_ = 1; phaseSince_ = in.ms; mark(); }
    } else {                                     // and face somewhere safer
      if (front || rear) {                       // another edge comes into view: get away from that one first
        ledgeRear_ = !front;
        ledgeLeft_ = front ? lost[kDropFrontLeft] : lost[kDropRearLeft];
        phase_ = 1; phaseSince_ = in.ms; mark();
        return true;
      }
      turn = ledgeLeft_ ? -1.8f : 1.8f;
      if (fabsf(turned_) > deg(ledgeRear_ ? 20 : 130) || t > 3500) {
        const bool home = before_ == Mode::GoHome;
        enter(before_, in);
        if (home) phase_ = 0;
      }
    }
    return true;
  }

  // Wheels turning but the view never changes: the tyres are slipping against something.
  float change = 0, closest = 9999;
  for (int i = 0; i < 3; i++) { change = fmaxf(change, fabsf(in.front[i] - viewWas_[i])); closest = fminf(closest, in.front[i]); }
  const float drove = fabsf(wheels_.forwardSpeed()) * dt_;
  if (change > 30 || closest > 700 || (drove < 0.5f && fabsf(in.gyroZ) < 0.2f)) { if (change > 30) { for (int i = 0; i < 3; i++) viewWas_[i] = in.front[i]; slipped_ = 0; } }
  else slipped_ += drove * (in.front[kFrontMiddle] < 1200 ? 1.0f : 0.3f);   // following a wall looks a bit like this too
  const bool slipping = slipped_ > 260;
  if (slipping) slipped_ = 0;

  // A jammed wheel. Homing expects that at the dock, so it deals with its own.
  if (mode_ == Mode::Jammed) {
    if (in.ms - since_ > 45000) { jams_ = 0; wheels_.clearStall(); enter(Mode::GoHome, in); }
    return true;
  }
  if ((wheels_.stalled() || slipping) && mode_ != Mode::LeaveDock && !(mode_ == Mode::GoHome && homing_.ignoreObstacles())) {
    wheels_.clearStall();
    if (in.ms - lastJam_ > 60000) jams_ = 0;
    lastJam_ = in.ms;
    memory_.bumped(wheels_.pose.x + 110 * cosf(wheels_.pose.heading), wheels_.pose.y + 110 * sinf(wheels_.pose.heading));
    if (++jams_ >= 6) { enter(Mode::Jammed, in); return true; }
    if (mode_ == Mode::Play) { todoAt_ = todos_; }
    startEscape(in, true);
  }
  return false;
}

// ---------------------------------------------------------------- charging and leaving

void Brain::charging(const Inputs& in, Outputs& out) {
  if (in.coilV < kCoilOn - 0.4f && in.ms - since_ > 3000) {            // slipped off the pad
    enter(Mode::GoHome, in);
    return;
  }
  const bool full = battery_ >= kBatteryFull;
  if (full && !wantsHome(in) && in.ms - since_ > 20000) {
    out.sound = Sound::Hello;
    wheels_.pose = {0, 0, kPi};                  // parked means we know exactly where it is
    lastX_ = lastY_ = 0; lastHeading_ = kPi;
    knowsWhere_ = true;
    memory_.bringBack();
    memory_.newTrip();
    enter(Mode::LeaveDock, in);
  }
}

void Brain::leaveDock(const Inputs& in, float& forward, float& turn) {
  if (phase_ == 0) {                             // straight back out
    forward = -110;
    credit_ = 500;
    if (moved() > 380 || in.ms - phaseSince_ > 6000) { phase_ = 1; phaseSince_ = dockSeen_ = in.ms; mark(); markTurn_ = 0; sawDock_ = false; }
  } else if (phase_ < 3) {
    // The cradle is round, so it may have parked a little crooked. Look left until the
    // middle finder loses the dock, then right until it loses it again. The dock is
    // exactly half way between, and that sets its sense of direction for the whole trip.
    const float a = turned_ - markTurn_;
    if (in.beacon[1]) { dockSeen_ = in.ms; sawDock_ = true; }
    const bool gone = sawDock_ && in.ms - dockSeen_ > 200;
    turn = phase_ == 1 ? 1.0f : -1.0f;
    if (gone || fabsf(a) > (phase_ == 1 ? 1.6f : 3.2f)) {
      if (phase_ == 1) edge_ = gone ? turned_ : 99;
      else if (gone && edge_ < 99) {
        Pose& p = wheels_.pose;
        const float fix = wrapAngle(kPi + turned_ - (edge_ + turned_) / 2 - p.heading);
        p = {p.x * cosf(fix) - p.y * sinf(fix), p.x * sinf(fix) + p.y * cosf(fix), wrapAngle(p.heading + fix)};
        lastX_ = p.x; lastY_ = p.y; lastHeading_ = p.heading;
      }
      phase_++;
      markTurn_ = turned_;
      sawDock_ = false;
      phaseSince_ = in.ms;
    }
  } else {                                       // turn round to face the room
    const float off = wrapAngle(0 - wheels_.pose.heading);
    turn = clampf(off * 3, -1.8f, 1.8f);
    if (fabsf(off) < 0.3f || in.ms - phaseSince_ > 5000) enter(Mode::Roam, in);
  }
}

// ---------------------------------------------------------------- getting around

// Slows down and steers away from whatever the front sensors see.
void Brain::avoid(const Inputs& in, float& forward, float& turn) {
  if (forward <= 0) return;
  const float l = in.front[kFrontLeft], m = in.front[kFrontMiddle], r = in.front[kFrontRight];
  if (m < 130 || (l < 75 && r < 75) || fminf(l, r) < 45) { startEscape(in, fminf(m, fminf(l, r)) < 70); forward = 0; return; }
  const float near = fminf(m, fminf(l, r) * 1.5f);
  forward *= clampf((near - 90) / 380, 0.22f, 1);
  if (l < 330) turn -= (330 - l) / 330 * 1.7f;
  if (r < 330) turn += (330 - r) / 330 * 1.7f;
  if (m < 330) turn += (l > r ? 1 : -1) * (330 - m) / 330 * 1.6f;
}

void Brain::startEscape(const Inputs& in, bool backUpFirst) {
  if (escapeWay_ >= 0) escape_.learn(escapeKind_, escapeWay_, hypotf(wheels_.pose.x - escapeFromX_, wheels_.pose.y - escapeFromY_));
  escapeKind_ = EscapeLearner::kind(in.front);
  escapeWay_ = escape_.choose(escapeKind_, dice_);
  escapeTo_ = EscapeLearner::angle(escapeWay_) * dice_.range(0.8f, 1.2f);
  escapePhase_ = backUpFirst ? 1 : 2;
  escapeSince_ = in.ms;
  escapeFromX_ = wheels_.pose.x; escapeFromY_ = wheels_.pose.y;
  mark();
}

// True while it is still getting out of a tight spot.
bool Brain::escaping(const Inputs& in, float& forward, float& turn) {
  if (escapePhase_ == 0) return false;
  forward = turn = 0;
  if (escapePhase_ == 1) {
    forward = -100;
    if (moved() > 70 || credit_ < 5 || in.ms - escapeSince_ > 1500) { escapePhase_ = 2; escapeSince_ = in.ms; mark(); }
  } else {
    turn = escapeTo_ > 0 ? 2.2f : -2.2f;
    if (fabsf(turned_) > fabsf(escapeTo_) || in.ms - escapeSince_ > 2500) {
      escapePhase_ = 0;
      escapeFromX_ = wheels_.pose.x; escapeFromY_ = wheels_.pose.y;
      return false;
    }
  }
  return true;
}

// Heads somewhere by the map, a few squares at a time, steering round surprises.
void Brain::headFor(const Inputs& in, float x, float y, float speed, float& forward, float& turn) {
  const Pose& p = wheels_.pose;
  if (in.ms - lastRoute_ > 700) {
    lastRoute_ = in.ms;
    if (!memory_.wayTo(p, x, y, stepX_, stepY_)) {
      memory_.doubt();                           // no way through? Then the map must be wrong somewhere
      stepX_ = x; stepY_ = y;
    }
  }
  x = stepX_; y = stepY_;
  if (memory_.nearLedge(p.x, p.y)) speed *= 0.5f;   // tiptoe near the stairs
  const float off = wrapAngle(atan2f(y - p.y, x - p.x) - p.heading);
  turn = clampf(off * 1.6f, -1.8f, 1.8f);
  forward = speed * clampf(1.25f - fabsf(off), 0.0f, 1);
  avoid(in, forward, turn);
}

void Brain::wander() {                            // no better idea: off in a random direction
  const float a = dice_.range(-kPi, kPi);
  targetX_ = wheels_.pose.x + 1500 * cosf(a);
  targetY_ = wheels_.pose.y + 1500 * sinf(a);
}

void Brain::roam(const Inputs& in, float& forward, float& turn) {
  if (wantsHome(in)) { enter(Mode::GoHome, in); return; }
  const CatSighting& cat = finder_.cat();
  if (cat.seen && cat.distance < 3000) { enter(Mode::Stalk, in); return; }
  if (escaping(in, forward, turn)) return;

  const uint32_t t = in.ms - phaseSince_;
  if (phase_ == 0) {                             // look all the way round, left and right in turn
    turn = 1.25f * lookWay_;
    if (fabsf(turned_) > 2 * kPi || t > 7000) {
      if (!memory_.pickTarget(wheels_.pose, dice_, targetX_, targetY_)) wander();
      phase_ = 1; phaseSince_ = in.ms; lastRoute_ = 0;
    }
  } else {                                       // go somewhere new
    headFor(in, targetX_, targetY_, kRoamSpeed, forward, turn);
    const bool there = hypotf(wheels_.pose.x - targetX_, wheels_.pose.y - targetY_) < 250;
    if (there || t > 20000) {
      if (!there) memory_.bumped(targetX_, targetY_);
      memory_.visited(targetX_, targetY_);
      phase_ = 0; phaseSince_ = in.ms; mark();
      lookWay_ = -lookWay_;                      // a gyro reads a hair high or low. This way that cancels out
    }
  }
}

// ---------------------------------------------------------------- the cat

void Brain::stalk(const Inputs& in, float& forward, float& turn) {
  if (wantsHome(in)) { enter(Mode::GoHome, in); return; }
  if (escaping(in, forward, turn)) return;
  const CatSighting& cat = finder_.cat();
  const uint32_t gone = finder_.msSinceSeen(in.ms);
  if (gone > 5000 || in.ms - since_ > 25000) { enter(Mode::Roam, in); return; }
  if (cat.seen && cat.distance < 700) { enter(Mode::Play, in); return; }
  const Pose& p = wheels_.pose;
  const float off = wrapAngle(atan2f(cat.y - p.y, cat.x - p.x) - p.heading);
  turn = clampf(off * 1.8f, -1.6f, 1.6f);
  forward = 140 * clampf(1.1f - fabsf(off), 0, 1);
  avoid(in, forward, turn);
}

void Brain::planMove(Outputs& out) {
  const CatSighting& cat = finder_.cat();
  catDistance_ = cat.distance;
  catActivity_ = cat.activity;
  move_ = learner_.choose(catActivity_, catDistance_);
  side_ = dice_.chance(0.5f) ? 1.0f : -1.0f;
  static const float kPace[] = {130, 240, 380};
  const float v = kPace[(int)move_.pace], w = v / 90;        // turning feels as quick as driving
  todos_ = todoAt_ = 0;
  todoFresh_ = true;
  auto add = [&](Act a, float amount, float speed) { if (todos_ < 10) todo_[todos_++] = {a, amount, speed}; };
  switch (move_.motion) {
    case Motion::Scurry:
      add(Act::TurnToCat, side_ * deg(95), w); add(Act::Go, 420, v); add(Act::Wait, 0.5f, 0); break;
    case Motion::Zigzag:
      add(Act::TurnToCat, side_ * deg(60), w);
      for (int i = 0; i < 3; i++) { add(Act::Go, 170, v); add(Act::TurnBy, (i & 1 ? 1 : -1) * side_ * deg(85), w); }
      break;
    case Motion::Creep:
      add(Act::TurnToCat, 0, w); add(Act::Go, 160, v * 0.4f); add(Act::Wait, 0.7f, 0); add(Act::Go, 90, v * 0.4f); add(Act::Wait, 0.7f, 0); break;
    case Motion::Peek:
      add(Act::TurnToCat, 0, w); add(Act::Go, 150, v); add(Act::Wait, 0.3f, 0); add(Act::Go, -140, v); add(Act::Wait, 0.4f, 0); add(Act::Go, 110, v); add(Act::Go, -100, v); break;
    case Motion::Spin:
      add(Act::TurnBy, side_ * 2 * kPi, w * 1.3f); add(Act::Wait, 0.3f, 0); add(Act::TurnBy, -side_ * kPi, w * 1.3f); break;
    case Motion::Circle:
      add(Act::TurnToCat, side_ * deg(80), w); add(Act::Arc, 700, v); break;
    case Motion::TailTease:
      add(Act::TurnToCat, kPi, w); add(Act::Wag, 2.2f, 1.2f + (int)move_.pace * 1.4f); break;
  }
  static const Sound kSounds[] = {Sound::None, Sound::Chirp, Sound::Crinkle, Sound::Squeak};
  out.sound = kSounds[(int)move_.noise];
  hits_ = activityCount_ = 0;
  activitySum_ = 0;
  watching_ = false;
}

// Full speed only over floor it has already rolled across. Its front sensors can see a
// wall, but not a hole, and at top speed it slides a few centimetres before it stops.
float Brain::safeSpeed() const {
  const Pose& p = wheels_.pose;
  for (float ahead = 110; ahead < 360; ahead += 80)
    if (!memory_.driven(p.x + ahead * cosf(p.heading), p.y + ahead * sinf(p.heading))) return 240;
  return kMaxSpeed;
}

// Carries out one item of the move. Returns true when that item is finished.
bool Brain::doAct(const Inputs& in, float& forward, float& turn) {
  Todo& d = todo_[todoAt_];
  if (todoFresh_) {
    todoFresh_ = false;
    todoSince_ = in.ms;
    if (d.act == Act::TurnToCat) {                // turn "to the cat, plus this angle"
      const CatSighting& cat = finder_.cat();
      const float to = atan2f(cat.y - wheels_.pose.y, cat.x - wheels_.pose.x) + d.amount;
      d = {Act::TurnBy, wrapAngle(to - wheels_.pose.heading), d.speed};
    }
    mark();
  }
  const float t = (in.ms - todoSince_) / 1000.0f;
  if (memory_.nearLedge(wheels_.pose.x, wheels_.pose.y)) {       // no games beside the stairs
    if (d.act == Act::Go && d.amount < 0) return true;
    d.speed = fminf(d.speed, d.act == Act::Go || d.act == Act::Arc ? 110.0f : 2.0f);
  }
  const float front = fminf(in.front[kFrontMiddle], fminf(in.front[kFrontLeft], in.front[kFrontRight]) * 1.4f);
  switch (d.act) {
    case Act::TurnBy: {
      const float left = fabsf(d.amount) - fabsf(turned_);
      if (left < 0.06f || t > 4) return true;
      turn = (d.amount > 0 ? 1 : -1) * clampf(left * 4, 0.7f, clampf(d.speed, 0.7f, kMaxTurn));
      return false;
    }
    case Act::Go:
      if (moved() >= fabsf(d.amount) || t > 3.5f) return true;
      if (d.amount > 0) {
        if (front < 110 + d.speed * 0.35f) return true;          // don't run into anything
        forward = fmaxf(40, fminf(d.speed, safeSpeed()));
      } else {
        if (credit_ < 5) return true;                           // only over ground it knows
        forward = -fminf(d.speed, 170);                         // it can't see far behind itself
      }
      return false;
    case Act::Arc:
      if (moved() > 650 || t > 4.5f || front < 110 + d.speed * 0.35f) return true;
      forward = fminf(d.speed, safeSpeed());
      turn = -side_ * forward / 420;
      return false;
    case Act::Wait: return t > d.amount;
    case Act::Wag: wagSpeed_ = d.speed; return t > d.amount;
    default: return true;
  }
}

void Brain::play(const Inputs& in, Outputs& out, float& forward, float& turn) {
  if (in.ms - playSince_ > kMaxPlayMs) restUntil_ = in.ms + kRestMs;     // enough for now
  if (wantsHome(in)) { enter(Mode::GoHome, in); return; }
  if (escaping(in, forward, turn)) return;
  const CatSighting& cat = finder_.cat();
  if (finder_.msSinceSeen(in.ms) > 9000) { enter(Mode::Roam, in); return; }
  if (todos_ == 0) { planMove(out); return; }

  // A sharp knock that isn't a wall in front means a paw.
  if (in.jolt > 0.45f && in.front[kFrontMiddle] > 40 && in.ms - lastHit_ > 180) { lastHit_ = in.ms; hits_++; pawHits_++; }

  if (!watching_) {
    if (todoAt_ < todos_) {
      if (doAct(in, forward, turn)) { todoAt_++; todoFresh_ = true; }
      if (todo_[todoAt_ < todos_ ? todoAt_ : todos_ - 1].act != Act::Wag) wagSpeed_ = 1.0f + (int)move_.pace * 0.6f;
      wag_ += wagSpeed_ * dt_;
      out.tailOn = true;
      out.tailDeg = 90 + 38 * sinf(wag_ * 2 * kPi);
    } else { watching_ = true; phaseSince_ = in.ms; }
    return;
  }

  // Sit still, face the cat, and see what it does.
  const uint32_t t = in.ms - phaseSince_;
  const float off = wrapAngle(atan2f(cat.y - wheels_.pose.y, cat.x - wheels_.pose.x) - wheels_.pose.heading);
  if (t < 1500 && fabsf(off) > 0.25f) turn = clampf(off * 3, -2.4f, 2.4f);
  else if (cat.seen) { activitySum_ += cat.activity; activityCount_++; }
  if (t < 3200) return;

  const float busy = activityCount_ ? activitySum_ / activityCount_ : 0;
  const float closer = clampf((catDistance_ - cat.distance) / 600, 0, 1);
  const float paw = 1 - powf(0.45f, (float)hits_);
  const float score = 1 - (1 - paw) * (1 - 0.6f * busy) * (1 - 0.4f * closer);
  learner_.learn(move_, catActivity_, catDistance_, score);
  lastScore_ = score;
  dirty_ = true;
  rounds_++;
  dullRounds_ = score < 0.15f ? dullRounds_ + 1 : 0;
  todos_ = 0;
  if (dullRounds_ >= 5) {                         // asleep, or not a cat at all. Leave it alone for a bit
    finder_.ignore(cat.x, cat.y, in.ms + 5UL * 60 * 1000);
    out.sound = Sound::Sleepy;
    enter(Mode::Roam, in);
  } else if (cat.distance > 1100) {
    enter(Mode::Stalk, in);                      // it moved away: follow, slowly
  }
}

// ---------------------------------------------------------------- home

void Brain::goHome(const Inputs& in, Outputs& out, float& forward, float& turn) {
  if (!homing_.ignoreObstacles() && escaping(in, forward, turn)) return;
  const Pose& here = wheels_.pose;
  homing_.hint(knowsWhere_, wrapAngle(atan2f(-here.y, -here.x) - here.heading), hypotf(here.x, here.y));
  if (homing_.step(in, wheels_, forward, turn)) {
    out.sound = Sound::Sleepy;
    parked_++;
    jams_ = 0;
    enter(Mode::Charging, in);
    return;
  }
  if (homing_.wantsToTravel()) {
    if (phase_ == 0) {                           // pick where to drive before looking again
      phase_ = 1; phaseSince_ = in.ms; lastRoute_ = 0;
      const bool near = hypotf(wheels_.pose.x - 700, wheels_.pose.y) < 400;
      if (knowsWhere_ && !near) { targetX_ = 700; targetY_ = 0; }
      else if (dice_.chance(0.15f) || !memory_.pickTarget(wheels_.pose, dice_, targetX_, targetY_)) wander();
    }
    headFor(in, targetX_, targetY_, kRoamSpeed, forward, turn);
    const bool there = hypotf(wheels_.pose.x - targetX_, wheels_.pose.y - targetY_) < 200;
    if (there || in.ms - phaseSince_ > (knowsWhere_ ? 30000u : 12000u)) {
      memory_.visited(targetX_, targetY_);
      // It got to where the dock's lights should be, twice, and saw nothing. So it isn't
      // where it thinks it is. Start a fresh map and search the house for the lights.
      if (knowsWhere_ && ++homeMisses_ >= 2) { knowsWhere_ = false; memory_.setAside(); startInTheMiddle(); }
      phase_ = 0;
      homing_.doneTravelling(in);
    }
  } else {
    phase_ = 0;
    if (homing_.now() == Homing::Step::Approach || homing_.now() == Homing::Step::Cross) {
      // Steer round things in the way, but don't shy away from the dock itself.
      if (in.front[kFrontMiddle] > 420) avoid(in, forward, turn);
    }
  }
  if (in.ms - homeSince_ > kMaxLostMs) enter(Mode::NeedsHelp, in);
}
