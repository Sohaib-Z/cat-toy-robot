# Simulator results

This is the toy's real program running in pretend houses. Nobody has built the real toy yet. The pass marks are in `tests.cpp` and `board_tests.cpp`.

## The brain, in a pretend house

| | What | Result |
|---|---|---|
| ✅ | Picked up: motors go off and stay off | slowest of 20: 0.02 s |
| ✅ | Jammed wheel: power is cut | slowest of 20: 0.42 s |
| ✅ | Broken drop sensor: it refuses to drive forward | 10 houses |
| ✅ | Battery flat: it stops instead of running it down | stopped, and asks for help |
| ✅ | Loose beside open stairs for 90 seconds | 0 of 997 fell, 1257 edges avoided |
| ✅ | Low battery: drives home and parks on the pad | 96 of 100 homes, usually in 75 s |
| ✅ | Ten minutes loose in a house with stairs and a cat | 0 of 100 fell |
| ✅ | Finds the cat within ten minutes | 81 of 100, usually in 40 s |
| ✅ | Same again with twice the sensor noise | 39 of 40 homes |
| ✅ | Picks moves the cat really likes | 41% liked, against 16% when guessing |
| ✅ | Gets more play out of a lazy cat | 377 swats in 50 min, against 60 when guessing |
| ✅ | Remembers the cat after a restart, and spots damaged memory | saved, loaded, then damaged on purpose |
| ✅ | Carried to another room: its good map stays safe | 7412 of 7433 squares kept |
| ✅ | Every sound plays, and stops | six sounds |

## The driver code, on a pretend circuit board

The real `hardware.cpp`, `shared_bus.h` and `pins.h`, wired up the way the wiring guide says.

| | What | Result |
|---|---|---|
| ✅ | Finds all ten sensors, each at its own address | 3 ahead, 5 down, heat, motion |
| ✅ | Reports exactly the sensor that's broken | front right drop sensor unplugged |
| ✅ | Won't drive forward with that sensor broken | crept 2 mm in 30 s |
| ✅ | Won't drive at all without the motion sensor | moved 0 mm in 10 s |
| ✅ | Distance readings match the house | ahead 98%, down 100.0%, none stale |
| ✅ | Wheel counts, turning and battery match | turning off by 0.0001 rad/s, battery by 0.0005 V |
| ✅ | Tells the dock's three lights apart | 14821 sightings, 1286 a moment late |
| ✅ | Every turn on the sensor bus is handed back | 0 left over |
| ✅ | Ignores a TV remote | 20 presses |
| ✅ | Tail servo gets sensible pulses, then rests | 1.17 to 1.83 ms |
| ✅ | Motors cut if the brain freezes | after a quarter of a second |
| ✅ | Whole toy, ten minutes of play and then home | 24 houses: 0 fell, 18 met the cat, 1092 swats, 22 got home |
| ✅ | Phone report always fits in one Bluetooth message | longest 217 of 480 letters |

## One longer run

I also let 1,000 more toys loose in houses with open stairs, for 10 to 20 minutes each. One went down the stairs. It was sitting still, 10 cm from the edge, and the cat swatted it over. No program can stop that, so gate your stairs.
