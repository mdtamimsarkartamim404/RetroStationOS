#include <lvgl.h>
#include "ui_theme.h"
#include "settings.h"

void ui_theme_apply() {
  lv_disp_t *d = lv_disp_get_default();
  if (!d) return;
  const Theme &t = theme_cur();
  lv_theme_t *th = lv_theme_default_init(d, lv_color_hex(accent_rgb()), lv_color_hex(t.accent2), true, &lv_font_montserrat_14);
  lv_disp_set_theme(d, th);
  lv_obj_report_style_change(nullptr);   // restyle everything that already exists
}
