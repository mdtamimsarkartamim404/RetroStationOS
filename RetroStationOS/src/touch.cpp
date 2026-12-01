#include <Preferences.h>
#include "touch.h"
#include "gfx.h"
#include "pins.h"

static uint8_t rot = 1;
static bool swapXY = false;
static float ax = 0, bx = 0, ay = 0, by = 0;

// ---------------- runtime config ----------------
uint8_t cfg_rotation() {
  Preferences p;
  uint8_t r = SCREEN_ROTATION;
  if (p.begin("rs_cfg", false)) { r = p.getUChar("rot", SCREEN_ROTATION); p.end(); }
  return (r == 1 || r == 3) ? r : 1;
}
void cfg_toggle_rotation() {
  Preferences p;
  uint8_t r = cfg_rotation();
  if (p.begin("rs_cfg", false)) { p.putUChar("rot", r == 1 ? 3 : 1); p.end(); }
}

// ---------------- XPT2046 bit-bang ----------------
static uint16_t xptRead(uint8_t cmd) {
  digitalWrite(PIN_TOUCH_CS, LOW);
  for (int i = 7; i >= 0; i--) {
    digitalWrite(PIN_TOUCH_MOSI, (cmd >> i) & 1);
    digitalWrite(PIN_TOUCH_CLK, HIGH);
    digitalWrite(PIN_TOUCH_CLK, LOW);
  }
  uint16_t v = 0;
  for (int i = 0; i < 16; i++) {
    digitalWrite(PIN_TOUCH_CLK, HIGH);
    v <<= 1;
    if (digitalRead(PIN_TOUCH_MISO)) v |= 1;
    digitalWrite(PIN_TOUCH_CLK, LOW);
  }
  digitalWrite(PIN_TOUCH_CS, HIGH);
  return (v >> 3) & 0x0FFF;
}

static void sort5(uint16_t *a) {
  for (int i = 1; i < 5; i++) { uint16_t k = a[i]; int j = i - 1; while (j >= 0 && a[j] > k) { a[j + 1] = a[j]; j--; } a[j + 1] = k; }
}

static bool rawRead(int &rx, int &ry) {
#if TOUCH_USE_IRQ
  if (digitalRead(PIN_TOUCH_IRQ) != LOW) return false;
#else
  int z = (int)xptRead(0xB0) + 4095 - (int)xptRead(0xC0);
  if (z < 400) return false;
#endif
  uint16_t xs[5], ys[5];
  xptRead(0xD0); xptRead(0x90);               // discard first conversions
  for (int i = 0; i < 5; i++) { xs[i] = xptRead(0xD0); ys[i] = xptRead(0x90); }
  sort5(xs); sort5(ys);
  if (xs[4] - xs[0] > 250 || ys[4] - ys[0] > 250) return false;   // noisy sample
  if (xs[2] < 80 || xs[2] > 4010 || ys[2] < 80 || ys[2] > 4010) return false;
  rx = xs[2]; ry = ys[2];
  return true;
}

// ---------------- calibration storage ----------------
static void setDefaults() {
  // Measured corners, landscape rotation 1: raw X -> screen X, raw Y -> screen Y
  const float xl = 439.5f, xr = 3568.0f, yt = 504.0f, yb = 3561.5f;
  swapXY = false;
  ax = 319.0f / (xr - xl); bx = -ax * xl;
  ay = 239.0f / (yb - yt); by = -ay * yt;
  if (rot == 3) { ax = -ax; bx = 319.0f - bx; ay = -ay; by = 239.0f - by; }   // 180 deg flipped
}
static void key(char *o, size_t n, const char *k) { snprintf(o, n, "%s%u", k, rot); }

static bool load() {
  Preferences p;
  if (!p.begin("rs_touch", false)) return false;
  char k[16];
  key(k, sizeof(k), "ok");
  bool ok = p.getBool(k, false);
  if (ok) {
    key(k, sizeof(k), "sw"); swapXY = p.getBool(k, false);
    key(k, sizeof(k), "ax"); ax = p.getFloat(k, ax);
    key(k, sizeof(k), "bx"); bx = p.getFloat(k, bx);
    key(k, sizeof(k), "ay"); ay = p.getFloat(k, ay);
    key(k, sizeof(k), "by"); by = p.getFloat(k, by);
  }
  p.end();
  return ok;
}
static void save() {
  Preferences p;
  if (!p.begin("rs_touch", false)) return;
  char k[16];
  key(k, sizeof(k), "ok"); p.putBool(k, true);
  key(k, sizeof(k), "sw"); p.putBool(k, swapXY);
  key(k, sizeof(k), "ax"); p.putFloat(k, ax);
  key(k, sizeof(k), "bx"); p.putFloat(k, bx);
  key(k, sizeof(k), "ay"); p.putFloat(k, ay);
  key(k, sizeof(k), "by"); p.putFloat(k, by);
  p.end();
}

