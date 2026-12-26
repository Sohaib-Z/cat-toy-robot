// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "bench_test.h"
#include <Arduino.h>
#include "src/brain/wheels.h"
#include "storage.h"

namespace {
enum class Job { None, Watch, Left, Right, Tail, Sound, Heat, Dock } job = Job::None;
bool active = false;
uint32_t since = 0, lastPrint = 0;
int32_t startLeft = 0, startRight = 0;
int soundNumber = 0;

const char* yes(bool ok) { return ok ? "ok" : "NOT FOUND"; }

void listen() {
  static char word[16];
  static int n = 0;
  while (Serial.available()) {
    const char c = (char)Serial.read();
    if (c != '\n' && c != '\r') { if (n < 15) word[n++] = c; continue; }
    if (!n) continue;
    word[n] = 0;
    n = 0;
    active = true;
    since = millis();
    lastPrint = 0;
    hardware::motorsOff();
    if (!strcmp(word, "test")) job = Job::Watch;
    else if (!strcmp(word, "left")) job = Job::Left;
    else if (!strcmp(word, "right")) job = Job::Right;
    else if (!strcmp(word, "tail")) job = Job::Tail;
    else if (!strcmp(word, "sound")) { job = Job::Sound; soundNumber = 0; }
    else if (!strcmp(word, "heat")) job = Job::Heat;
    else if (!strcmp(word, "dock")) job = Job::Dock;
    else if (!strcmp(word, "forget")) { storage::forget(); job = Job::None; Serial.println("Forgotten. Restart it now, before it saves again."); }
    else if (!strcmp(word, "go")) { active = false; job = Job::None; Serial.println("Off it goes!"); }
    else { job = Job::None; Serial.println("Try: test, left, right, tail, sound, heat, dock, forget, go"); }
  }
}
}  // namespace

void bench::print(const hardware::Report& r) {
  Serial.printf("Looking ahead:  left %s, middle %s, right %s\n", yes(r.front[0]), yes(r.front[1]), yes(r.front[2]));
  Serial.printf("Looking down:   front left %s, front right %s, front middle %s, rear left %s, rear right %s\n", yes(r.drop[kDropFrontLeft]),
                yes(r.drop[kDropFrontRight]), yes(r.drop[kDropFrontMiddle]), yes(r.drop[kDropRearLeft]), yes(r.drop[kDropRearRight]));
  Serial.printf("Motion sensor:  %s\nHeat sensor:    %s\n", yes(r.motion), yes(r.heat));
  if (!r.ok()) Serial.println("It won't drive until every drop sensor and the motion sensor answer. Check those wires.");
}

bool bench::running() { listen(); return active; }

void bench::tick(Inputs& in) {
  static float hottest = 0;
  static int hotCol = 0, hotRow = 0;
  hardware::read(in);
  if (in.heat) {
    hottest = -99;
    for (int i = 0; i < tune::kHeatCols * tune::kHeatRows; i++)
      if (in.heat[i] > hottest) { hottest = in.heat[i]; hotCol = i % tune::kHeatCols; hotRow = i / tune::kHeatCols; }
  }
  Outputs out;
  const uint32_t t = in.ms - since;
  if (lastPrint == 0) { startLeft = in.countLeft; startRight = in.countRight; }
  if (job == Job::Left || job == Job::Right) {
    if (t < 1500) (job == Job::Left ? out.motorLeft : out.motorRight) = 0.35f;
  }
  if (job == Job::Tail) { out.tailOn = t < 5000; out.tailDeg = 90 + 35 * sinf(t * 0.006f); }
  if (job == Job::Sound && soundNumber < 6 && t > (uint32_t)soundNumber * 1200) out.sound = (Sound)++soundNumber;
  hardware::write(out);

  if (lastPrint == 0 || in.ms - lastPrint > 500) {
    lastPrint = in.ms ? in.ms : 1;
    switch (job) {
      case Job::Watch:
        Serial.printf("ahead %4.0f %4.0f %4.0f | down FL %3.0f FM %3.0f FR %3.0f RL %3.0f RR %3.0f | up %.2f turn %5.2f | battery %.2f V coil %.2f V | counts %ld %ld\n",
                      in.front[0], in.front[1], in.front[2], in.drop[kDropFrontLeft], in.drop[kDropFrontMiddle], in.drop[kDropFrontRight],
                      in.drop[kDropRearLeft], in.drop[kDropRearRight], in.accel[2], in.gyroZ, in.batteryV, in.coilV,
                      (long)in.countLeft, (long)in.countRight);
        break;
      case Job::Left:
      case Job::Right:
        if (t > 1500 && t < 2200)
          Serial.printf("Its own %s wheel should have rolled forward. Counts: left %ld, right %ld. Only that one should have gone up, and the number should be positive.\n",
                        job == Job::Left ? "LEFT" : "RIGHT", (long)(in.countLeft - startLeft), (long)(in.countRight - startRight));
        break;
      case Job::Heat: Serial.printf("Warmest spot %.1f C, on ITS %s, %s half. Try it with your hand\n", hottest, hotCol < 16 ? "LEFT" : "RIGHT", hotRow < 12 ? "top" : "bottom"); break;
      case Job::Dock: Serial.printf("Finders see (1 left light, 2 centre, 4 right): left %d, middle %d, right %d\n", in.beacon[0], in.beacon[1], in.beacon[2]); break;
      default: break;
    }
  }
  delay(20);
}
