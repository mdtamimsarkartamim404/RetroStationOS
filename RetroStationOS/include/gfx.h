#pragma once
#include "lgfx_cyd.h"
// Single TFT instance, defined in main.cpp.
// Ownership rule: LVGL draws only while no game is running; a running game
// draws directly while lv_timer_handler() is NOT called.
extern LGFX tft;
