// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "house_memory.h"
#include <string.h>
using namespace tune;

void HouseMemory::mark(float x, float y, int by) {
  const int i = index(x, y);
  if (i < 0 || map_[i] == kLedge) return;
  const int v = map_[i] + by;
  map_[i] = (int8_t)(v > 60 ? 60 : v < -40 ? -40 : v);
}

void HouseMemory::ledge(float x, float y) {
  const int i = index(x, y);
  if (i >= 0) map_[i] = kLedge;
}

bool HouseMemory::nearLedge(float x, float y) const {
  const int i = index(x, y);
  if (i < 0) return false;
  for (int r = -2; r <= 2; r++) for (int c = -2; c <= 2; c++) {
    const int j = i + r * kSize + c;
    if (j >= 0 && j < kCells && map_[j] == kLedge) return true;
  }
  return false;
}

void HouseMemory::sawCat(float x, float y) {
  const int i = coarse(x, y);
  if (i < 0) return;
  uint8_t& v = cat_[i];
  if (v < 250) v += 5;
}

void HouseMemory::visited(float x, float y) {
  const int i = index(x, y);
  if (i < 0) return;
  for (int r = -1; r <= 1; r++) for (int c = -1; c <= 1; c++) {
    const int j = i + r * kSize + c;
    if (j >= 0 && j < kCells) been_[j / 8] |= (uint8_t)(1 << (j % 8));
  }
}

void HouseMemory::newTrip() {
  for (int8_t& v : map_) if (v != kLedge) v = (int8_t)(v / 2);
  for (uint8_t& v : cat_) v = (uint8_t)(v * 7 / 8);
  memset(been_, 0, sizeof been_);
  memset(driven_, 0, sizeof driven_);
}

void HouseMemory::setAside() {
  if (!inDrawer_) memcpy(drawer_, map_, sizeof map_);
  inDrawer_ = true;
  memset(map_, 0, sizeof map_);
  memset(been_, 0, sizeof been_);
  memset(driven_, 0, sizeof driven_);
}

void HouseMemory::bringBack() {
  if (inDrawer_) memcpy(map_, drawer_, sizeof map_);
  inDrawer_ = false;
}

bool HouseMemory::driven(float x, float y) const {
  const int i = index(x, y);
  return i >= 0 && (driven_[i / 8] >> (i % 8) & 1);
}

void HouseMemory::doubt() {
  for (int8_t& v : map_) if (v > 0 && v != kLedge) v = (int8_t)(v > 3 ? v - 3 : 0);
}

void HouseMemory::look(const Inputs& in, const Pose& p) {
  static const float fx[3] = {45, 56, 45}, fy[3] = {39, 19, -39}, fa[3] = {deg(41), 0, deg(-41)};
  const float c = cosf(p.heading), s = sinf(p.heading);
  mark(p.x, p.y, -6);
  const int here = index(p.x, p.y);
  if (here >= 0) {
    been_[here / 8] |= (uint8_t)(1 << (here % 8));
    driven_[here / 8] |= (uint8_t)(1 << (here % 8));
  }
  for (int i = 0; i < 3; i++) {
    const float sx = p.x + fx[i] * c - fy[i] * s, sy = p.y + fx[i] * s + fy[i] * c;
    const float dx = cosf(p.heading + fa[i]), dy = sinf(p.heading + fa[i]);
    const float seen = in.front[i], clear = seen > 900 ? 900 : seen - 90;
    for (float d = 60; d < clear; d += 110) mark(sx + d * dx, sy + d * dy, -1);
    if (seen < 900) mark(sx + (seen + 25) * dx, sy + (seen + 25) * dy, 3);
  }
}

int HouseMemory::cost(int i) const {
  const int c = i % kSize, r = i / kSize;
  if (c < 1 || r < 1 || c >= kSize - 1 || r >= kSize - 1 || map_[i] > 4) return 0;
  int tight = 0;
  static const int around[8] = {-1, 1, -kSize, kSize, -kSize - 1, -kSize + 1, kSize - 1, kSize + 1};
  for (int a : around) {
    if (map_[i + a] == kLedge) return 0;            // stay a whole square away from ledges
    if (map_[i + a] > 4) tight++;
  }
  return (map_[i] < 0 ? 2 : 3) + (tight ? 4 : 0);
}

