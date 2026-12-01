#pragma once
#include <lvgl.h>
// Vector game icons drawn with LVGL primitives (no bitmaps, no extra objects).
// Call from an LV_EVENT_DRAW_MAIN_END handler of the object that should show the icon.
void ui_game_icon(lv_event_t *e, const char *id, int size, int top);
