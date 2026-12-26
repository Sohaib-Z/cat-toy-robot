// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Runs the toy's real driver code (hardware.cpp, shared_bus.h, pins.h) on a pretend
// circuit board that is wired up the way the wiring guide says.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../cat_toy/hardware.h"
#include "../cat_toy/src/brain/beacon.h"
#include "../cat_toy/src/brain/report.h"
#include "fake_board/Arduino.h"
#include "fake_board/fake_board.h"

static int failed = 0;
static std::string results;
static void check(const char* what, bool ok, const char* detail) {
  printf("%s  %-58s %s\n", ok ? "PASS" : "FAIL", what, detail);
  fflush(stdout);
  if (!ok) failed++;
  results += std::string("| ") + (ok ? "✅" : "❌") + " | " + what + " | " + detail + " |\n";
}
template <class... A> static const char* say(const char* f, A... a) { static char b[200]; snprintf(b, sizeof b, f, a...); return b; }

static Inputs seen;                                    // what the driver code told the brain
static hardware::Report found;

// What the toy's own loops do in one fiftieth of a second
static void oneStep(World& w) {
  fake::moveWires();
  currentTask = "motion";
  for (int i = 0; i < 4; i++) hardware::motionTick();
  if (w.in.heat) { currentTask = "heat"; hardware::heatTick(); }
  currentTask = "sound";
  hardware::soundTick();
  currentTask = "loop";
  hardware::read(seen);
  w.brain.step(seen, w.out);
  hardware::write(w.out);
  Outputs real = w.out;
  fake::wheelsFromPins(real);                          // the wheels obey the pins, not the brain
  w.out.motorLeft = real.motorLeft;
  w.out.motorRight = real.motorRight;
}
static void plugIn(World& w) {
  w.step(0.02f);
  fake::plugInto(&w);
  found = hardware::begin();
  w.board = oneStep;
}

