// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "report.h"
#include <stdio.h>

int percentLeft(float v) {
  // A lithium cell sits near 3.7 V for most of its life, then drops off quickly.
  static const float volts[] = {3.30f, 3.60f, 3.68f, 3.74f, 3.80f, 3.90f, 4.02f, 4.15f};
  static const float left[] = {0, 5, 15, 30, 50, 70, 85, 100};
  if (v <= volts[0]) return 0;
  for (int i = 1; i < 8; i++)
    if (v < volts[i]) return (int)(left[i - 1] + (left[i] - left[i - 1]) * (v - volts[i - 1]) / (volts[i] - volts[i - 1]));
  return 100;
}

int report(Brain& brain, const Inputs& in, char* out, int size) {
  const Pose& p = brain.wheels().pose;
  const Learner& l = brain.learner();
  // What it thinks of each way of moving, each speed and each sound, averaged over the rest.
  float motion[kMotions] = {0}, pace[kPaces] = {0}, noise[kNoises] = {0};
  for (int i = 0; i < kMoves; i++) {
    const Move m = Move::fromIndex(i);
    const float s = l.predict(m);
    motion[(int)m.motion] += s / (kPaces * kNoises);
    pace[(int)m.pace] += s / (kMotions * kNoises);
    noise[(int)m.noise] += s / (kMotions * kPaces);
  }
  const Move m = brain.lastMove();
  int n = snprintf(out, (size_t)size,
                   "{\"doing\":\"%s\",\"battery\":%d,\"charging\":%d,\"cat\":%d,\"rounds\":%lu,\"swats\":%lu,\"parked\":%lu,\"edges\":%lu,"
                   "\"score\":%d,\"at\":[%d,%d,%d],\"move\":[%d,%d,%d],\"stopped\":%d,\"likes\":[",
                   brain.doing(), percentLeft(in.batteryV), in.coilV > tune::kCoilOn ? 1 : 0, brain.finder().cat().seen ? 1 : 0,
                   (unsigned long)brain.rounds(), (unsigned long)brain.pawHits(), (unsigned long)brain.timesParked(), (unsigned long)brain.ledgesSeen(),
                   (int)(brain.lastScore() * 100), (int)p.x, (int)p.y, (int)(p.heading * 180 / tune::kPi),
                   (int)m.motion, (int)m.pace, (int)m.noise, in.askedToStop ? 1 : 0);
  auto add = [&](float v, bool last) {
    if (n < size) n += snprintf(out + n, (size_t)(size - n), last ? "%d]}" : "%d,", (int)(v * 100 + 0.5f));
  };
  for (float v : motion) add(v, false);
  for (float v : pace) add(v, false);
  for (int i = 0; i < kNoises; i++) add(noise[i], i == kNoises - 1);
  return n < size ? n : 0;
}
