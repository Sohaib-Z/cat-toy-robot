// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The toy's brain: decides what to do about fifty times a second.
//
// From the most to the least important:
//   1. Reflexes: picked up, at a ledge, wheel jammed, battery empty
//   2. Looking after itself: go home when low, tired, or told to
//   3. Fun: look for the cat, sneak up, play, watch, learn
// A reflex always wins, whatever the fun part wants to do.
#pragma once
#include "cat_finder.h"
#include "homing.h"
#include "house_memory.h"
#include "io.h"
#include "learner.h"
#include "wheels.h"

enum class Mode : uint8_t { Charging, LeaveDock, Roam, Stalk, Play, GoHome, Ledge, Lifted, Jammed, NeedsHelp };
const char* nameOf(Mode m);

class Brain {
 public:
  explicit Brain(uint32_t seed = 1);
  void step(const Inputs& in, Outputs& out);

  // For the phone page, the simulator and the tests
  Mode mode() const { return mode_; }
  const char* doing() const;
  const CatFinder& finder() const { return finder_; }
  const Wheels& wheels() const { return wheels_; }
  const Homing& homing() const { return homing_; }
  const HouseMemory& memory() const { return memory_; }
  Learner& learner() { return learner_; }
  HouseMemory& memory() { return memory_; }
  Move lastMove() const { return move_; }
  float lastScore() const { return lastScore_; }
  uint32_t rounds() const { return rounds_; }
  uint32_t timesParked() const { return parked_; }
  uint32_t ledgesSeen() const { return ledges_; }
  uint32_t pawHits() const { return pawHits_; }
  bool learnedSomething() { const bool b = dirty_; dirty_ = false; return b; }   // time to save

 private:
  // A play move is a short list of these
  enum class Act : uint8_t { TurnToCat, TurnBy, Go, Arc, Wait, Wag };
  struct Todo { Act act; float amount, speed; };

  void enter(Mode m, const Inputs& in);
  bool reflexes(const Inputs& in, float& forward, float& turn);
  void charging(const Inputs& in, Outputs& out);
  void leaveDock(const Inputs& in, float& forward, float& turn);
  void roam(const Inputs& in, float& forward, float& turn);
  void stalk(const Inputs& in, float& forward, float& turn);
  void play(const Inputs& in, Outputs& out, float& forward, float& turn);
  void goHome(const Inputs& in, Outputs& out, float& forward, float& turn);
  void planMove(Outputs& out);
  float safeSpeed() const;
  bool doAct(const Inputs& in, float& forward, float& turn);
  void startInTheMiddle();
  void wander();
  void headFor(const Inputs& in, float x, float y, float speed, float& forward, float& turn);
  void avoid(const Inputs& in, float& forward, float& turn);
  bool escaping(const Inputs& in, float& forward, float& turn);
  void startEscape(const Inputs& in, bool backUpFirst);
  bool wantsHome(const Inputs& in) const;
  float moved() const { return hypotf(wheels_.pose.x - markX_, wheels_.pose.y - markY_); }
  void mark() { markX_ = wheels_.pose.x; markY_ = wheels_.pose.y; turned_ = 0; }

  Mode mode_ = Mode::Roam, before_ = Mode::Roam;
  Dice dice_;
  Wheels wheels_;
  CatFinder finder_;
  Homing homing_;
  Learner learner_;
  HouseMemory memory_;
  EscapeLearner escape_;

  uint32_t last_ = 0, since_ = 0, phaseSince_ = 0, playSince_ = 0, restUntil_ = 0;
  uint32_t uprightSince_ = 0, tiltedSince_ = 0, lastNote_ = 0, homeSince_ = 0, lastHit_ = 0, lastJam_ = 0, batteryLowSince_ = 0, lastLook_ = 0, lastRoute_ = 0;
  uint32_t rounds_ = 0, parked_ = 0, ledges_ = 0, pawHits_ = 0;
  int phase_ = 0, jams_ = 0, dullRounds_ = 0, homeMisses_ = 0;
  float markX_ = 0, markY_ = 0, turned_ = 0, lastHeading_ = 0, credit_ = 0, lastX_ = 0, lastY_ = 0;
  float targetX_ = 0, targetY_ = 0, stepX_ = 0, stepY_ = 0, tilt_ = 1, battery_ = 3.9f, slipped_ = 0;
  float viewWas_[3] = {0, 0, 0};
  bool started_ = false, knowsWhere_ = false, dirty_ = false, ledgeLeft_ = false, ledgeRear_ = false;

  uint32_t dockSeen_ = 0;
  float markTurn_ = 0, edge_ = 0, lookWay_ = 1;
  bool sawDock_ = false;

  // Getting round things
  int escapePhase_ = 0, escapeKind_ = 0, escapeWay_ = -1;
  float escapeTo_ = 0, escapeFromX_ = 0, escapeFromY_ = 0;
  uint32_t escapeSince_ = 0;

  // Playing
  Move move_;
  Todo todo_[10];
  int todos_ = 0, todoAt_ = 0;
  bool todoFresh_ = true, watching_ = false;
  uint32_t todoSince_ = 0;
  float dt_ = 0.02f, side_ = 1, wag_ = 0, wagSpeed_ = 0, catDistance_ = 0, catActivity_ = 0, activitySum_ = 0, lastScore_ = 0;
  int activityCount_ = 0, hits_ = 0;
};
