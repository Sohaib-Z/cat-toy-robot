// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// A pretend circuit board, wired up exactly the way guide/wiring.md says.
//
// The files in this folder have the same names as the real Arduino libraries, but they
// talk to the pretend house instead of real chips. That lets the tests run the toy's
// real hardware.cpp and shared_bus.h, and catch a swapped wire or a wrong sign before
// anyone burns their fingers.
#pragma once
#include "../world.h"

namespace fake {
void plugInto(World* w);        // from now on the pins belong to this toy
void moveWires();               // sensors and wheels -> pins. Call after every world step
void wheelsFromPins(Outputs& out);
float tailPulseMs();            // 0 when the servo is resting
extern bool conflict;           // two sensors answered at the same address
extern int silentEye;           // this distance sensor is broken (-1 for none)
extern bool silentMotion;
}  // namespace fake
