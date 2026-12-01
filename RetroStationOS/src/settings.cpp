#include <Preferences.h>
#include "settings.h"

static Settings S;

static const Theme THEMES[] = {
  {"PlayStation Blue", 0x0A1230, 0x2A1458, 0x35D0FF, 0xB48CFF, 0xFFFFFF, 0x9FB4D8, 0x1B2240},
  {"Retro Arcade",     0x120800, 0x2B1200, 0xFF9F1C, 0xFFD60A, 0xFFF1D6, 0xC9A27A, 0x3A2108},
  {"Neon Cyberpunk",   0x0B0620, 0x2D0A4E, 0xFF2BD6, 0x00F0FF, 0xFFFFFF, 0xC9A8FF, 0x3A1466},
  {"Classic 8-bit",    0x0B1A0B, 0x0F2F12, 0x7CFC00, 0xE0FF4F, 0xE8FFE8, 0x9BC99B, 0x1B4A22},
  {"Minimal Dark",     0x0E0E10, 0x1A1A1F, 0xFFFFFF, 0x9AA0A6, 0xF2F2F2, 0x8A8F96, 0x2C2C32},
};
const uint32_t ACCENT_COLORS[8] = {0x35D0FF, 0x2D7CFF, 0xB48CFF, 0xFF5D8F, 0xFF4D4D, 0xFF9F1C, 0x3DDC84, 0xFFD60A};

Settings &settings() { return S; }
int theme_count() { return sizeof(THEMES) / sizeof(THEMES[0]); }
const Theme &theme_at(int i) { return THEMES[(i >= 0 && i < theme_count()) ? i : 0]; }
const Theme &theme_cur() { return theme_at(S.theme); }

uint32_t accent_rgb() {
  if (S.accent >= 1 && S.accent <= 8) return ACCENT_COLORS[S.accent - 1];
  return theme_cur().accent;
}
uint16_t accent565() {
  uint32_t c = accent_rgb();
  return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F);
}
static uint16_t to565(uint32_t c) { return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F); }
uint16_t panel565() { return to565(theme_cur().bgTop); }
uint16_t card565() { return to565(theme_cur().card); }
const char *diff_name(int d) { return d == 0 ? "Easy" : (d == 2 ? "Hard" : "Normal"); }

void settings_load() {
  Preferences p;
  if (!p.begin("rs_ui", false)) return;
  S.theme = p.getUChar("th", 0);
  S.accent = p.getUChar("ac", 0);
  S.bright = p.getUChar("br", 200);
  S.diff = p.getUChar("df", 1);
  S.tz = p.getChar("tz", 12);
  S.autoTime = p.getUChar("at", 1);
  S.h12 = p.getUChar("h12", 1);
  S.web = p.getUChar("web", 0);
  S.spi = p.getUChar("spi", 0) ? 1 : 0;
  p.end();
  if (S.theme >= theme_count()) S.theme = 0;
  if (S.accent > 8) S.accent = 0;
  if (S.bright < 20) S.bright = 20;
  if (S.diff > 2) S.diff = 1;
  if (S.tz < -24 || S.tz > 28) S.tz = 12;
}
void settings_save() {
  Preferences p;
  if (!p.begin("rs_ui", false)) return;
  p.putUChar("th", S.theme); p.putUChar("ac", S.accent);
  p.putUChar("br", S.bright); p.putUChar("df", S.diff);
  p.putChar("tz", S.tz); p.putUChar("at", S.autoTime);
  p.putUChar("h12", S.h12); p.putUChar("web", S.web); p.putUChar("spi", S.spi);
  p.end();
}
