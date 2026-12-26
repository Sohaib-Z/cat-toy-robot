// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The roaming cat toy. Main program for the ESP32-S3-DevKitC-1.
//
// Fifty times a second: read the sensors, let the brain think, move. That's all
// this file does. The clever parts are in src/brain, and they are the very same
// files the simulator tests and the website run.
//
//   pins.h       which wire goes where
//   settings.h   Wi-Fi or Bluetooth, volume, quiet hours
//   hardware.*   the sensors, motors, sound and tail
//   phone*.*     the phone page
//   storage.*    remembering things after a restart
//
// First time? Open Tools > Serial Monitor at 115200 and send "test".
#include <Arduino.h>
#include <esp_random.h>
#include <esp_timer.h>
#include "bench_test.h"
#include "hardware.h"
#include "phone.h"
#include "storage.h"

SET_LOOP_TASK_STACK_SIZE(16 * 1024);

static Brain* brain;
static Inputs in;
static Outputs out;
static volatile uint32_t lastStep = 0;

// A little loop of its own for one job. Higher priority numbers go first.
static void startLoop(void (*tick)(), const char* name, int stack, int priority, int core) {
  xTaskCreatePinnedToCore([](void* f) { for (;;) ((void (*)())f)(); }, name, stack, (void*)tick, priority, nullptr, core);
}

void setup() {
  Serial.begin(115200);
  const hardware::Report r = hardware::begin();
  delay(300);
  Serial.println("\nCat toy says hello!");
  bench::print(r);

  brain = new Brain(esp_random());
  if (storage::begin() && storage::load(*brain)) Serial.println("It remembers your cat.");
  else Serial.println("Nothing learned yet. Let's go play!");

  startLoop([] { hardware::motionTick(); delay(5); }, "motion", 4096, 4, 1);
  startLoop([] { hardware::heatTick(); }, "heat", 8192, 1, 0);
  startLoop([] { hardware::soundTick(); }, "sound", 4096, 2, 0);

  // If the brain ever freezes, this cuts the motors. If it stays frozen, the chip restarts.
  lastStep = millis();
  static esp_timer_handle_t deadMan;
  esp_timer_create_args_t args = {};
  args.callback = [](void*) { hardware::deadManTick(lastStep); };
  args.name = "dead man";
  esp_timer_create(&args, &deadMan);
  esp_timer_start_periodic(deadMan, 50 * 1000);
  enableLoopWDT();

  phone::begin();
}

static void saveWhenStill() {
  static uint32_t lastSave = 0, stillSince = 0;
  static uint32_t parked = 0;
  static bool news = false;
  news |= brain->learnedSomething();
  if (out.motorLeft != 0 || out.motorRight != 0) stillSince = in.ms;
  const bool justParked = brain->timesParked() != parked;
  if (in.ms - stillSince < 300 || !(justParked || (news && in.ms - lastSave > 180000))) return;
  parked = brain->timesParked();
  news = false;
  lastSave = in.ms;
  storage::save(*brain);
}

void loop() {
  static TickType_t next = xTaskGetTickCount();
  if (bench::running()) { lastStep = millis(); bench::tick(in); return; }

  hardware::read(in);
  brain->step(in, out);
  phone::update(*brain, in, out);
  hardware::write(out);
  lastStep = millis();
  saveWhenStill();

  if (xTaskDelayUntil(&next, pdMS_TO_TICKS(20)) == pdFALSE) next = xTaskGetTickCount();   // it was late, don't try to catch up
}
