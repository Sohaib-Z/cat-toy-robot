// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Your choices. Everything else can stay as it is.
#pragma once

// How the toy talks to you. Pick one:
//   OFFLINE    nothing at all. The most private.
//   BLUETOOTH  a phone nearby can see how it's doing and tell it to stop or play.
//   WIFI       a web page on your home network (or on the toy's own hotspot),
//              with its map, what your cat likes, and updates without a cable.
// It never uses the internet, except to ask for the time in WIFI mode.
#define OFFLINE 0
#define BLUETOOTH 1
#define WIFI 2
#define CONNECT OFFLINE

// Sound, from 0 (silent) to 1
constexpr float VOLUME = 0.5f;

// Night time. It stays on its dock between these hours, if it knows the time.
constexpr int QUIET_FROM = 22;
constexpr int QUIET_TO = 7;
constexpr const char* TIME_ZONE = "EST5EDT,M3.2.0,M11.1.0";   // Ontario

// If a wheel turns the wrong way, or counts backwards, flip it here. No need to resolder.
constexpr bool FLIP_LEFT_MOTOR = false;
constexpr bool FLIP_RIGHT_MOTOR = false;
constexpr bool FLIP_LEFT_COUNT = false;
constexpr bool FLIP_RIGHT_COUNT = false;
// If the "heat" bench test says left when your hand is on ITS right, or upside down, flip these.
constexpr bool FLIP_HEAT_SIDEWAYS = true;
constexpr bool FLIP_HEAT_UP_DOWN = false;
