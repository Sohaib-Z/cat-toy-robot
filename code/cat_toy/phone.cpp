// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "phone.h"
#include <Arduino.h>
#include <sys/time.h>
#include <time.h>
#include "settings.h"

namespace {
phone::Shared news;
SemaphoreHandle_t newsLock;
volatile bool stopped = false, beep = false;

bool isQuietHour() {
  const time_t now = time(nullptr);
  if (now < 1700000000) return false;                       // it doesn't know the time yet
  struct tm t;
  localtime_r(&now, &t);
  return QUIET_FROM < QUIET_TO ? t.tm_hour >= QUIET_FROM && t.tm_hour < QUIET_TO : t.tm_hour >= QUIET_FROM || t.tm_hour < QUIET_TO;
}
}  // namespace

void phone::begin() {
  setenv("TZ", TIME_ZONE, 1);
  tzset();
  newsLock = xSemaphoreCreateMutex();
#if CONNECT != OFFLINE
  // Core 0 has the radio. The brain runs on core 1.
  xTaskCreatePinnedToCore([](void*) { radioBegin(); for (;;) { radioTick(); delay(5); } }, "radio", 8192, nullptr, 1, nullptr, 0);
#endif
}

void phone::update(Brain& brain, Inputs& in, Outputs& out) {
  in.askedToStop = stopped;                                 // the brain sees these on its next step
  static uint32_t lastNews = 0, lastMap = 0, lastClock = 0;
  if (in.ms - lastClock > 5000) { lastClock = in.ms; in.quietHours = isQuietHour(); }
  if (beep) { beep = false; out.sound = Sound::Hello; }
#if CONNECT != OFFLINE
  if (in.ms - lastNews < 300 || xSemaphoreTake(newsLock, 0) != pdTRUE) return;   // busy: try again next time
  lastNews = in.ms;
  report(brain, in, news.report, kReportSize);
  if (in.ms - lastMap > 2000) {
    lastMap = in.ms;
    for (int r = 0; r < HouseMemory::kSize; r++)
      for (int c = 0; c < HouseMemory::kSize; c++) news.map[r * HouseMemory::kSize + c] = (int8_t)brain.memory().at(c, r);
    for (int r = 0; r < HouseMemory::kCoarse; r++)
      for (int c = 0; c < HouseMemory::kCoarse; c++) news.cat[r * HouseMemory::kCoarse + c] = (uint8_t)(brain.memory().catHere(c, r) * 255);
  }
  xSemaphoreGive(newsLock);
#else
  (void)brain; (void)lastNews; (void)lastMap;
#endif
}

void phone::copy(Shared& to) {
  xSemaphoreTake(newsLock, portMAX_DELAY);
  to = news;
  xSemaphoreGive(newsLock);
}

bool phone::obey(const char* c) {
  if (!strcmp(c, "stop")) stopped = true;
  else if (!strcmp(c, "play")) stopped = false;
  else if (!strcmp(c, "beep")) beep = true;
  else if (!strncmp(c, "time ", 5)) {                       // so it knows when it's night
    const long t = atol(c + 5);
    if (t < 1700000000) return false;
    const timeval tv = {(time_t)t, 0};
    settimeofday(&tv, nullptr);
  } else return false;
  return true;
}
