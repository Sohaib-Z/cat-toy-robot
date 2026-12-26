// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "cat_finder.h"
#include <string.h>
using namespace tune;

static constexpr int N = kHeatCols * kHeatRows;

// How big a blob looks, as an angle. Adding up the warmth is steadier than counting
// dots, because dots at the edge flicker on and off.
float CatFinder::looks(const Blob& g) {
  return sqrtf(g.heat / 7.5f * (kHeatFovX / kHeatCols) * (kHeatFovY / kHeatRows)) + 0.001f;
}

// Is this blob where something turned out to be boring? (A sleeping cat, or a warm
// patch of sun that never was a cat.)
bool CatFinder::ignored(float bearing, float distance, const Pose& p, uint32_t now) const {
  const float x = p.x + distance * cosf(p.heading + bearing), y = p.y + distance * sinf(p.heading + bearing);
  for (const Spot& s : spots_) {
    if (!s.until || (int32_t)(s.until - now) <= 0) continue;
    const float d = hypotf(s.x - p.x, s.y - p.y);
    const float off = fabsf(wrapAngle(atan2f(s.y - p.y, s.x - p.x) - p.heading - bearing));
    if (hypotf(x - s.x, y - s.y) < 450 || (off < 0.22f && distance > d * 0.5f && distance < d * 1.8f)) return true;
  }
  return false;
}

void CatFinder::ignore(float x, float y, uint32_t until) {
  spots_[nextSpot_] = {x, y, until ? until : 1};
  nextSpot_ = (nextSpot_ + 1) % 4;
  cat_.seen = false;
  streak_ = 0;
}

CatFinder::Blob CatFinder::best(const float* t, const Pose& pose, uint32_t now) {
  // Room temperature: the middle value of all the dots (counted into 0.25 C bins).
  int bins[200] = {0};
  for (int i = 0; i < N; i++) {
    int b = (int)(t[i] * 4);
    bins[b < 0 ? 0 : b > 199 ? 199 : b]++;
  }
  int half = N * 2 / 5, sum = 0, b = 0;    // a bit under half, so a close cat doesn't fool it
  while (b < 199 && (sum += bins[b]) < half) b++;
  room_ += ((b + 0.5f) / 4 - room_) * 0.5f;

  for (int i = 0; i < N; i++) mark_[i] = t[i] > room_ + kWarmerBy ? 1 : 0;

  // Group touching warm dots into blobs, and keep the most cat-like one.
  Blob top;
  float topScore = 0;
  for (int start = 0; start < N; start++) {
    if (mark_[start] != 1) continue;
    Blob g;
    int head = 0, tail = 0;
    todo_[tail++] = (int16_t)start;
    mark_[start] = 2;
    while (head < tail) {
      const int i = todo_[head++], r = i / kHeatCols, c = i % kHeatCols;
      g.dots++;
      g.col += c; g.row += r; g.heat += t[i] - room_;
      if (t[i] - room_ > g.peak) g.peak = t[i] - room_;
      if (t[i] > kTooHot) g.hot = true;
      if (r < g.top) g.top = r;
      if (r > g.bottom) g.bottom = r;
      if (c < g.left) g.left = c;
      if (c > g.right) g.right = c;
      const int next[4] = {r > 0 ? i - kHeatCols : -1, r < kHeatRows - 1 ? i + kHeatCols : -1,
                           c > 0 ? i - 1 : -1, c < kHeatCols - 1 ? i + 1 : -1};
      for (int n : next) if (n >= 0 && mark_[n] == 1) { mark_[n] = 2; todo_[tail++] = (int16_t)n; }
    }
    if (g.dots < 3) continue;                          // just noise
    g.col /= g.dots; g.row /= g.dots;
    if (g.peak < 4.6f || g.heat / g.dots < 3.2f) continue;   // only lukewarm: sun on the floor
    if (g.hot) continue;                               // a heater or a hot mug
    const int tall = g.bottom - g.top + 1, wide = g.right - g.left + 1;
    if (g.top == 0 && tall > 1.6f * wide && tall >= 9) continue;   // a person's legs
    if (ignored(((kHeatCols - 1) / 2.0f - g.col) * kHeatFovX / kHeatCols, 250.0f / looks(g), pose, now)) continue;
    if (g.heat > topScore) { topScore = g.heat; top = g; }
  }
  return top;
}

void CatFinder::step(const Inputs& in, const Pose& pose) {
  if (!in.heat) return;
  const Blob g = best(in.heat, pose, in.ms);
  dots_ = g.dots;
  const float dt = lastFrameMs_ ? (in.ms - lastFrameMs_) / 1000.0f : 0.25f;
  lastFrameMs_ = in.ms;

  if (g.dots == 0) {
    streak_ = 0;
    cat_.seen = false;
    cat_.activity *= 0.8f;
    return;
  }
  const float bearing = ((kHeatCols - 1) / 2.0f - g.col) * kHeatFovX / kHeatCols;
  const float size = looks(g);
  const float world = wrapAngle(pose.heading + bearing);

  if (++streak_ >= 2) {                                // twice in a row, so not a glitch
    // How much it moved between pictures, after taking out the toy's own turning.
    const float swing = fabsf(wrapAngle(world - lastWorld_)) / dt;
    const float grow = fabsf(size - lastSize_) / (size * dt + 0.01f);
    float busy = swing * 1.6f + grow * 0.35f - 0.10f;
    busy = busy < 0 ? 0 : busy > 1 ? 1 : busy;
    cat_.activity += (busy - cat_.activity) * 0.35f;
    cat_.seen = cat_.ever = true;
    cat_.bearing = bearing;
    cat_.distance = 250.0f / size;
    cat_.x = pose.x + cat_.distance * cosf(world);
    cat_.y = pose.y + cat_.distance * sinf(world);
    cat_.lastSeenMs = in.ms;
  }
  lastWorld_ = world;
  lastSize_ = size;
}
