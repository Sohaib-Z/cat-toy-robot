// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// How the toy tells you how it's doing: one short line of JSON, small enough for a
// single Bluetooth read. The Wi-Fi page, the Bluetooth page and the simulator all use it.
#pragma once
#include "brain.h"

constexpr int kReportSize = 480;
int percentLeft(float batteryVolts);                                  // 0 to 100, roughly
int report(Brain& brain, const Inputs& in, char* out, int size);      // returns the length
