// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The charging dock's lights. Main program for the ESP32-C3 Super Mini.
//
// It blinks three invisible lights, one after the other, forever. The toy steers by
// them. The charging pad has its own power and doesn't need this program at all.
//
// beacon.h is a copy of the one in cat_toy/src/brain. The two have to match.
#include <Arduino.h>
#include "beacon.h"

// Left and right as you see them when you face the dock
constexpr int PIN_LEFT_LIGHT = 4;      // left eye
constexpr int PIN_CENTRE_LIGHT = 6;    // nose
constexpr int PIN_RIGHT_LIGHT = 5;     // right eye
constexpr int LIGHT[3] = {PIN_LEFT_LIGHT, PIN_CENTRE_LIGHT, PIN_RIGHT_LIGHT};

constexpr int kBits = 8;
// How bright, out of 255. Dimmer than you'd think: bright light bounces off the walls,
// and then the toy sees docks that aren't there. If it can't find the dock from across
// the room, try 8. If it keeps driving at a wall opposite the dock, try 3.
constexpr int kBrightness = 4;

void setup() {
  for (int pin : LIGHT) { ledcAttach(pin, beacon::kCarrierHz, kBits); ledcWrite(pin, 0); }
}

void loop() {
  for (int i = 0; i < 3; i++) {
    ledcWrite(LIGHT[i], kBrightness);
    delayMicroseconds(beacon::kBlinkUs[i]);
    ledcWrite(LIGHT[i], 0);
    delayMicroseconds(beacon::kGapUs);
  }
  delay(beacon::kRestUs / 1000);
}
