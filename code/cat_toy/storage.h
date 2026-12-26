// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Keeps what it learned and its map of the house in flash, so they survive a restart.
#pragma once
#include "src/brain/brain.h"

namespace storage {
bool begin();
bool load(Brain& brain);     // false if there's nothing yet
void save(Brain& brain);     // takes a moment, so only call it while the motors are off
void forget();               // a new cat, or a new house
}  // namespace storage
