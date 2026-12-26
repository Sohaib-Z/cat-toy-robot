// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Tests for the workbench, before the toy ever goes on the floor.
// Prop it up so the wheels are in the air, open the Serial Monitor at 115200, and
// send one word: test, left, right, tail, sound, heat, dock, forget, or go.
#pragma once
#include "hardware.h"

namespace bench {
void print(const hardware::Report& r);
bool running();              // true from the first command until you send "go"
void tick(Inputs& in);
}  // namespace bench
