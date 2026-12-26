// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// How the toy talks to your phone: Wi-Fi, Bluetooth or not at all (see settings.h).
//
// This runs in its own loop on the other half of the chip. The brain never waits for
// it, so a slow phone can't make the toy miss a ledge.
#pragma once
#include "src/brain/report.h"

namespace phone {
void begin();
void update(Brain& brain, Inputs& in, Outputs& out);   // called by the main loop, very quick

// Used by the Wi-Fi and Bluetooth files
struct Shared {
  char report[kReportSize] = "{}";
  int8_t map[HouseMemory::kSize * HouseMemory::kSize] = {0};
  uint8_t cat[HouseMemory::kCoarse * HouseMemory::kCoarse] = {0};
};
void copy(Shared& to);                 // a safe copy of the latest news
bool obey(const char* command);        // "stop", "play", "beep" or "time 1790000000"
void radioBegin();                     // each radio file has its own of these two
void radioTick();
}  // namespace phone
