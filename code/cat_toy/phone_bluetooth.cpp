// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The Bluetooth version. Open the remote page from the project's website in Chrome or
// Edge, press Connect and pick the toy. Your phone asks for the PIN from secrets.h once.
#include "settings.h"
#if CONNECT == BLUETOOTH
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <BLEServer.h>
#include "phone.h"
#if !__has_include("secrets.h")
#error "Copy secrets.example.h, call the copy secrets.h, and fill it in. Or set CONNECT to OFFLINE in settings.h"
#endif
#include "secrets.h"

static_assert(BLUETOOTH_PIN >= 100000 && BLUETOOTH_PIN <= 999999, "BLUETOOTH_PIN in secrets.h needs six digits");
static_assert(BLUETOOTH_PIN != 123456, "Pick your own BLUETOOTH_PIN in secrets.h");

namespace {
constexpr char kService[] = "7c0b0001-6d1f-4c3a-9a55-ca7704000001";
constexpr char kNews[] = "7c0b0002-6d1f-4c3a-9a55-ca7704000001";
constexpr char kCommand[] = "7c0b0003-6d1f-4c3a-9a55-ca7704000001";

struct News : BLECharacteristicCallbacks {
  void onRead(BLECharacteristic* c) override {
    static phone::Shared now;
    phone::copy(now);
    c->setValue((uint8_t*)now.report, strlen(now.report));
  }
} onNews;
struct Command : BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override { phone::obey(c->getValue().c_str()); }
} onCommand;
struct Phone : BLEServerCallbacks {
  void onDisconnect(BLEServer*) override { BLEDevice::startAdvertising(); }   // ready for the next phone
} onPhone;
}  // namespace

void phone::radioBegin() {
  BLEDevice::init("Cat toy");
  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(&onPhone);
  BLEService* service = server->createService(kService);
  BLECharacteristic* news = service->createCharacteristic(kNews, BLECharacteristic::PROPERTY_READ);
  news->setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM);                    // only after the PIN
  news->setCallbacks(&onNews);
  BLECharacteristic* command = service->createCharacteristic(kCommand, BLECharacteristic::PROPERTY_WRITE);
  command->setAccessPermissions(ESP_GATT_PERM_WRITE_ENC_MITM);
  command->setCallbacks(&onCommand);

  static BLESecurity security;
  security.setStaticPIN(BLUETOOTH_PIN);
  security.setAuthenticationMode(ESP_LE_AUTH_REQ_SC_MITM_BOND);

  service->start();
  BLEDevice::getAdvertising()->addServiceUUID(kService);
  BLEDevice::startAdvertising();
}

void phone::radioTick() { delay(200); }   // the Bluetooth library does the rest by itself
#endif
