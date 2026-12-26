// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The part that learns what YOUR cat likes.
//
// A play move is a mix of how it moves, how fast, and what it sounds like. That
// makes 84 combinations, far too many to try one by one with a lazy cat. So a
// small neural network learns the pattern instead: if the cat loves two different
// fast moves, it guesses that a third fast move is worth a try too.
//
// There are three copies of the network, each trained on a slightly different mix
// of memories. Before each move the toy listens to one of them at random. While
// the copies disagree it tries lots of things. Once they agree, it sticks to what
// works. Everything runs on the toy, and nothing is sent anywhere.
#pragma once
#include <stddef.h>
#include "noise.h"

enum class Motion : uint8_t { Scurry, Zigzag, Creep, Peek, Spin, Circle, TailTease };
enum class Pace : uint8_t { Slow, Medium, Fast };
enum class Noise : uint8_t { Quiet, Chirp, Crinkle, Squeak };
constexpr int kMotions = 7, kPaces = 3, kNoises = 4;
constexpr int kMoves = kMotions * kPaces * kNoises;

struct Move {
  Motion motion = Motion::Scurry;
  Pace pace = Pace::Medium;
  Noise noise = Noise::Quiet;
  int index() const { return ((int)motion * kPaces + (int)pace) * kNoises + (int)noise; }
  static Move fromIndex(int i) { return {(Motion)(i / (kPaces * kNoises)), (Pace)(i / kNoises % kPaces), (Noise)(i % kNoises)}; }
};
const char* nameOf(Motion m);
const char* nameOf(Pace p);
const char* nameOf(Noise n);

class Learner {
 public:
  explicit Learner(uint32_t seed = 7);
  Move choose(float catActivity, float catDistance);
  void learn(const Move& m, float catActivity, float catDistance, float score);  // score 0 to 1
  float predict(const Move& m, float catActivity = 0.2f, float catDistance = 600) const;
  uint32_t tries() const { return tries_; }
  bool onlyGuess = false;               // for tests: never use what it learned

  // Saving to flash, so it still knows your cat after a restart.
  struct Saved;
  static size_t savedSize();
  void save(void* to) const;
  bool load(const void* from);          // false (and unchanged) if the data is damaged

 private:
  static constexpr int kIn = 17, kHidden = 10, kNets = 3, kMemory = 96;
  struct Net { float a[kHidden][kIn + 1]; float b[kHidden + 1]; };
  void features(const Move& m, float activity, float distance, float* f) const;
  static float run(const Net& n, const float* f, float* hidden = nullptr);
  static void teach(Net& n, const float* f, float score, float rate);

  Net nets_[kNets];
  struct Memory { float f[kIn]; float score; uint8_t weight[kNets]; } memory_[kMemory];
  int memories_ = 0, nextMemory_ = 0;
  uint32_t tries_ = 0;
  uint8_t recent_[6];
  Dice dice_;
};
