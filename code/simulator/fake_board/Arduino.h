// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>

#define IRAM_ATTR
#define DRAM_ATTR
constexpr int LOW = 0, HIGH = 1, INPUT = 0, OUTPUT = 1, INPUT_PULLUP = 2, CHANGE = 3;
constexpr double DEG_TO_RAD = 0.017453292519943295;
template <class T> T constrain(T v, T lo, T hi) { return v < lo ? lo : v > hi ? hi : v; }

uint32_t millis();
uint32_t micros();
void delay(uint32_t ms);
void pinMode(int pin, int mode);
void digitalWrite(int pin, int level);
int digitalRead(int pin);
inline int digitalPinToInterrupt(int pin) { return pin; }
void attachInterrupt(int pin, void (*f)(), int when);
void analogReadResolution(int bits);
uint32_t analogReadMilliVolts(int pin);
bool ledcAttach(int pin, uint32_t hz, int bits);
bool ledcWrite(int pin, uint32_t duty);

// Just enough of the operating system. The tests run one thing at a time, so a lock only
// has to count: a lock that isn't given back is a mistake the tests look for.
struct FakeLock { int held = 0; };
typedef FakeLock* SemaphoreHandle_t;
typedef const void* TaskHandle_t;
constexpr uint32_t portMAX_DELAY = 0xFFFFFFFFu;
inline SemaphoreHandle_t xSemaphoreCreateRecursiveMutex() { return new FakeLock(); }
extern int locksHeld;
inline int xSemaphoreTakeRecursive(SemaphoreHandle_t s, uint32_t) { s->held++; locksHeld++; return 1; }
inline int xSemaphoreGiveRecursive(SemaphoreHandle_t s) { s->held--; locksHeld--; return 1; }
extern TaskHandle_t currentTask;
inline TaskHandle_t xTaskGetCurrentTaskHandle() { return currentTask; }
struct portMUX_TYPE { int x; };
#define portMUX_INITIALIZER_UNLOCKED {0}
#define portENTER_CRITICAL(m) (void)(m)
#define portEXIT_CRITICAL(m) (void)(m)
#define portENTER_CRITICAL_ISR(m) (void)(m)
#define portEXIT_CRITICAL_ISR(m) (void)(m)