static bool waitTap(int &rx, int &ry, uint32_t timeoutMs) {
  int a, b;
  uint32_t t0 = millis();
  while (rawRead(a, b) && millis() - t0 < 1000) delay(10);      // wait for release
  t0 = millis();
  while (!rawRead(a, b)) { if (millis() - t0 > timeoutMs) return false; delay(10); }
  long sx = 0, sy = 0; int n = 0;
  uint32_t t1 = millis();
  while (rawRead(a, b) && millis() - t1 < 600) { sx += a; sy += b; n++; delay(8); }
  if (n < 3) return waitTap(rx, ry, timeoutMs);
  rx = sx / n; ry = sy / n;
  return true;
}

static void msg(const char *l1, const char *l2) {
  tft.fillScreen(TFT_BLACK);
  tft.setFont(&lgfx::fonts::Font2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCenterString(l1, tft.width() / 2, tft.height() / 2 - 16);
  tft.drawCenterString(l2, tft.width() / 2, tft.height() / 2 + 4);
}

void touch_calibrate() {
  tft.waitDMA();
  const int M = 20, W = tft.width(), H = tft.height();
  int tx[4] = {M, W - M, M, W - M}, ty[4] = {M, M, H - M, H - M};
  int rx[4], ry[4];
  for (int i = 0; i < 4; i++) {
    tft.fillScreen(TFT_BLACK);
    tft.setFont(&lgfx::fonts::Font2);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    char b[40]; snprintf(b, sizeof(b), "Touch the cross  %d/4", i + 1);
    tft.drawCenterString(b, W / 2, H / 2 - 8);
    tft.drawLine(tx[i] - 10, ty[i], tx[i] + 10, ty[i], TFT_CYAN);
    tft.drawLine(tx[i], ty[i] - 10, tx[i], ty[i] + 10, TFT_CYAN);
    tft.drawCircle(tx[i], ty[i], 6, TFT_CYAN);
    if (!waitTap(rx[i], ry[i], i == 0 ? 20000 : 30000)) {
      setDefaults();
      msg("No touch detected", "Using default calibration");
      delay(1500);
      return;
    }
  }
  swapXY = abs(ry[1] - ry[0]) > abs(rx[1] - rx[0]);
  float a[4], b[4];
  for (int i = 0; i < 4; i++) { a[i] = swapXY ? ry[i] : rx[i]; b[i] = swapXY ? rx[i] : ry[i]; }
  float xl = (a[0] + a[2]) / 2, xr = (a[1] + a[3]) / 2;
  float yt = (b[0] + b[1]) / 2, yb = (b[2] + b[3]) / 2;
  if (fabsf(xr - xl) < 500 || fabsf(yb - yt) < 500) {
    setDefaults();
    msg("Calibration failed", "Using default calibration");
    delay(1500);
    return;
  }
  ax = (W - 2 * M) / (xr - xl); bx = M - ax * xl;
  ay = (H - 2 * M) / (yb - yt); by = M - ay * yt;
  save();
  Serial.printf("Touch cal rot%u: swap=%d ax=%.4f bx=%.1f ay=%.4f by=%.1f\n", rot, swapXY, ax, bx, ay, by);
  msg("Calibration saved", "");
  delay(800);
}

void touch_begin(uint8_t rotation) {
  rot = rotation;
  pinMode(PIN_TOUCH_CS, OUTPUT);   digitalWrite(PIN_TOUCH_CS, HIGH);
  pinMode(PIN_TOUCH_CLK, OUTPUT);  digitalWrite(PIN_TOUCH_CLK, LOW);
  pinMode(PIN_TOUCH_MOSI, OUTPUT); digitalWrite(PIN_TOUCH_MOSI, LOW);
  pinMode(PIN_TOUCH_MISO, INPUT);
  pinMode(PIN_TOUCH_IRQ, INPUT);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  setDefaults();
  bool loaded = load();
  bool recal = false;
  uint32_t t0 = millis();
  int a, b;
  while (millis() - t0 < 1500) {           // window: BOOT = flip screen, touch = recalibrate
    if (digitalRead(PIN_BOOT) == LOW) {
      cfg_toggle_rotation();
      msg("Screen flipped", "Restarting...");
      delay(700);
      ESP.restart();
    }
    if (loaded && rawRead(a, b)) { recal = true; break; }
    delay(10);
  }
  if (!loaded || recal) touch_calibrate();
}

bool touch_read(uint16_t &x, uint16_t &y) {
  int rx, ry;
  if (!rawRead(rx, ry)) return false;
  float a = swapXY ? ry : rx, b = swapXY ? rx : ry;
  float fx = ax * a + bx, fy = ay * b + by;
  int W = tft.width(), H = tft.height();
  if (fx < 0) fx = 0; if (fx > W - 1) fx = W - 1;
  if (fy < 0) fy = 0; if (fy > H - 1) fy = H - 1;
  x = (uint16_t)fx; y = (uint16_t)fy;
  return true;
}
