#include <Preferences.h>
#include <sys/time.h>
#include <string.h>
#include "softclock.h"
#include "settings.h"

// The system clock always holds real UTC. The local time shown = UTC + the time zone from Settings.
static uint32_t lastSave = 0;
static int tzSec() { return settings().tz * 1800; }

static time_t buildTimeLocal() {
  static const char *M = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mon[4] = {0};
  int d = 1, y = 2026, h = 0, mi = 0, s = 0;
  sscanf(__DATE__, "%3s %d %d", mon, &d, &y);
  sscanf(__TIME__, "%d:%d:%d", &h, &mi, &s);
  const char *p = strstr(M, mon);
  struct tm t = {};
  t.tm_year = y - 1900; t.tm_mon = p ? (p - M) / 3 : 0; t.tm_mday = d;
  t.tm_hour = h; t.tm_min = mi; t.tm_sec = s;
  return mktime(&t);                   // TZ is UTC0, so this is "fields as if UTC"
}

void softclock_save() {
  Preferences p;
  if (p.begin("rs_clock", false)) { p.putUInt("ep", (uint32_t)time(nullptr)); p.end(); }
  lastSave = millis();
}

void softclock_begin() {
  setenv("TZ", "UTC0", 1); tzset();
  uint32_t ep = 0;
  Preferences p;
  if (p.begin("rs_clock", false)) { ep = p.getUInt("ep", 0); p.end(); }
  time_t b = buildTimeLocal() - tzSec();   // first boot: assume the build time was local time
  if ((time_t)ep < b) ep = (uint32_t)b;
  struct timeval tv = {(time_t)ep, 0};
  settimeofday(&tv, nullptr);
  lastSave = millis();
}

void softclock_loop() {
  if (millis() - lastSave >= 300000UL) softclock_save();
}

bool softclock_get(struct tm &t) {
  time_t now = time(nullptr) + tzSec();
  gmtime_r(&now, &t);
  return true;
}

void softclock_set(int year, int mon, int day, int hour, int min) {
  struct tm t = {};
  t.tm_year = year - 1900; t.tm_mon = mon - 1; t.tm_mday = day; t.tm_hour = hour; t.tm_min = min;
  time_t ep = mktime(&t) - tzSec();
  struct timeval tv = {ep, 0};
  settimeofday(&tv, nullptr);
  softclock_save();
}
