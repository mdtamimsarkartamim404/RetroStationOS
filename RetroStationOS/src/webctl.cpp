#include <WebServer.h>
#include "webctl.h"
#include "webpage.h"
#include "game_manager.h"
#include "settings.h"
#include "profile.h"
#include "gfx.h"

static WebServer server(80);
static bool running = false, uiDirty = false, routes = false;

static void sendState() {
  String j;
  j.reserve(2200);
  j += "{\"games\":[";
  for (size_t i = 0; i < GameManager::count(); i++) {
    const GameInfo &g = GameManager::info(i);
    if (i) j += ",";
    j += "[\""; j += g.id; j += "\",\""; j += g.name; j += "\",\""; j += g.category; j += "\"]";
  }
  j += "],\"run\":\""; j += GameManager::runningId(); j += "\"";
  j += ",\"diff\":" + String(settings().diff) + ",\"theme\":" + String(settings().theme) + ",\"accent\":" + String(settings().accent);
  j += ",\"bright\":" + String(settings().bright) + ",\"h12\":" + String(settings().h12);
  j += ",\"lvl\":" + String(profile_level()) + ",\"xp\":" + String(profile().xp) + ",\"themes\":[";
  for (int i = 0; i < theme_count(); i++) { if (i) j += ","; j += "\""; j += theme_at(i).name; j += "\""; }
  j += "]}";
  server.send(200, "application/json", j);
}

static void setupRoutes() {
  if (routes) return;
  routes = true;
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PHONE_PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/launch", HTTP_GET, []() { GameManager::requestLaunch(server.arg("i").toInt()); server.send(200, "text/plain", "ok"); });
  server.on("/stop", HTTP_GET, []() { GameManager::requestStop(); server.send(200, "text/plain", "ok"); });
  server.on("/t", HTTP_GET, []() {
    GameManager::remoteTouch(server.arg("s").toInt(), server.arg("x").toInt(), server.arg("y").toInt());
    server.send(200, "text/plain", "ok");
  });
  server.on("/sw", HTTP_GET, []() {
    String d = server.arg("d");
    int dir = d == "u" ? IN_UP : d == "d" ? IN_DOWN : d == "l" ? IN_LEFT : d == "r" ? IN_RIGHT : 0;
    if (dir) GameManager::remoteSwipe(dir);
    server.send(200, "text/plain", "ok");
  });
  server.on("/set", HTTP_GET, []() {
    Settings &s = settings();
    if (server.hasArg("diff")) s.diff = constrain(server.arg("diff").toInt(), 0, 2);
    if (server.hasArg("theme")) { s.theme = constrain(server.arg("theme").toInt(), 0, theme_count() - 1); uiDirty = true; }
    if (server.hasArg("accent")) { s.accent = constrain(server.arg("accent").toInt(), 0, 8); uiDirty = true; }
    if (server.hasArg("bright")) { s.bright = constrain(server.arg("bright").toInt(), 20, 255); tft.setBrightness(s.bright); }
    if (server.hasArg("h12")) s.h12 = server.arg("h12").toInt() ? 1 : 0;
    settings_save();
    server.send(200, "text/plain", "ok");
  });
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
}

void webctl_start() {
  if (running) return;
  setupRoutes();
  server.begin();
  running = true;
}
void webctl_stop() {
  if (!running) return;
  server.stop();
  running = false;
}
void webctl_loop() { if (running) server.handleClient(); }
bool webctl_running() { return running; }
bool webctl_take_ui_dirty() { bool d = uiDirty; uiDirty = false; return d; }
