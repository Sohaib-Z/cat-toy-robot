// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "sounds.h"

static float seconds(Sound s) {
  switch (s) {
    case Sound::Chirp: return 0.55f;
    case Sound::Crinkle: return 0.90f;
    case Sound::Squeak: return 0.40f;
    case Sound::Hello: return 0.45f;
    case Sound::Sleepy: return 0.70f;
    case Sound::Oops: return 0.35f;
    default: return 0;
  }
}

void SoundMaker::play(Sound s) {
  sound_ = s;
  total_ = left_ = (int)(seconds(s) * kRate);
  at_ = 0;
  phase_ = crackle_ = 0;
}

void SoundMaker::fill(int16_t* out, int n) {
  for (int i = 0; i < n; i++) {
    if (left_ <= 0) { out[i] = 0; continue; }
    const float t = (float)at_ / kRate, u = (float)at_ / total_;
    float hz = 0, loud = 0, v = 0;
    switch (sound_) {
      case Sound::Chirp: {                             // three little bird chirps
        const float part = u * 3, p = part - (int)part;
        hz = 3400 + 1500 * sinf(p * 3.1f) + 120 * sinf(t * 190);
        loud = p < 0.7f ? sinf(p / 0.7f * 3.14159f) : 0;
        break;
      }
      case Sound::Squeak: {                            // two mouse squeaks
        const float part = u * 2, p = part - (int)part;
        hz = 4200 + 2200 * p;
        loud = p < 0.55f ? sinf(p / 0.55f * 3.14159f) : 0;
        break;
      }
      case Sound::Crinkle: {                           // a crisp packet: lots of tiny crackles
        if (dice_.chance(0.012f)) crackle_ = 0.5f + 0.5f * dice_.unit();
        const float w = dice_.range(-1, 1);
        v = (w - lastNoise_) * crackle_ * 0.8f;        // cut the low rumble
        lastNoise_ = w;
        crackle_ *= 0.985f;
        break;
      }
      case Sound::Hello: hz = u < 0.5f ? 880 : 1320; loud = sinf(u * 3.14159f); break;
      case Sound::Sleepy: hz = 900 - 450 * u; loud = (1 - u) * (u < 0.05f ? u * 20 : 1); break;
      case Sound::Oops: hz = u < 0.5f ? 500 : 330; loud = 1 - u; break;
      default: break;
    }
    if (hz > 0) {
      phase_ += hz / kRate;
      if (phase_ > 1) phase_ -= 1;
      v = sinf(phase_ * 6.28318f) * loud;
    }
    v *= volume;
    out[i] = (int16_t)((v > 1 ? 1 : v < -1 ? -1 : v) * 32000);
    at_++;
    left_--;
  }
}
