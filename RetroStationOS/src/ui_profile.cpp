#include <Arduino.h>
#include <lvgl.h>
#include "ui_profile.h"
#include "ui_home.h"
#include "settings.h"
#include "profile.h"
#include "game_manager.h"

static lv_obj_t *scr = nullptr, *homeScr = nullptr;

static void back_cb(lv_event_t *) {
  lv_scr_load_anim(homeScr, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 260, 0, true);   // also frees this screen
  scr = nullptr;
}

void ui_profile_open() {
  if (scr) return;
  homeScr = lv_scr_act();
  const Theme &t = theme_cur();
  uint32_t acc = accent_rgb();
  scr = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(scr, lv_color_hex(t.bgTop), 0);
  lv_obj_set_style_bg_grad_color(scr, lv_color_hex(t.bgBot), 0);
  lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *b = lv_btn_create(scr);
  lv_obj_set_size(b, 78, 30); lv_obj_set_pos(b, 8, 4);
  lv_obj_set_style_radius(b, 8, 0); lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_add_event_cb(b, back_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *bl = lv_label_create(b);
  lv_label_set_text(bl, LV_SYMBOL_LEFT " Back");
  lv_obj_center(bl);
  lv_obj_t *title = lv_label_create(scr);
  lv_label_set_text(title, "Profile");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(acc), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 20, 8);

  // level ring
  const ProfileInfo &P = profile();
  uint32_t base = profile_level_base(), next = profile_level_next();
  int pct = next > base ? (int)((P.xp - base) * 100 / (next - base)) : 0;
  lv_obj_t *arc = lv_arc_create(scr);
  lv_obj_set_size(arc, 88, 88); lv_obj_set_pos(arc, 14, 42);
  lv_arc_set_rotation(arc, 270); lv_arc_set_bg_angles(arc, 0, 360);
  lv_arc_set_range(arc, 0, 100); lv_arc_set_value(arc, 0);
  lv_obj_remove_style(arc, nullptr, LV_PART_KNOB);
  lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(arc, 9, LV_PART_MAIN); lv_obj_set_style_arc_width(arc, 9, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc, lv_color_hex(t.card), LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc, lv_color_hex(acc), LV_PART_INDICATOR);
  lv_obj_t *lv = lv_label_create(arc);
  lv_label_set_text_fmt(lv, "Lv %d", profile_level());
  lv_obj_set_style_text_font(lv, &lv_font_montserrat_20, 0);
  lv_obj_center(lv);
  lv_anim_t a; lv_anim_init(&a);                      // the ring fills up when the screen opens
  lv_anim_set_var(&a, arc);
  lv_anim_set_exec_cb(&a, [](void *v, int32_t val) { lv_arc_set_value((lv_obj_t *)v, val); });
  lv_anim_set_values(&a, 0, pct); lv_anim_set_time(&a, 700); lv_anim_set_delay(&a, 280);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);

  lv_obj_t *info = lv_label_create(scr);
  lv_obj_set_style_text_color(info, lv_color_hex(t.text), 0);
  lv_obj_set_pos(info, 116, 46);
  lv_label_set_text_fmt(info, "XP  %u / %u\nGames played  %u\nPlay time  %uh %02um\nGames tried  %d / %u",
                        (unsigned)P.xp, (unsigned)next, (unsigned)P.plays, (unsigned)(P.playSec / 3600),
                        (unsigned)((P.playSec / 60) % 60), profile_tried_count(), (unsigned)GameManager::count());
  lv_obj_set_style_text_line_space(info, 4, 0);

  // achievements
  lv_obj_t *list = lv_obj_create(scr);
  lv_obj_set_size(list, 320, 104); lv_obj_set_pos(list, 0, 136);
  lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_hor(list, 10, 0); lv_obj_set_style_pad_ver(list, 2, 0); lv_obj_set_style_pad_row(list, 4, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
  int got = 0;
  for (int i = 0; i < ach_count(); i++) if (ach_unlocked(i)) got++;
  lv_obj_t *h = lv_label_create(list);
  lv_obj_set_style_text_font(h, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(h, lv_color_hex(t.sub), 0);
  lv_label_set_text_fmt(h, "ACHIEVEMENTS  %d / %d", got, ach_count());
  for (int i = 0; i < ach_count(); i++) {
    lv_obj_t *r = lv_label_create(list);
    bool on = ach_unlocked(i);
    lv_obj_set_style_text_font(r, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(r, lv_color_hex(on ? acc : t.sub), 0);
    lv_obj_set_width(r, 296);
    lv_label_set_long_mode(r, LV_LABEL_LONG_DOT);
    lv_label_set_text_fmt(r, "%s  %s  -  %s", on ? LV_SYMBOL_OK : LV_SYMBOL_MINUS, ach_name(i), ach_desc(i));
  }
  lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 260, 0, false);
}
