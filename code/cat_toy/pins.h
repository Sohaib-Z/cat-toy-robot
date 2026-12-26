// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Which wire goes to which pin on the toy's main board (ESP32-S3-DevKitC-1).
// It matches guide/wiring.md. If you move a wire, change it in both places.
//
// Careful with left and right! The wiring guide says them the way you see them when
// you FACE the toy. The program uses the TOY'S OWN left and right, as if you were
// sitting in it. They are opposites, so this file is where they get swapped.
#pragma once

// Shared sensor bus: heat sensor, motion sensor and all eight distance sensors
constexpr int PIN_SDA = 8;
constexpr int PIN_SCL = 9;

// Motors, through the DRV8833. AIN is the motor you see on the right = its own left.
constexpr int PIN_LEFT_MOTOR_1  = 10;   // AIN1
constexpr int PIN_LEFT_MOTOR_2  = 11;   // AIN2
constexpr int PIN_RIGHT_MOTOR_1 = 12;   // BIN1
constexpr int PIN_RIGHT_MOTOR_2 = 13;   // BIN2

// Wheel counters. Two signals each, so the direction is known too.
constexpr int PIN_LEFT_COUNT_1  = 42;
constexpr int PIN_LEFT_COUNT_2  = 41;
constexpr int PIN_RIGHT_COUNT_1 = 40;
constexpr int PIN_RIGHT_COUNT_2 = 39;

// Wake wires (XSHUT) of the distance sensors. The one under the middle of the face has
// none: it's always awake, so it gets its own address first, before the others wake up.
constexpr int PIN_WAKE_FRONT_LEFT       = 6;    // you see it on the right
constexpr int PIN_WAKE_FRONT_MIDDLE     = 5;
constexpr int PIN_WAKE_FRONT_RIGHT      = 7;    // you see it on the left
constexpr int PIN_WAKE_DROP_FRONT_LEFT  = 4;
constexpr int PIN_WAKE_DROP_FRONT_RIGHT = 15;
constexpr int PIN_WAKE_DROP_REAR_LEFT   = 38;
constexpr int PIN_WAKE_DROP_REAR_RIGHT  = 48;

constexpr int PIN_TAIL_SERVO = 14;

// Sound amplifier (MAX98357)
constexpr int PIN_SOUND_BCLK = 47;
constexpr int PIN_SOUND_LRC  = 21;
constexpr int PIN_SOUND_DIN  = 3;

// Dock finders (TSOP38238)
constexpr int PIN_FINDER_LEFT   = 17;   // you see it on the right
constexpr int PIN_FINDER_MIDDLE = 16;
constexpr int PIN_FINDER_RIGHT  = 18;   // you see it on the left

// Voltage gauges. Two equal resistors halve each voltage, so the code doubles it.
constexpr int PIN_BATTERY_GAUGE = 1;
constexpr int PIN_COIL_GAUGE    = 2;
