// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The dock's light signals. The dock and the toy both use this file.
//
// Each of the dock's three lights blinks at 38 kHz, like a TV remote, in its own
// turn and for its own length of time. The toy can't see which light it is, but it
// can time the blink. A real TV remote sends blinks much faster, so it gets ignored.
#pragma once
#include <stdint.h>
#include <string.h>

namespace beacon {
constexpr uint32_t kCarrierHz = 38000;
constexpr uint32_t kBlinkUs[3] = {700, 1150, 1600};    // left, centre, right
constexpr uint32_t kGapUs = 4000;                      // dark time between lights
constexpr uint32_t kRestUs = 5000;                     // extra dark time after all three

// One of these for each finder. The times come from an interrupt.
class Decoder {
 public:
  void blink(uint32_t endUs, uint32_t lengthUs) {      // a blink just ended
    const int which = lengthUs < 480 ? -1 : lengthUs < 925 ? 0 : lengthUs < 1375 ? 1 : lengthUs < 1900 ? 2 : -1;
    if (endUs - lastEnd_ < 2500) tooFast_ = endUs;     // a remote control, not the dock
    lastEnd_ = endUs;
    if (which < 0) return;
    for (int i = 3; i > 0; i--) seen_[which][i] = seen_[which][i - 1];
    seen_[which][0] = endUs ? endUs : 1;
  }
  // Bit 0 left, bit 1 centre, bit 2 right. A light counts after three blinks in a row.
  uint8_t read(uint32_t nowUs) const {
    if (tooFast_ && nowUs - tooFast_ < 150000) return 0;
    uint8_t bits = 0;
    for (int w = 0; w < 3; w++)
      if (seen_[w][2] && nowUs - seen_[w][0] < 60000 && seen_[w][0] - seen_[w][2] < 90000) bits |= (uint8_t)(1 << w);
    return bits;
  }

 private:
  uint32_t seen_[3][4] = {{0}};
  uint32_t lastEnd_ = 0, tooFast_ = 0;
};
}  // namespace beacon
