#pragma once
#include <lvgl.h>
void ui_home_create();          // builds the dashboard screen (does not load it)
void ui_splash_run();           // animated boot splash, then fades into the dashboard
void ui_home_refresh();         // best score / difficulty / level label
void ui_home_apply_theme();     // re-colour the dashboard after a theme / accent change
void ui_home_toast(const char *text);   // slide-in notification (achievements)
lv_obj_t *ui_home_screen();
