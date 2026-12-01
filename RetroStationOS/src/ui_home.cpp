#include <Arduino.h>
#include <lvgl.h>
#include "ui_home.h"
#include "ui_settings.h"
#include "ui_profile.h"
#include "ui_icons.h"
#include "game_manager.h"
#include "settings.h"
#include "softclock.h"
#include "profile.h"

static const int MAX_CARDS = 32;
static lv_obj_t *scr, *topbar, *featPanel, *cont, *cover, *lblTitle, *lblCat, *lblDesc, *lblBest;
static lv_obj_t *lblTime, *lblDate, *brand, *gear, *chip, *lblLvl, *btnPlay, *btnPlayLbl, *btnDiff, *lblDiff;
static lv_obj_t *cards[MAX_CARDS];
static size_t nCards = 0;
static int focus = -1;

static lv_color_t onAccent(uint32_t hex) {
  int r = (hex >> 16) & 255, g = (hex >> 8) & 255, b = hex & 255;
  return (r * 299 + g * 587 + b * 114) / 1000 > 140 ? lv_color_hex(0x000000) : lv_color_hex(0xFFFFFF);
}

// ---------------- animations ----------------
static void anim_lift_cb(void *v, int32_t val) { lv_obj_set_style_translate_y((lv_obj_t *)v, val, 0); }
static void lift(lv_obj_t *o, int to) {
  lv_anim_del(o, anim_lift_cb);
  lv_anim_t a; lv_anim_init(&a);
  lv_anim_set_var(&a, o); lv_anim_set_exec_cb(&a, anim_lift_cb);
  lv_anim_set_values(&a, lv_obj_get_style_translate_y(o, 0), to);
  lv_anim_set_time(&a, 220); lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
}
static void anim_txt_cb(void *, int32_t v) {            // v 0..100: slide in + fade in
  lv_obj_t *arr[3] = {lblTitle, lblCat, lblDesc};
  for (int i = 0; i < 3; i++) {
    lv_obj_set_style_translate_x(arr[i], (100 - v) * 18 / 100, 0);
    lv_obj_set_style_opa(arr[i], v * 255 / 100, 0);
  }
}
static void text_transition() {
  lv_anim_del(lblTitle, nullptr);
  lv_anim_t a; lv_anim_init(&a);
  lv_anim_set_var(&a, lblTitle); lv_anim_set_exec_cb(&a, anim_txt_cb);
  lv_anim_set_values(&a, 0, 100); lv_anim_set_time(&a, 260);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
}
static void pulse_cb(void *v, int32_t val) { lv_obj_set_style_outline_opa((lv_obj_t *)v, 40 + val * 20, 0); }   // 12 steps: few redraws

// ---------------- dashboard logic ----------------
static void update_featured(bool animate) {
  if (focus < 0) return;
  const GameInfo &g = GameManager::info(focus);
  lv_color_t c = lv_color_hex(g.color);
  lv_obj_set_style_bg_color(cover, c, 0);
  lv_obj_invalidate(cover);
  lv_label_set_text(lblTitle, g.name);
  lv_label_set_text(lblCat, g.category);
  lv_label_set_text(lblDesc, g.desc);
  lv_label_set_text_fmt(lblBest, "Best %u", (unsigned)GameManager::highScore(g.id));
  lv_label_set_text_fmt(lblDiff, "Mode: %s", diff_name(settings().diff));
  lv_label_set_text_fmt(lblLvl, "Lv %d", profile_level());
  if (animate) text_transition();
}

static void set_focus(int idx, bool animate) {
  uint32_t acc = accent_rgb();
  int prev = focus;
  focus = idx;
  for (size_t i = 0; i < nCards; i++) {
    lv_obj_t *c = cards[i];
    if ((int)i == idx) {
      lv_obj_set_style_outline_width(c, 3, 0);
      lv_obj_set_style_outline_pad(c, 2, 0);
      lv_obj_set_style_outline_color(c, lv_color_hex(acc), 0);
      if (animate) lift(c, -5); else lv_obj_set_style_translate_y(c, -5, 0);
    } else {
      lv_obj_set_style_outline_width(c, 0, 0);
      if (animate && (int)i == prev) lift(c, 0); else lv_obj_set_style_translate_y(c, 0, 0);
    }
  }
  update_featured(animate);
}

