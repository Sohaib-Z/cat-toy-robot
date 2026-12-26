// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Everything that touches a wire. It turns the real sensors into Inputs for the
// brain, and the brain's Outputs into motor power, sound and tail wags.
#pragma once
#include "src/brain/io.h"

namespace hardware {
struct Report { bool drop[tune::kDrops], front[3], motion, heat; bool ok() const { bool all = motion; for (bool d : drop) all = all && d; return all; } };

Report begin();                       // wakes everything up. Says what answered
void read(Inputs& in);                // the newest of everything
void write(const Outputs& out);
void motorsOff();

// Each of these runs in its own little loop, so a slow one never holds up driving.
void motionTick();                    // every 5 ms: knocks and turning
void heatTick();                      // the heat sensor, about 4 pictures a second
void soundTick();                     // keeps the speaker fed
void deadManTick(uint32_t lastStepMs);// motors off if the brain ever freezes
}  // namespace hardware