int main(int argc, char** argv) {
  const int scale = argc > 1 ? atoi(argv[1]) : 1;
  {
    World w(3);
    plugIn(w);
    bool all = found.ok() && found.heat && found.front[0] && found.front[1] && found.front[2];
    check("Finds all ten sensors, each at its own address", all && !fake::conflict, "3 ahead, 5 down, heat, motion");
    World w2(3);
    fake::silentEye = 4;                               // the drop sensor you see on the front left
    plugIn(w2);
    check("Reports exactly the sensor that's broken", !found.ok() && !found.drop[kDropFrontRight] && found.drop[kDropFrontLeft] && found.drop[kDropRearRight] && found.drop[kDropFrontMiddle], "front right drop sensor unplugged");
    float far = 0;
    HouseOptions o; o.stairs = o.furniture = false;
    World w3(4, o);
    w3.useCat = false;
    w3.placeToy(2300, 2000, 0.3f);
    plugIn(w3);
    for (int i = 0; i < 1500; i++) { const float x = w3.x, y = w3.y; w3.step(0.02f); if (w3.vx * std::cos(w3.heading) + w3.vy * std::sin(w3.heading) > 0) far += std::hypot(w3.x - x, w3.y - y); }
    check("Won't drive forward with that sensor broken", far < 60, say("crept %.0f mm in 30 s", far));
    fake::silentEye = -1;
  }
  {
    World w(8);
    fake::silentMotion = true;
    plugIn(w);
    float moved = 0;
    for (int i = 0; i < 500; i++) { const float x = w.x, y = w.y; w.step(0.02f); moved += std::hypot(w.x - x, w.y - y); }
    fake::silentMotion = false;
    check("Won't drive at all without the motion sensor", moved < 20, say("moved %.0f mm in 10 s", moved));
  }
  {
    // Compare what the drivers say with what's true, all the way through ten minutes of play.
    double ahead = 0, down = 0, turn = 0, battery = 0;
    int n = 0, wrongCounts = 0, wrongLights = 0, lights = 0, lateFloor = 0;
    for (int s = 1; s <= 4; s++) {
      World w(s * 31);
      plugIn(w);
      for (int i = 0; i < 7500; i++) {
        w.step(0.02f);
        n++;
        for (int k = 0; k < 3; k++) ahead += std::fabs(seen.front[k] - w.in.front[k]) < 120 ? 1 : 0;
        for (int k = 0; k < tune::kDrops; k++) { down += std::fabs(seen.drop[k] - w.in.drop[k]) < 30 ? 1 : 0; lateFloor += seen.dropAgeMs[k] > 100; }
        turn += std::fabs(seen.gyroZ - w.in.gyroZ);
        battery += std::fabs(seen.batteryV - w.in.batteryV);
        wrongCounts += seen.countLeft != w.in.countLeft || seen.countRight != w.in.countRight;
        for (int k = 0; k < 3; k++) { lights += seen.beacon[k] != 0; wrongLights += (seen.beacon[k] & ~w.in.beacon[k]) != 0; }
      }
    }
    check("Distance readings match the house", ahead / n / 3 > 0.9 && down / n / tune::kDrops > 0.98 && lateFloor == 0, say("ahead %.0f%%, down %.1f%%, none stale", 100 * ahead / n / 3, 100 * down / n / tune::kDrops));
    check("Wheel counts, turning and battery match", wrongCounts == 0 && turn / n < 0.02 && battery / n < 0.01, say("turning off by %.4f rad/s, battery by %.4f V", turn / n, battery / n));
    check("Tells the dock's three lights apart", lights > 500 && wrongLights < lights / 5, say("%d sightings, %d a moment late", lights, wrongLights));
    check("Every turn on the sensor bus is handed back", locksHeld == 0, "0 left over");
  }
  {
    // A TV remote: a long blink, then 32 quick ones.
    beacon::Decoder d;
    uint32_t t = 100000;
    uint8_t bits = 0;
    for (int press = 0; press < 20; press++, t += 40000) {
      d.blink(t += 9000, 9000); t += 4500;
      for (int i = 0; i < 32; i++) { d.blink(t += 560, 560); t += (i * 7 + press) % 3 ? 560 : 1690; bits |= d.read(t); }
      bits |= d.read(t + 20000);
    }
    check("Ignores a TV remote", bits == 0, "20 presses");
  }
  {
    World w(5);
    plugIn(w);
    float lo = 99, hi = 0;
    for (float a : {30.0f, 90.0f, 150.0f, 0.0f, 180.0f}) { Outputs o; o.tailOn = true; o.tailDeg = a; hardware::write(o); lo = std::fmin(lo, fake::tailPulseMs()); hi = std::fmax(hi, fake::tailPulseMs()); }
    Outputs rest; hardware::write(rest);
    check("Tail servo gets sensible pulses, then rests", lo > 1.1f && hi < 1.9f && fake::tailPulseMs() == 0, say("%.2f to %.2f ms", lo, hi));
    Outputs go; go.motorLeft = go.motorRight = 1; hardware::write(go);
    Outputs now; fake::wheelsFromPins(now);
    hardware::deadManTick(millis() - 300);
    Outputs after; fake::wheelsFromPins(after);
    check("Motors cut if the brain freezes", now.motorLeft > 0.99f && after.motorLeft == 0 && after.motorRight == 0, "after a quarter of a second");
  }
  {
    // The whole toy: real drivers and real brain, let loose in real-sized houses.
    int fell = 0, home = 0, met = 0, swats = 0;
    const int n = 24 * scale;
    for (int s = 1; s <= n; s++) {
      World w(s * 977);
      plugIn(w);
      for (int i = 0; i < 600 && !w.fell; i++) w.step(1);
      met += w.brain.rounds() > 0;
      swats += w.cat.swats;
      w.battery = 0.08f;
      for (int i = 0; i < 600 && !w.fell && !w.parked; i++) w.step(1);
      for (int i = 0; i < 30 || (i < 60 && !w.parked); i++) w.step(1);     // and does it stay there?
      home += w.parked;
      fell += w.fell;
    }
    check("Whole toy, ten minutes of play and then home", fell == 0 && home * 100 >= n * 85 && met * 10 >= n * 6, say("%d houses: %d fell, %d met the cat, %d swats, %d got home", n, fell, met, swats, home));
  }
  {
    World w(12);
    plugIn(w);
    char line[kReportSize];
    int longest = 0;
    bool ok = true;
    for (int i = 0; i < 240; i++) {
      w.step(1);
      const int len = report(w.brain, seen, line, sizeof line);
      longest = len > longest ? len : longest;
      ok = ok && len > 0 && line[0] == '{' && line[len - 1] == '}';
    }
    check("Phone report always fits in one Bluetooth message", ok && longest < 512, say("longest %d of %d letters", longest, kReportSize));
    printf("      %s\n", line);
  }
  printf("\n%s\n", failed ? "Something failed." : "Everything passed.");
  if (argc > 2 && *argv[2]) {
    if (FILE* f = fopen(argv[2], "w")) {
      fprintf(f, "\n## The driver code, on a pretend circuit board\n\nThe real `hardware.cpp`, `shared_bus.h` and `pins.h`, wired up the way the wiring guide says.\n\n| | What | Result |\n|---|---|---|\n%s", results.c_str());
      fclose(f);
    }
  }
  return failed ? 1 : 0;
}
