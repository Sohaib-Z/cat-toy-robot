// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// A tiny random number generator. Same seed, same numbers, so a test that fails
// once fails every time and can be fixed.
#pragma once
#include <stdint.h>

class Dice {
 public:
  explicit Dice(uint32_t seed = 1) : s_(seed ? seed : 1) {}
  uint32_t next() { s_ ^= s_ << 13; s_ ^= s_ >> 17; s_ ^= s_ << 5; return s_; }
  float unit() { return (next() >> 8) * (1.0f / 16777216.0f); }          // 0 to 1
  float range(float lo, float hi) { return lo + (hi - lo) * unit(); }
  int pick(int n) { return (int)(next() % (uint32_t)n); }
  bool chance(float p) { return unit() < p; }

 private:
  uint32_t s_;
};
