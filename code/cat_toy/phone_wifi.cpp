// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The Wi-Fi version: a web page at http://cat-toy.local that only your own network
// can open, with a password. If it can't find your Wi-Fi it makes its own hotspot.
#include "settings.h"
#if CONNECT == WIFI
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include "phone.h"
#include "page.h"
#if !__has_include("secrets.h")
#error "Copy secrets.example.h, call the copy secrets.h, and fill it in. Or set CONNECT to OFFLINE in settings.h"
#endif
#include "secrets.h"

namespace {
constexpr bool same(const char* a, const char* b) { return *a == *b && (!*a || same(a + 1, b + 1)); }
static_assert(sizeof(PAGE_PASSWORD) > 8, "PAGE_PASSWORD in secrets.h needs at least 8 characters");
static_assert(!same(PAGE_PASSWORD, "change-me-please"), "Pick your own PAGE_PASSWORD in secrets.h. Everyone on GitHub can see this one");
WebServer server(80);
phone::Shared now;                       // only this loop touches it

bool allowed() {
  if (server.authenticate("cat", PAGE_PASSWORD)) return true;
  server.requestAuthentication(DIGEST_AUTH, "Cat toy");
  return false;
}

void sendNews() {
  if (!allowed()) return;
  phone::copy(now);
  server.send(200, "application/json", now.report);
}
void sendMap() {                        // 4096 map squares, then 256 "cat likes it here" squares
  if (!allowed()) return;
  phone::copy(now);
  server.setContentLength(sizeof now.map + sizeof now.cat);
  server.send(200, "application/octet-stream", "");
  server.sendContent((const char*)now.map, sizeof now.map);
  server.sendContent((const char*)now.cat, sizeof now.cat);
}
void takeCommand() {
  if (!allowed()) return;
  // Another website open in your browser can't add this header, so it can't boss the toy about.
  if (server.header("X-Cat-Toy") != "1") { server.send(403, "text/plain", "no"); return; }
  const bool ok = phone::obey(server.arg("plain").c_str());
  server.send(ok ? 200 : 400, "text/plain", ok ? "ok" : "what?");
}
}  // namespace

void phone::radioBegin() {
  WiFi.setHostname("cat-toy");
  bool home = false;
  if (sizeof(WIFI_NAME) > 1) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
    home = WiFi.waitForConnectResult(20000) == WL_CONNECTED;
  }
  if (home) {
    WiFi.setAutoReconnect(true);
    configTzTime(TIME_ZONE, "pool.ntp.org");
    Serial.printf("On your Wi-Fi: http://%s or http://cat-toy.local\n", WiFi.localIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("Cat toy", PAGE_PASSWORD);
    Serial.printf("Made its own hotspot, \"Cat toy\". Join it, then open http://%s\n", WiFi.softAPIP().toString().c_str());
  }
  MDNS.begin("cat-toy");

  static const char* headers[] = {"X-Cat-Toy"};
  server.collectHeaders(headers, 1);
  server.on("/", HTTP_GET, [] { if (allowed()) server.send_P(200, "text/html", PAGE); });
  server.on("/news", HTTP_GET, sendNews);
  server.on("/map", HTTP_GET, sendMap);
  server.on("/do", HTTP_POST, takeCommand);
  server.begin();

  // New programs over Wi-Fi, so you don't have to open the shell. Same password.
  ArduinoOTA.setHostname("cat-toy");
  ArduinoOTA.setPassword(PAGE_PASSWORD);
  ArduinoOTA.onStart([] { phone::obey("stop"); });
  ArduinoOTA.begin();
}

void phone::radioTick() {
  server.handleClient();
  ArduinoOTA.handle();
}
#endif
