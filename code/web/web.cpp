// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Puts the pretend house and the toy's real brain on the web page.
//
// build.sh turns this, simulator/world.cpp and cat_toy/src/brain into one small
// WebAssembly file. The page calls the functions below and reads the numbers back.
#include "../cat_toy/src/brain/report.h"
#include "../cat_toy/src/brain/sounds.h"
#include "../simulator/world.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static World* world = nullptr;
static SoundMaker maker;
static float state[64];
static float shapes[4096];
static float likes[kMoves + 14];
static int8_t map[HouseMemory::kSize * HouseMemory::kSize];
static uint8_t favourite[HouseMemory::kCoarse * HouseMemory::kCoarse];
static float samples[2048];
static char line[kReportSize];
static bool stopped = false;

EXPORT(start) void start(int seed, int stairs) {
  delete world;
  HouseOptions o;
  o.stairs = stairs != 0;
  world = new World((uint32_t)seed, o);
  stopped = false;
}

// Moves everything on by this many fiftieths of a second, and fills in the state.
EXPORT(run) float* run(int ticks) {
  World& w = *world;
  float sound = 0;
  for (int i = 0; i < ticks; i++) {
    w.in.askedToStop = stopped;
    w.step(0.02f);
    if (w.newSound != Sound::None) { maker.play(w.newSound); sound = (float)(int)w.newSound; w.newSound = Sound::None; }
  }
  const Brain& b = w.brain;
  const CatSighting& c = b.finder().cat();
  const Pose& p = b.wheels().pose;
  const V2 think = w.fromDock(p.x, p.y);                 // where it believes it is, put on the real floor
  const V2 thinkCat = w.fromDock(c.x, c.y);
  const float values[] = {
      w.x, w.y, w.heading, w.out.motorLeft, w.out.motorRight, w.out.tailOn ? w.out.tailDeg : 90, sound,
      w.cat.x, w.cat.y, w.cat.heading, w.cat.excitement, w.cat.lying ? 1.0f : 0.0f, (float)w.cat.swats, w.cat.speed,
      think.x, think.y, wrapAngle(p.heading + w.dockHeading), c.seen ? 1.0f : 0.0f, thinkCat.x, thinkCat.y, c.distance, c.activity,
      (float)(int)b.mode(), (float)b.rounds(), b.lastScore(), (float)(int)b.lastMove().motion, (float)(int)b.lastMove().pace, (float)(int)b.lastMove().noise,
      (float)percentLeft(w.in.batteryV), w.parked ? 1.0f : 0.0f, (float)w.seconds, (float)b.pawHits(), (float)b.ledgesSeen(), (float)b.timesParked(), w.fell ? 1.0f : 0.0f,
      w.in.front[0], w.in.front[1], w.in.front[2], w.in.drop[0], w.in.drop[1], w.in.drop[2], w.in.drop[3], w.in.drop[4],
      (float)w.in.beacon[0], (float)w.in.beacon[1], (float)w.in.beacon[2], w.held ? 1.0f : 0.0f};
  int n = 0;
  for (float v : values) state[n++] = v;
  return state;
}

EXPORT(doing) const char* doing() { return world->brain.doing(); }
EXPORT(news) const char* news() { report(world->brain, world->in, line, sizeof line); return line; }
EXPORT(heat) const float* heat() { return world->heat; }

// The house, as a list of numbers: floor, dock, heater, sun, then walls and furniture.
EXPORT(house) float* house() {
  const World& w = *world;
  int n = 0;
  auto put = [&](std::initializer_list<float> v) { for (float f : v) shapes[n++] = f; };
  put({w.floor.x0, w.floor.y0, w.floor.x1, w.floor.y1, w.dock.x, w.dock.y, w.dockHeading, w.heater.x, w.heater.y, w.sun.x0, w.sun.y0, w.sun.x1, w.sun.y1});
  put({(float)w.boxes.size()});
  for (const Box& b : w.boxes) put({b.x, b.y, b.w, b.h, b.angle, b.height, (float)b.kind});
  put({(float)w.rugs.size()});
  for (const Rect& r : w.rugs) put({r.x0, r.y0, r.x1, r.y1});
  put({(float)w.stairs.size()});
  for (const Rect& r : w.stairs) put({r.x0, r.y0, r.x1, r.y1});
  put({(float)w.rooms.size()});
  for (const Wall& l : w.rooms) put({l.a.x, l.a.y, l.b.x, l.b.y});
  return shapes;
}

EXPORT(toyMap) int8_t* toyMap() {
  for (int r = 0; r < HouseMemory::kSize; r++) for (int c = 0; c < HouseMemory::kSize; c++) map[r * HouseMemory::kSize + c] = (int8_t)world->brain.memory().at(c, r);
  return map;
}
EXPORT(catMap) uint8_t* catMap() {
  for (int r = 0; r < HouseMemory::kCoarse; r++) for (int c = 0; c < HouseMemory::kCoarse; c++) favourite[r * HouseMemory::kCoarse + c] = (uint8_t)(world->brain.memory().catHere(c, r) * 255);
  return favourite;
}

// What it thinks of each way of moving (7), speed (3) and sound (4), then what's really true.
EXPORT(opinions) float* opinions() {
  float guess[14] = {0}, truth[14] = {0};
  for (int i = 0; i < kMoves; i++) {
    const Move m = Move::fromIndex(i);
    const float g = world->brain.learner().predict(m), t = world->cat.likes(m);
    const int at[3] = {(int)m.motion, kMotions + (int)m.pace, kMotions + kPaces + (int)m.noise};
    const float share[3] = {1.0f / (kPaces * kNoises), 1.0f / (kMotions * kNoises), 1.0f / (kMotions * kPaces)};
    for (int k = 0; k < 3; k++) { guess[at[k]] += g * share[k]; truth[at[k]] += t * share[k]; }
  }
  for (int i = 0; i < 14; i++) { likes[i] = guess[i]; likes[14 + i] = truth[i]; }
  return likes;
}

EXPORT(sound) float* sound(int n) {
  static int16_t raw[2048];
  maker.fill(raw, n);
  for (int i = 0; i < n; i++) samples[i] = raw[i] / 32768.0f;
  return samples;
}

// Things you can do to it
EXPORT(moveCat) void moveCat(float x, float y) { world->cat.x = x; world->cat.y = y; world->cat.walking = false; }
EXPORT(callCat) void callCat(float x, float y) { world->cat.goX = x; world->cat.goY = y; world->cat.walking = true; world->cat.lying = false; }
EXPORT(lift) void lift(int up) { world->lift(up != 0); }
EXPORT(putDown) void putDown(float x, float y) { world->placeToy(x, y, world->heading); }
EXPORT(setBattery) void setBattery(float full) { world->battery = full; }
EXPORT(stop) void stop(int yes) { stopped = yes != 0; }