static void scroll_cb(lv_event_t *) {
  lv_area_t ca; lv_obj_get_coords(cont, &ca);
  int cx = (ca.x1 + ca.x2) / 2, best = -1, bd = 9999;
  for (size_t i = 0; i < nCards; i++) {
    lv_area_t a; lv_obj_get_coords(cards[i], &a);
    int d = abs((a.x1 + a.x2) / 2 - cx);
    if (d < bd) { bd = d; best = (int)i; }
  }
  if (best >= 0 && best != focus) set_focus(best, true);
}

static void card_cb(lv_event_t *e) {
  int idx = (int)(intptr_t)lv_event_get_user_data(e);
  if (idx == focus) return;
  lv_area_t ca, a; lv_obj_get_coords(cont, &ca); lv_obj_get_coords(cards[idx], &a);
  int delta = (a.x1 + a.x2) / 2 - (ca.x1 + ca.x2) / 2;
  lv_obj_scroll_to_x(cont, lv_obj_get_scroll_x(cont) + delta, LV_ANIM_ON);
}
static void card_icon_cb(lv_event_t *e) {
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  ui_game_icon(e, GameManager::info(i).id, 46, 7);
}
static void cover_icon_cb(lv_event_t *e) { if (focus >= 0) ui_game_icon(e, GameManager::info(focus).id, 62, 11); }

static void play_cb(lv_event_t *) { if (focus >= 0) GameManager::requestLaunch(focus); }
static void gear_cb(lv_event_t *) { ui_settings_open(); }
static void chip_cb(lv_event_t *) { ui_profile_open(); }
static void diff_cb(lv_event_t *) {
  settings().diff = (settings().diff + 1) % 3;
  settings_save();
  update_featured(false);
}

static void clock_cb(lv_timer_t *) {
  struct tm t;
  softclock_get(t);
  char b[24], d[16];
  strftime(b, sizeof(b), settings().h12 ? "%I:%M %p" : "%H:%M", &t);
  if (t.tm_sec & 1) { for (char *p = b; *p; p++) if (*p == ':') { *p = ' '; break; } }   // blinking colon
  strftime(d, sizeof(d), "%d %b", &t);
  lv_label_set_text(lblTime, b);
  lv_label_set_text(lblDate, d);
}

