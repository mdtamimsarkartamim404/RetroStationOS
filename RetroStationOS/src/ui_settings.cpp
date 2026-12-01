#include <Arduino.h>
#include <lvgl.h>
#include <stdio.h>
#include "ui_settings.h"
#include "ui_home.h"
#include "ui_theme.h"
#include "settings.h"
#include "softclock.h"
#include "wifitime.h"
#include "webctl.h"
#include "touch.h"
#include "gfx.h"
#include "version.h"

static lv_obj_t *scr = nullptr, *homeScr = nullptr, *titleLbl = nullptr, *dd = nullptr, *body = nullptr;
static lv_obj_t *swatch[9], *cards[10], *backBtn, *webLbl;
static lv_obj_t *ssidDd, *passTa, *kb, *statusLbl, *tzDd;
static lv_timer_t *stTimer = nullptr;
static int nCards = 0;
static char ssidOpts[420];

static void restyle() {
  if (!scr) return;
  const Theme &t = theme_cur();
  lv_obj_set_style_bg_color(scr, lv_color_hex(t.bgTop), 0);
  lv_obj_set_style_bg_grad_color(scr, lv_color_hex(t.bgBot), 0);
  lv_obj_set_style_text_color(titleLbl, lv_color_hex(accent_rgb()), 0);
  for (int i = 0; i < nCards; i++) lv_obj_set_style_bg_color(cards[i], lv_color_hex(t.card), 0);
  lv_obj_set_style_bg_color(swatch[0], lv_color_hex(t.accent), 0);
  for (int i = 0; i < 9; i++) {
    bool sel = settings().accent == i;
    lv_obj_set_style_outline_width(swatch[i], sel ? 3 : 0, 0);
    lv_obj_set_style_outline_color(swatch[i], lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_outline_pad(swatch[i], 1, 0);
  }
}

static void apply_all() {          // theme or accent changed: LVGL theme + our own styled parts
  ui_theme_apply();
  restyle();
}

static void close_cb(lv_event_t *) {
  if (stTimer) { lv_timer_del(stTimer); stTimer = nullptr; }
  ui_home_apply_theme();
  lv_scr_load_anim(homeScr, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 260, 0, true);   // also frees the settings screen
  scr = nullptr; nCards = 0;
}

static void theme_cb(lv_event_t *) {
  settings().theme = lv_dropdown_get_selected(dd);
  settings_save();
  Serial.printf("theme -> %u\n", settings().theme);
  apply_all();
}
static void accent_cb(lv_event_t *e) {
  settings().accent = (uint8_t)(intptr_t)lv_event_get_user_data(e);
  settings_save();
  apply_all();
}
static void bright_cb(lv_event_t *e) {
  lv_obj_t *sl = lv_event_get_target(e);
  int v = lv_slider_get_value(sl);
  tft.setBrightness(v);
  if (lv_event_get_code(e) == LV_EVENT_RELEASED) { settings().bright = v; settings_save(); }
}
static void diff_cb(lv_event_t *e) {
  uint32_t id = lv_btnmatrix_get_selected_btn(lv_event_get_target(e));
  if (id < 3) { settings().diff = id; settings_save(); }
}
static void flip_cb(lv_event_t *) { cfg_toggle_rotation(); ESP.restart(); }
static void restart_cb(lv_event_t *) { ESP.restart(); }
static void spi_cb(lv_event_t *e) {
  uint32_t id = lv_btnmatrix_get_selected_btn(lv_event_get_target(e));
  if (id < 2) { settings().spi = id; settings_save(); }          // applied at the next start
}
static void recal_cb(lv_event_t *) {
  tft.waitDMA();
  touch_calibrate();                  // blocks while you tap the 4 crosses
  lv_obj_invalidate(lv_scr_act());
}

// ---- Wi-Fi / auto time ----
static void auto_cb(lv_event_t *e) {
  settings().autoTime = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED) ? 1 : 0;
  settings_save();
}
static void tz_cb(lv_event_t *) {
  settings().tz = (int8_t)lv_dropdown_get_selected(tzDd) - 24;
  settings_save();
}
static void h12_cb(lv_event_t *e) {
  settings().h12 = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED) ? 1 : 0;
  settings_save();
}
static void web_cb(lv_event_t *e) {
  settings().web = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED) ? 1 : 0;
  settings_save();
  wifitime_apply_web(settings().web);
}
static void scan_cb(lv_event_t *) {
  lv_label_set_text(statusLbl, "Scanning...");
  lv_refr_now(nullptr);                       // show the message before the ~3 s blocking scan
  tft.waitDMA();
  int n = wifitime_scan(ssidOpts, sizeof(ssidOpts));
  if (n > 0) {
    lv_dropdown_set_options(ssidDd, ssidOpts);
    lv_label_set_text_fmt(statusLbl, "%d network(s) found", n);
  } else lv_label_set_text(statusLbl, "No networks found");
}
static void connect_cb(lv_event_t *) {
  char ssid[40] = "";
  lv_dropdown_get_selected_str(ssidDd, ssid, sizeof(ssid));
  if (!ssid[0] || ssid[0] == '(') { lv_label_set_text(statusLbl, "Scan and pick a network"); return; }
  wifitime_set_creds(ssid, lv_textarea_get_text(passTa));
  wifitime_sync_now();
}
static void status_cb(lv_timer_t *) {
  if (webLbl) lv_label_set_text(webLbl, settings().web ? wifitime_web_info() : "Off. Turn on to control games from your phone.");
  if (statusLbl && (wifitime_busy() || strcmp(wifitime_status(), "Not connected") != 0))
    lv_label_set_text(statusLbl, wifitime_status());
}
static void kb_show(bool on) {
  if (on) { lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN); lv_obj_set_height(body, 92); lv_obj_scroll_to_view(passTa, LV_ANIM_OFF); }
  else { lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN); lv_obj_set_height(body, 202); }
}
static void ta_cb(lv_event_t *e) {
  lv_event_code_t c = lv_event_get_code(e);
  if (c == LV_EVENT_FOCUSED || c == LV_EVENT_CLICKED) kb_show(true);
}
static void kb_cb(lv_event_t *e) {
  lv_event_code_t c = lv_event_get_code(e);
  if (c == LV_EVENT_READY || c == LV_EVENT_CANCEL) kb_show(false);
}

