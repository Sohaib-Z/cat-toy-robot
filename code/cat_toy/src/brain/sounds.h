// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Makes every sound from maths, so there are no sound files to load.
#pragma once
#include <stdint.h>
#include "io.h"
#include "noise.h"

class SoundMaker {
 public:
  static constexpr int kRate = 16000;           // samples a second
  void play(Sound s);
  bool playing() const { return left_ > 0; }
  void fill(int16_t* out, int n);               // the next n samples
  float volume = 0.5f;

 private:
  Sound sound_ = Sound::None;
  int left_ = 0, at_ = 0, total_ = 0;
  float phase_ = 0, crackle_ = 0, lastNoise_ = 0;
  Dice dice_{99};
};