// Works outward from one square, always from the nearest edge so far, so every
// square ends up with its shortest distance and the way back.
void HouseMemory::spread(int start) {
  static constexpr int kRing = 8;
  int16_t first[kRing];
  for (int16_t& f : first) f = -1;
  for (uint16_t& f : far_) f = 0xFFFF;
  far_[start] = 0;
  from_[start] = 0;
  next_[start] = -1;
  first[0] = (int16_t)start;
  static const int step[4] = {1, -1, kSize, -kSize};
  int empty = 0;
  for (uint16_t d = 0; empty < kRing; d++) {
    int16_t i = first[d % kRing];
    first[d % kRing] = -1;
    empty = i < 0 ? empty + 1 : 0;
    while (i >= 0) {
      const int16_t after = next_[i];
      if (far_[i] == d) {
        for (int k = 0; k < 4; k++) {
          const int j = i + step[k];
          const int w = cost(j);
          if (w && d + w < far_[j]) {
            far_[j] = (uint16_t)(d + w);
            from_[j] = (uint8_t)k;
            next_[j] = first[(d + w) % kRing];
            first[(d + w) % kRing] = (int16_t)j;
          }
        }
      }
      i = after;
    }
  }
}

bool HouseMemory::pickTarget(const Pose& from, Dice& dice, float& x, float& y) {
  const int start = index(from.x, from.y);
  if (start < 0) return false;
  spread(start);
  float best = -1e9f;
  int pick = -1;
  for (int i = 0; i < kCells; i++) {
    if (far_[i] == 0xFFFF || far_[i] < 8) continue;
    const int c = i % kSize, r = i / kSize;
    int unknown = 0;                                // squares next to it that it knows nothing about
    static const int beside[4] = {-1, 1, -kSize, kSize};
    for (int a : beside) unknown += map_[i + a] == 0;
    const bool edge = map_[i] < 0 && unknown > 0;
    const float likes = catHere(c / 4, r / 4);
    const bool been = been_[i / 8] >> (i % 8) & 1;
    if (!edge && likes < 0.05f && !dice.chance(0.02f)) continue;
    const float s = (been ? 0 : (edge ? 1.0f : 0) + 2.5f * likes) - far_[i] * 0.012f + dice.unit() * 0.7f;
    if (s > best) { best = s; pick = i; }
  }
  if (pick < 0) return false;
  if (best < -0.2f && dice.chance(0.3f)) memset(been_, 0, sizeof been_);   // been everywhere: start again
  x = middleX(pick % kSize);
  y = middleY(pick / kSize);
  return true;
}

bool HouseMemory::wayTo(const Pose& from, float x, float y, float& nextX, float& nextY) {
  const int start = index(from.x, from.y);
  int goal = index(x, y);
  if (start < 0 || goal < 0) return false;
  spread(start);
  if (far_[goal] == 0xFFFF) return false;
  static const int step[4] = {1, -1, kSize, -kSize};
  int path[4] = {goal, goal, goal, goal};           // the last few squares passed, walking back
  for (int i = goal, guard = 0; i != start && guard < kCells; guard++) {
    path[3] = path[2]; path[2] = path[1]; path[1] = path[0]; path[0] = i;
    i -= step[from_[i]];
  }
  const int aim = path[2];                          // three squares ahead: smooth, but no corner cutting
  nextX = middleX(aim % kSize);
  nextY = middleY(aim / kSize);
  if (aim == goal) { nextX = x; nextY = y; }
  return true;
}

void HouseMemory::save(uint8_t* to) const { memcpy(to, inDrawer_ ? drawer_ : map_, sizeof map_); memcpy(to + sizeof map_, cat_, sizeof cat_); }
void HouseMemory::load(const uint8_t* from) { memcpy(map_, from, sizeof map_); memcpy(cat_, from + sizeof map_, sizeof cat_); }