static lv_obj_t *card(lv_obj_t *parent, const char *title) {
  lv_obj_t *c = lv_obj_create(parent);
  cards[nCards++] = c;
  lv_obj_set_width(c, LV_PCT(100));
  lv_obj_set_height(c, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(c, lv_color_hex(theme_cur().card), 0);
  lv_obj_set_style_border_width(c, 0, 0);
  lv_obj_set_style_radius(c, 10, 0);
  lv_obj_set_style_pad_all(c, 8, 0);
  lv_obj_set_style_pad_row(c, 6, 0);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *t = lv_label_create(c);
  lv_label_set_text(t, title);
  lv_obj_set_style_text_font(t, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(t, lv_color_hex(theme_cur().sub), 0);
  return c;
}

static lv_obj_t *row_of(lv_obj_t *parent, int gap) {
  lv_obj_t *row = lv_obj_create(parent);
  lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(row, 0, 0);
  lv_obj_set_style_pad_all(row, 0, 0);
  lv_obj_set_style_pad_column(row, gap, 0);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  return row;
}

static lv_obj_t *small_btn(lv_obj_t *parent, const char *text, int w, lv_event_cb_t cb) {
  lv_obj_t *b = lv_btn_create(parent);      // colours come from the LVGL theme (accent)
  lv_obj_set_size(b, w, 30);
  lv_obj_set_style_radius(b, 8, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  return b;
}

void ui_settings_open() {
  if (scr) return;
  homeScr = lv_scr_act();
  nCards = 0;
  scr = lv_obj_create(nullptr);
  lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  backBtn = small_btn(scr, LV_SYMBOL_LEFT " Back", 78, close_cb);
  lv_obj_set_pos(backBtn, 8, 4);
  titleLbl = lv_label_create(scr);
  lv_label_set_text(titleLbl, "Settings");
  lv_obj_set_style_text_font(titleLbl, &lv_font_montserrat_20, 0);
  lv_obj_align(titleLbl, LV_ALIGN_TOP_MID, 20, 8);

  body = lv_obj_create(scr);
  lv_obj_set_size(body, 320, 202);
  lv_obj_set_pos(body, 0, 38);
  lv_obj_set_style_bg_opa(body, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(body, 0, 0);
  lv_obj_set_style_pad_all(body, 8, 0);
  lv_obj_set_style_pad_row(body, 8, 0);
  lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scroll_dir(body, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(body, LV_SCROLLBAR_MODE_OFF);

  // Theme
  lv_obj_t *c = card(body, LV_SYMBOL_IMAGE "  Theme");
  dd = lv_dropdown_create(c);
  String names;
  for (int i = 0; i < theme_count(); i++) { names += theme_at(i).name; if (i < theme_count() - 1) names += "\n"; }
  lv_dropdown_set_options(dd, names.c_str());
  lv_dropdown_set_selected(dd, settings().theme);
  lv_obj_set_width(dd, LV_PCT(100));
  lv_obj_add_event_cb(dd, theme_cb, LV_EVENT_VALUE_CHANGED, nullptr);

  // Accent colour
  c = card(body, LV_SYMBOL_TINT "  Accent colour");
  lv_obj_t *row = row_of(c, 7);
  lv_obj_set_style_pad_all(row, 3, 0);
  for (int i = 0; i < 9; i++) {
    lv_obj_t *s = lv_btn_create(row);
    swatch[i] = s;
    lv_obj_set_size(s, 24, 24);
    lv_obj_set_style_radius(s, 12, 0);
    lv_obj_set_style_shadow_width(s, 0, 0);
    lv_obj_set_style_bg_color(s, lv_color_hex(i == 0 ? theme_cur().accent : ACCENT_COLORS[i - 1]), 0);
    lv_obj_add_event_cb(s, accent_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    if (i == 0) {
      lv_obj_t *l = lv_label_create(s);
      lv_label_set_text(l, "A");
      lv_obj_set_style_text_font(l, &lv_font_montserrat_12, 0);
      lv_obj_set_style_text_color(l, lv_color_hex(0x000000), 0);
      lv_obj_center(l);
    }
  }

  // Brightness
  c = card(body, LV_SYMBOL_EYE_OPEN "  Brightness");
  lv_obj_t *sl = lv_slider_create(c);
  lv_slider_set_range(sl, 20, 255);
  lv_slider_set_value(sl, settings().bright, LV_ANIM_OFF);
  lv_obj_set_width(sl, LV_PCT(94));
  lv_obj_add_event_cb(sl, bright_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(sl, bright_cb, LV_EVENT_RELEASED, nullptr);

  // Difficulty
  c = card(body, LV_SYMBOL_LIST "  Game difficulty");
  static const char *diffMap[] = {"Easy", "Normal", "Hard", ""};
  lv_obj_t *bm = lv_btnmatrix_create(c);
  lv_btnmatrix_set_map(bm, diffMap);
  lv_btnmatrix_set_btn_ctrl_all(bm, LV_BTNMATRIX_CTRL_CHECKABLE);
  lv_btnmatrix_set_one_checked(bm, true);
  lv_btnmatrix_set_btn_ctrl(bm, settings().diff, LV_BTNMATRIX_CTRL_CHECKED);
  lv_obj_set_size(bm, LV_PCT(100), 36);
  lv_obj_set_style_bg_opa(bm, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(bm, 0, 0);
  lv_obj_set_style_pad_all(bm, 0, 0);
  lv_obj_set_style_text_color(bm, lv_color_hex(0x000000), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_add_event_cb(bm, diff_cb, LV_EVENT_VALUE_CHANGED, nullptr);

  // Phone control (web)
  c = card(body, LV_SYMBOL_WIFI "  Phone control");
  row = row_of(c, 8);
  lv_obj_t *wl = lv_label_create(row);
  lv_label_set_text(wl, "Web remote");
  lv_obj_t *wsw = lv_switch_create(row);
  if (settings().web) lv_obj_add_state(wsw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(wsw, web_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  webLbl = lv_label_create(c);
  lv_obj_set_style_text_font(webLbl, &lv_font_montserrat_12, 0);
  lv_obj_set_width(webLbl, LV_PCT(100));
  lv_label_set_long_mode(webLbl, LV_LABEL_LONG_WRAP);
  lv_label_set_text(webLbl, settings().web ? wifitime_web_info() : "Off. Turn on to control games from your phone.");

  // Wi-Fi & auto time
  c = card(body, LV_SYMBOL_REFRESH "  Clock & Wi-Fi");
  row = row_of(c, 8);
  lv_obj_t *l12 = lv_label_create(row);
  lv_label_set_text(l12, "12-hour clock");
  lv_obj_t *sw12 = lv_switch_create(row);
  if (settings().h12) lv_obj_add_state(sw12, LV_STATE_CHECKED);
  lv_obj_add_event_cb(sw12, h12_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  row = row_of(c, 8);
  lv_obj_t *l = lv_label_create(row);
  lv_label_set_text(l, "Auto time (internet)");
  lv_obj_t *sw = lv_switch_create(row);
  if (settings().autoTime) lv_obj_add_state(sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(sw, auto_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  tzDd = lv_dropdown_create(c);
  {
    String tzs;
    for (int h2 = -24; h2 <= 28; h2++) {
      int a = abs(h2);
      char b[16];
      snprintf(b, sizeof(b), "UTC%c%d:%02d", h2 < 0 ? '-' : '+', a / 2, (a % 2) * 30);
      tzs += b; if (h2 < 28) tzs += "\n";
    }
    lv_dropdown_set_options(tzDd, tzs.c_str());
  }
  lv_dropdown_set_selected(tzDd, settings().tz + 24);
  lv_obj_set_width(tzDd, LV_PCT(100));
  lv_obj_add_event_cb(tzDd, tz_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  row = row_of(c, 6);
  ssidDd = lv_dropdown_create(row);
  strlcpy(ssidOpts, wifitime_has_creds() ? wifitime_saved_ssid() : "(press Scan)", sizeof(ssidOpts));
  lv_dropdown_set_options(ssidDd, ssidOpts);
  lv_obj_set_width(ssidDd, 190);
  small_btn(row, "Scan", 70, scan_cb);
  passTa = lv_textarea_create(c);
  lv_textarea_set_one_line(passTa, true);
  lv_textarea_set_password_mode(passTa, true);
  lv_textarea_set_placeholder_text(passTa, "Wi-Fi password");
  lv_obj_set_width(passTa, LV_PCT(100));
  lv_obj_add_event_cb(passTa, ta_cb, LV_EVENT_ALL, nullptr);
  row = row_of(c, 8);
  small_btn(row, "Connect & sync", 130, connect_cb);
  statusLbl = lv_label_create(row);
  lv_obj_set_style_text_font(statusLbl, &lv_font_montserrat_12, 0);
  lv_label_set_text(statusLbl, wifitime_has_creds() ? wifitime_status() : "No network saved");

  // Screen
  c = card(body, LV_SYMBOL_HOME "  Screen");
  row = row_of(c, 8);
  small_btn(row, "Flip screen", 120, flip_cb);
  small_btn(row, "Recalibrate touch", 150, recal_cb);
  lv_obj_t *sl2 = lv_label_create(c);
  lv_obj_set_style_text_font(sl2, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(sl2, lv_color_hex(theme_cur().sub), 0);
  lv_label_set_text(sl2, "Display speed (restart to apply). Fast = 80 MHz, smoother; go back to Normal if you see lines.");
  lv_obj_set_width(sl2, LV_PCT(100));
  lv_label_set_long_mode(sl2, LV_LABEL_LONG_WRAP);
  static const char *spiMap[] = {"Normal", "Fast", ""};
  lv_obj_t *sbm = lv_btnmatrix_create(c);
  lv_btnmatrix_set_map(sbm, spiMap);
  lv_btnmatrix_set_btn_ctrl_all(sbm, LV_BTNMATRIX_CTRL_CHECKABLE);
  lv_btnmatrix_set_one_checked(sbm, true);
  lv_btnmatrix_set_btn_ctrl(sbm, settings().spi, LV_BTNMATRIX_CTRL_CHECKED);
  lv_obj_set_size(sbm, LV_PCT(100), 34);
  lv_obj_set_style_bg_opa(sbm, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(sbm, 0, 0);
  lv_obj_set_style_pad_all(sbm, 0, 0);
  lv_obj_set_style_text_color(sbm, lv_color_hex(0x000000), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_add_event_cb(sbm, spi_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  small_btn(c, LV_SYMBOL_REFRESH " Restart now", 140, restart_cb);

  // System
  c = card(body, LV_SYMBOL_SETTINGS "  System");
  lv_obj_t *info = lv_label_create(c);
  lv_obj_set_style_text_font(info, &lv_font_montserrat_12, 0);
  lv_label_set_text_fmt(info, "%s  v%s\nFree RAM %u KB  (min %u KB)\nBoard: ESP32-2432S028R",
                        RS_NAME, RS_VERSION, (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024));

  // On-screen keyboard for the Wi-Fi password (hidden until the field is tapped)
  kb = lv_keyboard_create(scr);
  lv_obj_set_size(kb, 320, 110);
  lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_keyboard_set_textarea(kb, passTa);
  lv_obj_add_event_cb(kb, kb_cb, LV_EVENT_ALL, nullptr);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);

  stTimer = lv_timer_create(status_cb, 500, nullptr);
  restyle();
  lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 260, 0, false);
}
