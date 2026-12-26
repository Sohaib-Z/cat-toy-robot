// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "learner.h"
#include <math.h>
#include <string.h>

const char* nameOf(Motion m) {
  static const char* n[] = {"Scurry", "Zigzag", "Creep", "Peek", "Spin", "Circle", "Tail tease"};
  return n[(int)m];
}
const char* nameOf(Pace p) { static const char* n[] = {"slow", "medium", "fast"}; return n[(int)p]; }
const char* nameOf(Noise s) { static const char* n[] = {"quiet", "chirp", "crinkle", "squeak"}; return n[(int)s]; }

Learner::Learner(uint32_t seed) : dice_(seed) {
  for (Net& n : nets_) {
    for (auto& row : n.a) for (float& w : row) w = dice_.range(-0.5f, 0.5f);
    for (float& w : n.b) w = dice_.range(-0.5f, 0.5f);
    n.b[kHidden] = -0.6f;               // start out expecting a lazy cat
  }
  memset(recent_, 255, sizeof recent_);
  memset(memory_, 0, sizeof memory_);
}

// Describes a move as 17 numbers the network can work with.
void Learner::features(const Move& m, float activity, float distance, float* f) const {
  for (int i = 0; i < kIn; i++) f[i] = 0;
  f[(int)m.motion] = 1;
  const float pace = (int)m.pace - 1.0f;                  // -1, 0, 1
  f[7] = pace;
  f[8] = pace * pace;
  f[9 + (int)m.noise] = 1;
  f[13] = activity;
  f[14] = distance > 1500 ? 1.5f : distance / 1000;
  int sameMotion = 0, sameNoise = 0;                      // cats get bored of repeats
  for (uint8_t r : recent_) {
    if (r == 255) continue;
    const Move old = Move::fromIndex(r);
    sameMotion += old.motion == m.motion;
    sameNoise += old.noise == m.noise;
  }
  f[15] = sameMotion / 6.0f;
  f[16] = sameNoise / 6.0f;
}

float Learner::run(const Net& n, const float* f, float* hidden) {
  float out = n.b[kHidden];
  for (int h = 0; h < kHidden; h++) {
    float s = n.a[h][kIn];
    for (int i = 0; i < kIn; i++) s += n.a[h][i] * f[i];
    s = tanhf(s);
    if (hidden) hidden[h] = s;
    out += n.b[h] * s;
  }
  return 1 / (1 + expf(-out));
}

// One small step towards the right answer (gradient descent).
void Learner::teach(Net& n, const float* f, float score, float rate) {
  float hidden[kHidden];
  const float error = score - run(n, f, hidden);
  for (int h = 0; h < kHidden; h++) {
    const float back = error * n.b[h] * (1 - hidden[h] * hidden[h]);
    n.b[h] += rate * (error * hidden[h] - 0.0004f * n.b[h]);
    for (int i = 0; i < kIn; i++) n.a[h][i] += rate * (back * f[i] - 0.0004f * n.a[h][i]);
    n.a[h][kIn] += rate * back;
  }
  n.b[kHidden] += rate * error;
}

float Learner::predict(const Move& m, float activity, float distance) const {
  float f[kIn], sum = 0;
  features(m, activity, distance, f);
  for (const Net& n : nets_) sum += run(n, f);
  return sum / kNets;
}

Move Learner::choose(float activity, float distance) {
  // Always keep a few wild guesses, because cats change their minds.
  const float wild = onlyGuess ? 1.0f : tries_ < 12 ? 0.5f : 0.08f;
  if (dice_.chance(wild)) return Move::fromIndex(dice_.pick(kMoves));
  const Net& voice = nets_[dice_.pick(kNets)];
  int best = 0;
  float bestScore = -1;
  for (int i = 0; i < kMoves; i++) {
    float f[kIn];
    features(Move::fromIndex(i), activity, distance, f);
    const float s = run(voice, f) + dice_.unit() * 0.02f;
    if (s > bestScore) { bestScore = s; best = i; }
  }
  return Move::fromIndex(best);
}

void Learner::learn(const Move& m, float activity, float distance, float score) {
  score = score < 0 ? 0 : score > 1 ? 1 : score;
  Memory& mem = memory_[nextMemory_];
  features(m, activity, distance, mem.f);
  mem.score = score;
  for (uint8_t& w : mem.weight) w = (uint8_t)dice_.pick(3);   // each copy sees it 0, 1 or 2 times
  nextMemory_ = (nextMemory_ + 1) % kMemory;
  if (memories_ < kMemory) memories_++;
  tries_++;

  // Practise on the new memory, then on a handful of old ones.
  for (int k = 0; k < kNets; k++) {
    teach(nets_[k], mem.f, score, 0.10f);
    for (int i = 0; i < 40; i++) {
      const Memory& old = memory_[dice_.pick(memories_)];
      if (old.weight[k]) teach(nets_[k], old.f, old.score, 0.06f * old.weight[k]);
    }
  }
  memmove(recent_ + 1, recent_, sizeof recent_ - 1);
  recent_[0] = (uint8_t)m.index();
}

// ---- Saving ----
struct Learner::Saved { uint32_t magic, check, tries; Net nets[kNets]; };

static uint32_t checksum(const uint8_t* p, size_t n) {
  uint32_t h = 2166136261u;
  while (n--) { h ^= *p++; h *= 16777619u; }
  return h;
}
static constexpr uint32_t kMagic = 0x43415432;   // "CAT2". Change it if Net ever changes shape

size_t Learner::savedSize() { return sizeof(Saved); }

void Learner::save(void* to) const {
  Saved s;
  s.magic = kMagic;
  s.tries = tries_;
  memcpy(s.nets, nets_, sizeof nets_);
  s.check = checksum((const uint8_t*)&s.tries, sizeof s - offsetof(Saved, tries));
  memcpy(to, &s, sizeof s);
}

bool Learner::load(const void* from) {
  Saved s;
  memcpy(&s, from, sizeof s);
  if (s.magic != kMagic || s.check != checksum((const uint8_t*)&s.tries, sizeof s - offsetof(Saved, tries))) return false;
  for (const Net& n : s.nets) {
    for (const auto& row : n.a) for (float w : row) if (!isfinite(w)) return false;
    for (float w : n.b) if (!isfinite(w)) return false;
  }
  memcpy(nets_, s.nets, sizeof nets_);
  tries_ = s.tries;
  return true;
}
