#include <WiFi.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <time.h>
#include "esp_sntp.h"
#include "wifitime.h"
#include "webctl.h"
#include "softclock.h"
#include "settings.h"

enum State { WS_OFF, WS_CONNECTING, WS_SYNCING, WS_DONE, WS_FAIL };
static State st = WS_OFF;
static uint32_t t0 = 0;
static bool apOn = false, mdnsOn = false;
static char ssid[33] = "", pass[65] = "", status[40] = "Not connected", webInfo[200];

static const char *AP_NAME = "RetroStation", *AP_PASS = "retro1234";

static void loadCreds() {
  Preferences p;
  if (!p.begin("rs_wifi", false)) return;
  String s = p.getString("ssid", ""), w = p.getString("pass", "");
  strlcpy(ssid, s.c_str(), sizeof(ssid));
  strlcpy(pass, w.c_str(), sizeof(pass));
  p.end();
}
static void wifiOff() { WiFi.disconnect(true, false); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); apOn = false; }

// Phone control: our own hotspot is always on, and we also join the saved Wi-Fi when there is one,
// so the phone can use either (hotspot: 192.168.4.1, home network: the IP shown in Settings).
static void startWeb() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_NAME, AP_PASS);
  apOn = true;
  webctl_start();
}

bool wifitime_has_creds() { return ssid[0] != 0; }
const char *wifitime_saved_ssid() { return ssid; }
bool wifitime_busy() { return st == WS_CONNECTING || st == WS_SYNCING; }
const char *wifitime_status() { return status; }

const char *wifitime_web_info() {
  if (!webctl_running()) return "Starting...";
  String ap = WiFi.softAPIP().toString();
  if (WiFi.status() == WL_CONNECTED)
    snprintf(webInfo, sizeof(webInfo), "Hotspot: join %s (pass %s), open http://%s\nSame Wi-Fi: http://%s  or  retrostation.local",
             AP_NAME, AP_PASS, ap.c_str(), WiFi.localIP().toString().c_str());
  else
    snprintf(webInfo, sizeof(webInfo), "Hotspot: join %s (pass %s), open http://%s\nNot on a Wi-Fi network yet (add one under Clock & Wi-Fi)",
             AP_NAME, AP_PASS, ap.c_str());
  return webInfo;
}

void wifitime_set_creds(const char *s, const char *p) {
  strlcpy(ssid, s, sizeof(ssid));
  strlcpy(pass, p, sizeof(pass));
  Preferences pr;
  if (pr.begin("rs_wifi", false)) { pr.putString("ssid", ssid); pr.putString("pass", pass); pr.end(); }
}

void wifitime_sync_now() {
  if (!ssid[0]) { st = WS_FAIL; strcpy(status, "No Wi-Fi saved"); return; }
  if (wifitime_busy()) return;
  WiFi.mode(apOn ? WIFI_AP_STA : WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, pass);
  st = WS_CONNECTING; t0 = millis();
  strcpy(status, "Connecting...");
}

void wifitime_apply_web(bool on) {
  if (on) {
    if (webctl_running()) return;
    startWeb();
    if (ssid[0] && !wifitime_busy()) wifitime_sync_now();
  } else {
    webctl_stop();
    if (mdnsOn) { MDNS.end(); mdnsOn = false; }
    if (!wifitime_busy()) wifiOff();
    apOn = false;
  }
}

void wifitime_begin() {
  loadCreds();
  if (settings().web) {
    startWeb();
    if (ssid[0]) wifitime_sync_now();
  } else if (ssid[0] && settings().autoTime) wifitime_sync_now();
}

static void staFinished(bool timeOk) {
  if (timeOk) {
    softclock_save();
    struct tm t; softclock_get(t);
    snprintf(status, sizeof(status), "Time synced %02d:%02d", t.tm_hour, t.tm_min);
  }
  st = timeOk ? WS_DONE : WS_FAIL;
  if (!settings().web) wifiOff();                  // plain auto-time: Wi-Fi off again to save RAM
}

void wifitime_loop() {
  if (st == WS_CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
      configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
      st = WS_SYNCING; t0 = millis();
      strcpy(status, "Getting time...");
    } else if (millis() - t0 > 20000) {
      strcpy(status, "Could not connect");
      st = WS_FAIL;
      if (!settings().web) wifiOff(); else WiFi.disconnect(false, false);   // keep the hotspot, stop retrying
    }
  } else if (st == WS_SYNCING) {
    bool ok = sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED;
    if (ok) staFinished(true);
    else if (millis() - t0 > 15000) { strcpy(status, "Time sync failed"); staFinished(false); }
  }
  if (settings().web && webctl_running() && !mdnsOn && WiFi.status() == WL_CONNECTED) {
    if (MDNS.begin("retrostation")) { MDNS.addService("http", "tcp", 80); mdnsOn = true; }
  }
}

int wifitime_scan(char *out, size_t n) {
  out[0] = 0;
  bool keep = webctl_running();
  WiFi.mode(keep ? WIFI_AP_STA : WIFI_STA);
  if (!keep) WiFi.disconnect();
  int found = WiFi.scanNetworks(false, false);
  int count = 0;
  size_t len = 0;
  for (int i = 0; i < found && count < 12; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0 || strstr(out, s.c_str())) continue;     // skip hidden / duplicates
    len += snprintf(out + len, n - len, count ? "\n%s" : "%s", s.c_str());
    count++;
    if (len + 36 >= n) break;
  }
  WiFi.scanDelete();
  if (!keep) wifiOff();
  return count;
}
