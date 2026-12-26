// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Puts the real brain through the things that must never go wrong, and measures
// how well it does the fun things. Run it with code/simulator/run_tests.sh.
//
// "PASS" here means it passed in the simulator. A real house still gets a say.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "../cat_toy/src/brain/sounds.h"
#include "world.h"

static int failed = 0;
static std::string report;

static void check(const std::string& what, bool ok, const std::string& detail) {
  printf("%s  %-58s %s\n", ok ? "PASS" : "FAIL", what.c_str(), detail.c_str());
  fflush(stdout);
  if (!ok) failed++;
  report += "| " + std::string(ok ? "✅" : "❌") + " | " + what + " | " + detail + " |\n";
}
template <class... A> static std::string say(const char* f, A... a) { char b[200]; snprintf(b, sizeof b, f, a...); return b; }

static float speed(const World& w) { return std::hypot(w.vx, w.vy); }

// A quiet empty house with the toy driving around on its own.
static World driving(uint32_t seed) {
  HouseOptions o;
  o.stairs = o.furniture = false;
  World w(seed, o);
  w.useCat = false;
  w.placeToy(2300, 2000, 0.3f);
  while (w.brain.mode() != Mode::Roam || speed(w) < 150) w.step(0.02f);
  return w;
}

int main(int argc, char** argv) {
  const int scale = argc > 1 ? atoi(argv[1]) : 1;      // 2 runs twice as many houses, and so on

  // ---- Reflexes ----
  {
    float worst = 0;
    for (int s = 1; s <= 20; s++) {
      World w = driving(s);
      w.lift(true);
      const double t0 = w.seconds;
      double off = -1;
      while (w.seconds - t0 < 2) { w.step(0.02f); if (off < 0 && w.out.motorLeft == 0 && w.out.motorRight == 0) off = w.seconds - t0; if (off >= 0 && (w.out.motorLeft != 0 || w.out.motorRight != 0)) off = -1; }
      worst = std::max(worst, off < 0 ? 99.0f : (float)off);
    }
    check("Picked up: motors go off and stay off", worst < 0.5f, say("slowest of 20: %.2f s", worst));
  }
  {
    float worst = 0;
    for (int s = 1; s <= 20; s++) {
      World w = driving(s);
      w.jamLeft = true;
      const double t0 = w.seconds;
      while (w.seconds - t0 < 3 && w.brain.wheels().stallsSeen() == 0) w.step(0.02f);
      worst = std::max(worst, (float)(w.seconds - t0));
    }
    check("Jammed wheel: power is cut", worst < 1.0f, say("slowest of 20: %.2f s", worst));
  }
  {
    bool ok = true;
    for (int s = 1; s <= 10; s++) {
      World w = driving(s);
      w.deadDropSensor = true;
      w.step(1.0f);
      const float x = w.x, y = w.y;
      float forward = 0;
      for (int i = 0; i < 500; i++) { w.step(0.02f); forward = std::max(forward, (w.x - x) * cosf(w.heading) + (w.y - y) * sinf(w.heading)); if (w.vx * cosf(w.heading) + w.vy * sinf(w.heading) > 25) ok = false; }
    }
    check("Broken drop sensor: it refuses to drive forward", ok, "10 houses");
  }
  {
    World w = driving(3);
    w.battery = 0;
    w.step(20);
    const float x = w.x, y = w.y;
    w.step(20);
    check("Battery flat: it stops instead of running it down", w.brain.mode() == Mode::NeedsHelp && std::hypot(w.x - x, w.y - y) < 5, "stopped, and asks for help");
  }
  {
    int fell = 0, edges = 0, tried = 0;
    const int n = 1000 * scale;
    Dice d(5);
    for (int s = 1; s <= n; s++) {                     // start right beside open stairs, facing anywhere
      HouseOptions o;
      o.furniture = s % 2;
      World w(s, o);
      w.useCat = false;
      const Rect r = w.stairs[0];
      const bool left = r.x0 < 1;
      w.placeToy(left ? r.x1 + d.range(200, 700) : r.x0 - d.range(200, 700), d.range(r.y0 + 100, r.y1 - 200), d.range(-3.1f, 3.1f));
      w.battery = 0.9f;
      w.step(0.02f);
      if (speed(w) > 100) continue;                    // dropped inside the furniture: not a fair start
      tried++;
      for (int i = 0; i < 90 && !w.fell; i++) w.step(1);
      edges += w.brain.ledgesSeen();
      fell += w.fell;
    }
    check("Loose beside open stairs for 90 seconds", fell * 500 <= tried, say("%d of %d fell, %d edges avoided", fell, tried, edges));
  }

  // ---- A normal day ----
  {
    const int n = 100 * scale;
    int home = 0, fell = 0, found = 0;
    std::vector<float> homeTimes, findTimes;
    for (int s = 1001; s <= 1000 + n; s++) {
      World w(s);
      bool saw = false;
      while (w.seconds < 600 && !w.fell) {
        w.step(0.1f);
        if (!saw && w.brain.mode() == Mode::Play && std::hypot(w.x - w.cat.x, w.y - w.cat.y) < 1200) { saw = true; findTimes.push_back((float)w.seconds - 20); }
      }
      found += saw;
      w.battery = 0.08f;                               // now it's low, wherever it happens to be
      const double t0 = w.seconds;
      while (!w.fell && w.seconds - t0 < 900 && !(w.parked && w.brain.mode() == Mode::Charging) && w.brain.mode() != Mode::NeedsHelp) w.step(0.1f);
      fell += w.fell;
      if (w.parked) { home++; homeTimes.push_back((float)(w.seconds - t0)); }
    }
    auto middle = [](std::vector<float> v) { std::sort(v.begin(), v.end()); return v.empty() ? 0.0f : v[v.size() / 2]; };
    check("Low battery: drives home and parks on the pad", home >= n * 88 / 100, say("%d of %d homes, usually in %.0f s", home, n, middle(homeTimes)));
    check("Ten minutes loose in a house with stairs and a cat", fell * 100 <= n, say("%d of %d fell", fell, n));
    check("Finds the cat within ten minutes", found >= n * 65 / 100, say("%d of %d, usually in %.0f s", found, n, middle(findTimes)));
  }
  {
    int bad = 0;
    const int n = 40 * scale;
    for (int s = 1; s <= n; s++) {
      HouseOptions o;
      o.sensorNoise = 2;
      World w(5000 + s, o);
      w.step(420);
      w.battery = 0.08f;
      const double t0 = w.seconds;
      while (!w.fell && w.seconds - t0 < 900 && !(w.parked && w.brain.mode() == Mode::Charging) && w.brain.mode() != Mode::NeedsHelp) w.step(0.1f);
      bad += !w.parked;
    }
    check("Same again with twice the sensor noise", bad * 10 <= n, say("%d of %d homes", n - bad, n));
  }

  // ---- Learning ----
  {
    const int n = 30 * scale;
    double learned[2] = {0}, swats[2] = {0};
    for (int guess = 0; guess < 2; guess++) {
      for (int s = 1; s <= n; s++) {
        HouseOptions o;
        o.stairs = false;
        World w(300 + s, o);
        w.brain.learner().onlyGuess = guess;
        w.drainPerHour = 0;
        w.step(1500);                                  // time to get to know the cat
        const uint32_t r0 = w.brain.rounds();
        const int s0 = w.cat.swats;
        double sum = 0;
        uint32_t r = r0;
        while (w.seconds < 4500) { w.step(0.5f); if (w.brain.rounds() != r) { r = w.brain.rounds(); sum += w.cat.likes(w.brain.lastMove()); } }
        learned[guess] += r > r0 ? sum / (r - r0) : 0;
        swats[guess] += w.cat.swats - s0;
      }
    }
    check("Picks moves the cat really likes", learned[0] > 1.6 * learned[1], say("%.0f%% liked, against %.0f%% when guessing", 100 * learned[0] / n, 100 * learned[1] / n));
    check("Gets more play out of a lazy cat", swats[0] > 1.2 * swats[1], say("%.0f swats in 50 min, against %.0f when guessing", swats[0] / n, swats[1] / n));
  }
  {
    Learner a(3);
    Dice d(9);
    for (int i = 0; i < 60; i++) { const Move m = Move::fromIndex(d.pick(kMoves)); a.learn(m, 0.2f, 600, m.motion == Motion::Zigzag ? 0.9f : 0.1f); }
    std::vector<uint8_t> flash(Learner::savedSize());
    a.save(flash.data());
    Learner b(99);
    const bool loaded = b.load(flash.data());
    bool same = true;
    for (int i = 0; i < kMoves; i++) same = same && std::fabs(a.predict(Move::fromIndex(i)) - b.predict(Move::fromIndex(i))) < 0.15f;
    flash[flash.size() / 2] ^= 0x10;
    Learner c(5);
    check("Remembers the cat after a restart, and spots damaged memory", loaded && same && !c.load(flash.data()), "saved, loaded, then damaged on purpose");
  }
  {
    // Someone carries it to another room, then later it finds its dock again.
    int kept = 0, known = 0;
    for (int s = 1; s <= 10; s++) {
      World w(s * 71);
      w.useCat = false;
      w.step(240);
      std::vector<uint8_t> before(HouseMemory::savedSize()), after(HouseMemory::savedSize());
      w.brain.memory().save(before.data());
      w.lift(true); w.step(2); w.placeToy(w.dock.x + 700, w.dock.y + 1300, 2); w.lift(false);
      w.step(60);
      w.lift(true); w.step(1); w.placeToy(w.dock.x, w.dock.y, w.dockHeading + tune::kPi); w.lift(false);
      w.battery = 1;
      for (int i = 0; i < 60 && w.brain.mode() != Mode::LeaveDock; i++) w.step(1);
      w.brain.memory().save(after.data());
      for (int i = 0; i < HouseMemory::kSize * HouseMemory::kSize; i++) {
        const int a = (int8_t)before[i], b = (int8_t)after[i];
        if (std::abs(a) > 8) { known++; kept += (a > 0) == (b > 0); }
      }
    }
    check("Carried to another room: its good map stays safe", known > 1000 && kept * 100 >= known * 97, say("%d of %d squares kept", kept, known));
  }
  {
    bool ok = true;
    SoundMaker m;
    std::vector<int16_t> buf(SoundMaker::kRate);
    for (Sound s : {Sound::Chirp, Sound::Crinkle, Sound::Squeak, Sound::Hello, Sound::Sleepy, Sound::Oops}) {
      m.play(s);
      m.fill(buf.data(), (int)buf.size());
      int loud = 0;
      for (int16_t v : buf) loud = std::max(loud, std::abs((int)v));
      ok = ok && loud > 4000 && loud <= 32000 && !m.playing();
    }
    check("Every sound plays, and stops", ok, "six sounds");
  }

  printf("\n%s\n", failed ? "Something failed." : "Everything passed.");
  if (argc > 2 && *argv[2]) {
    if (FILE* f = fopen(argv[2], "w")) {
      fprintf(f, "# Simulator results\n\nThis is the toy's real program running in pretend houses. Nobody has built the real toy yet. The pass marks are in `tests.cpp` and `board_tests.cpp`.\n\n## The brain, in a pretend house\n\n| | What | Result |\n|---|---|---|\n%s", report.c_str());
      fclose(f);
    }
  }
  return failed ? 1 : 0;
}
