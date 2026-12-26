// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "storage.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <memory>

namespace {
// Writes a spare copy first and then swaps the names, so losing power half way
// through can never leave it with half a memory.
bool write(const char* name, const uint8_t* data, size_t size) {
  File f = LittleFS.open("/new", "w");
  if (!f) return false;
  const bool ok = f.write(data, size) == size;
  f.close();
  return ok && LittleFS.rename("/new", name);
}
bool read(const char* name, uint8_t* data, size_t size) {
  File f = LittleFS.open(name, "r");
  if (!f) return false;
  const bool ok = f.size() == size && f.read(data, size) == size;
  f.close();
  return ok;
}
size_t biggest() { return max(Learner::savedSize(), HouseMemory::savedSize()); }
}  // namespace

bool storage::begin() { return LittleFS.begin(true); }

bool storage::load(Brain& brain) {
  std::unique_ptr<uint8_t[]> data(new uint8_t[biggest()]);
  if (read("/map", data.get(), HouseMemory::savedSize())) brain.memory().load(data.get());
  return read("/likes", data.get(), Learner::savedSize()) && brain.learner().load(data.get());
}

void storage::save(Brain& brain) {
  std::unique_ptr<uint8_t[]> data(new uint8_t[biggest()]);
  brain.learner().save(data.get());
  write("/likes", data.get(), Learner::savedSize());
  brain.memory().save(data.get());
  write("/map", data.get(), HouseMemory::savedSize());
}

void storage::forget() { LittleFS.remove("/likes"); LittleFS.remove("/map"); }
