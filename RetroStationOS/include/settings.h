#pragma once
#include <Arduino.h>

struct Theme {
  const char *name;
  uint32_t bgTop, bgBot, accent, accent2, text, sub, card;
};
struct Settings {
  uint8_t theme = 0;     // index into the theme list
  uint8_t accent = 0;    // 0 = theme default, 1..8 = ACCENT_COLORS[accent-1]
  uint8_t bright = 200;  // 20..255
  uint8_t diff = 1;      // 0 easy, 1 normal, 2 hard
  int8_t tz = 12;        // time zone in 30-minute steps (12 = UTC+6:00)
  uint8_t autoTime = 1;  // sync the clock over Wi-Fi (NTP) at boot
  uint8_t h12 = 1;       // 1 = 12-hour clock (AM/PM), 0 = 24-hour
  uint8_t web = 0;       // 1 = phone control web server enabled
  uint8_t spi = 0;       // display bus speed: 0 = normal (40 MHz), 1 = fast (80 MHz), applied at boot
};

Settings &settings();
void settings_load();
void settings_save();

int theme_count();
const Theme &theme_at(int i);
const Theme &theme_cur();
extern const uint32_t ACCENT_COLORS[8];
uint32_t accent_rgb();        // 0xRRGGBB, honours the accent override
uint16_t accent565();
const char *diff_name(int d);
uint16_t panel565();      // theme colour of the game side panel
uint16_t card565();       // theme colour of buttons / cards