static lv_obj_t *mk_label(lv_obj_t *p, const lv_font_t *f, uint32_t col) {
  lv_obj_t *l = lv_label_create(p);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(col), 0);
  return l;
}
static void flat_btn(lv_obj_t *b, int radius, uint32_t col) {
  lv_obj_set_style_radius(b, radius, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_border_width(b, 0, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(col), 0);
}
static lv_obj_t *panel(lv_obj_t *p, int x, int y, int w, int h, int r) {
  lv_obj_t *o = lv_obj_create(p);
  lv_obj_set_size(o, w, h); lv_obj_set_pos(o, x, y);
  lv_obj_set_style_radius(o, r, 0); lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_shadow_width(o, 0, 0); lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}

lv_obj_t *ui_home_screen() { return scr; }

void ui_home_apply_theme() {
  const Theme &t = theme_cur();
  uint32_t acc = accent_rgb();
  lv_obj_set_style_bg_color(scr, lv_color_hex(t.bgTop), 0);
  lv_obj_set_style_bg_grad_color(scr, lv_color_hex(t.bgBot), 0);
  lv_obj_set_style_bg_color(topbar, lv_color_hex(t.card), 0);
  lv_obj_set_style_bg_color(featPanel, lv_color_hex(t.card), 0);
  lv_obj_set_style_text_color(brand, lv_color_hex(acc), 0);
  lv_obj_set_style_text_color(lblTime, lv_color_hex(t.text), 0);
  lv_obj_set_style_text_color(lblDate, lv_color_hex(t.sub), 0);
  lv_obj_set_style_text_color(lblTitle, lv_color_hex(t.text), 0);
  lv_obj_set_style_text_color(lblCat, lv_color_hex(t.accent2), 0);
  lv_obj_set_style_text_color(lblDesc, lv_color_hex(t.sub), 0);
  lv_obj_set_style_text_color(lblBest, lv_color_hex(t.sub), 0);
  lv_obj_set_style_bg_color(btnPlay, lv_color_hex(acc), 0);
  lv_obj_set_style_outline_color(btnPlay, lv_color_hex(acc), 0);
  lv_obj_set_style_text_color(btnPlayLbl, onAccent(acc), 0);
  lv_obj_set_style_text_color(lblDiff, lv_color_hex(acc), 0);
  lv_obj_set_style_bg_color(btnDiff, lv_color_hex(t.card), 0);
  lv_obj_set_style_bg_color(gear, lv_color_hex(t.card), 0);
  lv_obj_set_style_text_color(gear, lv_color_hex(acc), 0);
  lv_obj_set_style_bg_color(chip, lv_color_hex(acc), 0);
  lv_obj_set_style_text_color(lblLvl, onAccent(acc), 0);
  if (focus >= 0) set_focus(focus, false);
}

void ui_home_create() {
  scr = lv_obj_create(nullptr);
  lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  // Status bar: flex row (brand | spacer | time | date | level | settings) so items can never overlap
  topbar = panel(scr, 0, 0, 320, 30, 0);
  lv_obj_set_style_bg_opa(topbar, LV_OPA_50, 0);
  lv_obj_set_flex_flow(topbar, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(topbar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_hor(topbar, 8, 0);
  lv_obj_set_style_pad_column(topbar, 6, 0);
  brand = mk_label(topbar, &lv_font_montserrat_12, 0x35D0FF);
  lv_label_set_text(brand, "RETROSTATION");
  lv_obj_t *spacer = lv_obj_create(topbar);
  lv_obj_set_size(spacer, 1, 1); lv_obj_set_flex_grow(spacer, 1);
  lv_obj_set_style_bg_opa(spacer, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(spacer, 0, 0);
  lv_obj_clear_flag(spacer, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  lblTime = mk_label(topbar, &lv_font_montserrat_14, 0xFFFFFF);
  lv_obj_set_width(lblTime, 70); lv_label_set_long_mode(lblTime, LV_LABEL_LONG_CLIP);   // fixed width: no jitter
  lv_label_set_text(lblTime, "--:--");
  lblDate = mk_label(topbar, &lv_font_montserrat_12, 0x9FB4D8);
  lv_obj_set_width(lblDate, 44); lv_label_set_long_mode(lblDate, LV_LABEL_LONG_CLIP);
  lv_label_set_text(lblDate, "");
  chip = lv_btn_create(topbar);
  lv_obj_set_size(chip, 38, 20);
  flat_btn(chip, 10, 0x35D0FF);
  lv_obj_set_style_pad_all(chip, 0, 0);
  lv_obj_add_event_cb(chip, chip_cb, LV_EVENT_CLICKED, nullptr);
  lblLvl = lv_label_create(chip);
  lv_obj_set_style_text_font(lblLvl, &lv_font_montserrat_12, 0);
  lv_label_set_text(lblLvl, "Lv 1");
  lv_obj_center(lblLvl);
  gear = lv_btn_create(topbar);
  lv_obj_set_size(gear, 28, 22);
  flat_btn(gear, 11, 0x1B2240);
  lv_obj_set_style_pad_all(gear, 0, 0);
  lv_obj_add_event_cb(gear, gear_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *gl = lv_label_create(gear);
  lv_label_set_text(gl, LV_SYMBOL_SETTINGS);
  lv_obj_center(gl);

  // Featured area
  featPanel = panel(scr, 6, 34, 308, 100, 14);
  lv_obj_set_style_bg_opa(featPanel, LV_OPA_40, 0);
  cover = panel(scr, 14, 40, 84, 84, 16);
  lv_obj_add_event_cb(cover, cover_icon_cb, LV_EVENT_DRAW_MAIN_END, nullptr);

  lblTitle = mk_label(scr, &lv_font_montserrat_20, 0xFFFFFF);
  lv_obj_set_pos(lblTitle, 108, 38);
  lblCat = mk_label(scr, &lv_font_montserrat_12, 0xB48CFF);
  lv_obj_set_pos(lblCat, 108, 62);
  lblBest = mk_label(scr, &lv_font_montserrat_12, 0x9FB4D8);
  lv_obj_align(lblBest, LV_ALIGN_TOP_RIGHT, -16, 63);
  lblDesc = mk_label(scr, &lv_font_montserrat_12, 0xA8B4D0);
  lv_obj_set_width(lblDesc, 198);
  lv_label_set_long_mode(lblDesc, LV_LABEL_LONG_DOT);
  lv_obj_set_pos(lblDesc, 108, 78);
  lv_obj_set_height(lblDesc, 28);

  btnPlay = lv_btn_create(scr);
  lv_obj_set_size(btnPlay, 92, 24); lv_obj_set_pos(btnPlay, 108, 106);
  flat_btn(btnPlay, 12, 0x2D7CFF);
  lv_obj_set_style_outline_width(btnPlay, 2, 0);
  lv_obj_set_style_outline_pad(btnPlay, 1, 0);
  lv_obj_add_event_cb(btnPlay, play_cb, LV_EVENT_CLICKED, nullptr);
  btnPlayLbl = lv_label_create(btnPlay);
  lv_label_set_text(btnPlayLbl, LV_SYMBOL_PLAY "  PLAY");
  lv_obj_center(btnPlayLbl);
  {                                    // gentle pulsing ring around PLAY
    lv_anim_t a; lv_anim_init(&a);
    lv_anim_set_var(&a, btnPlay); lv_anim_set_exec_cb(&a, pulse_cb);
    lv_anim_set_values(&a, 0, 10);
    lv_anim_set_time(&a, 900); lv_anim_set_playback_time(&a, 900);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
  }

  btnDiff = lv_btn_create(scr);
  lv_obj_set_size(btnDiff, 100, 24); lv_obj_set_pos(btnDiff, 208, 106);
  flat_btn(btnDiff, 12, 0x1B2240);
  lv_obj_add_event_cb(btnDiff, diff_cb, LV_EVENT_CLICKED, nullptr);
  lblDiff = lv_label_create(btnDiff);
  lv_obj_set_style_text_font(lblDiff, &lv_font_montserrat_12, 0);
  lv_label_set_text(lblDiff, "Mode: Normal");
  lv_obj_center(lblDiff);

  // Carousel: first/last card can centre thanks to 120 px side padding
  cont = lv_obj_create(scr);
  lv_obj_set_size(cont, 320, 104);
  lv_obj_set_pos(cont, 0, 136);
  lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(cont, 0, 0);
  lv_obj_set_style_pad_hor(cont, 120, 0);
  lv_obj_set_style_pad_ver(cont, 0, 0);
  lv_obj_set_style_pad_column(cont, 12, 0);
  lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_scroll_dir(cont, LV_DIR_HOR);
  lv_obj_set_scrollbar_mode(cont, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_scroll_snap_x(cont, LV_SCROLL_SNAP_CENTER);
  lv_obj_add_event_cb(cont, scroll_cb, LV_EVENT_SCROLL, nullptr);

  nCards = GameManager::count() < MAX_CARDS ? GameManager::count() : MAX_CARDS;
  for (size_t i = 0; i < nCards; i++) {
    const GameInfo &g = GameManager::info(i);
    lv_color_t c = lv_color_hex(g.color);
    lv_obj_t *card = lv_obj_create(cont);
    cards[i] = card;
    lv_obj_set_size(card, 80, 80);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(card, LV_OBJ_FLAG_SNAPPABLE);
    lv_obj_set_style_radius(card, 16, 0);
    lv_obj_set_style_border_width(card, 0, 0);
    lv_obj_set_style_shadow_width(card, 0, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_set_style_bg_color(card, c, 0);          // flat colour: gradients + opacity made scrolling stutter
    lv_obj_t *nm = mk_label(card, &lv_font_montserrat_12, 0xFFFFFF);
    lv_obj_set_width(nm, 72);
    lv_label_set_long_mode(nm, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(nm, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(nm, g.name);
    lv_obj_align(nm, LV_ALIGN_BOTTOM_MID, 0, -5);
    lv_obj_add_event_cb(card, card_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    lv_obj_add_event_cb(card, card_icon_cb, LV_EVENT_DRAW_MAIN_END, (void *)(intptr_t)i);
  }

  lv_obj_update_layout(scr);
  clock_cb(nullptr);
  lv_timer_create(clock_cb, 1000, nullptr);
  if (nCards) focus = 0;
  ui_home_apply_theme();
  if (nCards) set_focus(0, false);
}

void ui_home_refresh() { update_featured(false); }

// ---------------- toast ----------------
static void toast_y_cb(void *v, int32_t val) { lv_obj_set_style_translate_y((lv_obj_t *)v, val, 0); }
static void toast_done_cb(lv_anim_t *a) { lv_obj_del_async((lv_obj_t *)a->var); }

void ui_home_toast(const char *text) {
  lv_obj_t *t = lv_obj_create(lv_layer_top());
  lv_obj_set_size(t, 236, 32);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 4);
  lv_obj_set_style_radius(t, 16, 0);
  lv_obj_set_style_border_width(t, 0, 0);
  lv_obj_set_style_shadow_width(t, 0, 0);
  lv_obj_set_style_pad_all(t, 0, 0);
  lv_obj_set_style_bg_color(t, lv_color_hex(accent_rgb()), 0);
  lv_obj_clear_flag(t, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *l = lv_label_create(t);
  lv_label_set_text_fmt(l, LV_SYMBOL_OK "  %s", text);
  lv_obj_set_style_text_color(l, onAccent(accent_rgb()), 0);
  lv_obj_center(l);
  lv_obj_set_style_translate_y(t, -44, 0);
  lv_anim_t a; lv_anim_init(&a);
  lv_anim_set_var(&a, t); lv_anim_set_exec_cb(&a, toast_y_cb);
  lv_anim_set_values(&a, -44, 0); lv_anim_set_time(&a, 320);
  lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
  lv_anim_start(&a);
  lv_anim_t b; lv_anim_init(&b);
  lv_anim_set_var(&b, t); lv_anim_set_exec_cb(&b, toast_y_cb);
  lv_anim_set_values(&b, 0, -44); lv_anim_set_time(&b, 280); lv_anim_set_delay(&b, 2800);
  lv_anim_set_path_cb(&b, lv_anim_path_ease_in);
  lv_anim_set_ready_cb(&b, toast_done_cb);
  lv_anim_start(&b);
}

// ---------------- boot splash ----------------
static void splash_title_cb(void *v, int32_t val) {
  lv_obj_set_style_opa((lv_obj_t *)v, val * 255 / 100, 0);
  lv_obj_set_style_translate_y((lv_obj_t *)v, (100 - val) * 14 / 100, 0);
}
static void splash_done(lv_timer_t *t) {
  lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_FADE_ON, 450, 0, true);
  lv_timer_del(t);
}
void ui_splash_run() {
  const Theme &th = theme_cur();
  lv_obj_t *sp = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(sp, lv_color_hex(th.bgTop), 0);
  lv_obj_set_style_bg_grad_color(sp, lv_color_hex(th.bgBot), 0);
  lv_obj_set_style_bg_grad_dir(sp, LV_GRAD_DIR_VER, 0);
  lv_obj_clear_flag(sp, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *t = lv_label_create(sp);
  lv_label_set_text(t, "RETROSTATION");
  lv_obj_set_style_text_font(t, &lv_font_montserrat_28, 0);
  lv_obj_set_style_text_letter_space(t, 2, 0);
  lv_obj_set_style_text_color(t, lv_color_hex(accent_rgb()), 0);
  lv_obj_align(t, LV_ALIGN_CENTER, 0, -24);
  lv_obj_t *s = lv_label_create(sp);
  lv_label_set_text(s, "GAMING OS");
  lv_obj_set_style_text_letter_space(s, 4, 0);
  lv_obj_set_style_text_color(s, lv_color_hex(th.sub), 0);
  lv_obj_align(s, LV_ALIGN_CENTER, 0, 8);
  lv_obj_t *sg = lv_spinner_create(sp, 1100, 70);
  lv_obj_set_size(sg, 34, 34);
  lv_obj_align(sg, LV_ALIGN_CENTER, 0, 62);
  lv_anim_t a; lv_anim_init(&a);
  lv_anim_set_var(&a, t); lv_anim_set_exec_cb(&a, splash_title_cb);
  lv_anim_set_values(&a, 0, 100); lv_anim_set_time(&a, 700);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
  lv_scr_load(sp);
  lv_timer_create(splash_done, 1900, nullptr);
}
