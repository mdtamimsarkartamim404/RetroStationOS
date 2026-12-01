#include <string.h>
#include "ui_icons.h"

void ui_game_icon(lv_event_t *e, const char *id, int size, int top) {
  lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
  lv_obj_t *o = lv_event_get_target(e);
  lv_area_t a;
  lv_obj_get_coords(o, &a);
  const int ox = a.x1 + (lv_area_get_width(&a) - size) / 2, oy = a.y1 + top;
  const float k = size / 32.0f;

  auto box = [&](int x, int y, int w, int h, uint32_t c, int r) {
    lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(c); d.radius = r; d.border_width = 0;
    lv_area_t ar = {(lv_coord_t)(ox + x * k), (lv_coord_t)(oy + y * k), (lv_coord_t)(ox + (x + w) * k - 1), (lv_coord_t)(oy + (y + h) * k - 1)};
    lv_draw_rect(ctx, &d, &ar);
  };
  auto circ = [&](int cx, int cy, int r, uint32_t c) { box(cx - r, cy - r, 2 * r, 2 * r, c, LV_RADIUS_CIRCLE); };
  auto tri = [&](int x1, int y1, int x2, int y2, int x3, int y3, uint32_t c) {
    lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(c); d.border_width = 0;
    lv_point_t p[3] = {{(lv_coord_t)(ox + x1 * k), (lv_coord_t)(oy + y1 * k)}, {(lv_coord_t)(ox + x2 * k), (lv_coord_t)(oy + y2 * k)},
                       {(lv_coord_t)(ox + x3 * k), (lv_coord_t)(oy + y3 * k)}};
    lv_draw_polygon(ctx, &d, p, 3);
  };
  auto line = [&](int x1, int y1, int x2, int y2, int w, uint32_t c) {
    lv_draw_line_dsc_t d; lv_draw_line_dsc_init(&d);
    d.color = lv_color_hex(c); d.width = w; d.round_start = 1; d.round_end = 1;
    lv_point_t p1 = {(lv_coord_t)(ox + x1 * k), (lv_coord_t)(oy + y1 * k)}, p2 = {(lv_coord_t)(ox + x2 * k), (lv_coord_t)(oy + y2 * k)};
    lv_draw_line(ctx, &d, &p1, &p2);
  };
  const uint32_t DK = 0x101828, WH = 0xFFFFFF;
  auto is = [&](const char *s) { return strcmp(id, s) == 0; };

  if (is("snake")) {
    box(2, 22, 8, 8, 0x2FD06B, 2); box(10, 22, 8, 8, 0x2FD06B, 2); box(18, 22, 8, 8, 0x2FD06B, 2);
    box(18, 14, 8, 8, 0x2FD06B, 2); box(18, 6, 8, 8, 0x2FD06B, 2); box(10, 6, 8, 8, 0x8CFFB4, 3);
    box(13, 8, 2, 2, DK, 0); circ(5, 9, 4, 0xFF4D5E);
  } else if (is("pong")) {
    box(3, 8, 3, 14, 0x35D0FF, 1); box(26, 12, 3, 14, WH, 1); circ(16, 16, 3, WH);
    for (int y = 2; y < 30; y += 6) box(15, y, 2, 3, 0x5A6A9A, 0);
  } else if (is("breakout")) {
    static const uint32_t C[3] = {0xFF4D5E, 0xFFB347, 0x4CD964};
    for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) box(2 + c * 7, 3 + r * 5, 6, 4, C[r], 1);
    circ(18, 21, 2, WH); box(9, 27, 14, 3, 0x35D0FF, 1);
  } else if (is("invaders")) {
    box(6, 10, 20, 10, 0x7AE582, 2); box(9, 6, 3, 4, 0x7AE582, 0); box(20, 6, 3, 4, 0x7AE582, 0);
    box(7, 20, 3, 5, 0x7AE582, 0); box(22, 20, 3, 5, 0x7AE582, 0); box(13, 20, 6, 3, 0x7AE582, 0);
    box(10, 13, 3, 3, DK, 0); box(19, 13, 3, 3, DK, 0);
  } else if (is("pacman")) {
    circ(16, 16, 12, 0xFFD60A); tri(16, 16, 30, 6, 30, 26, DK); circ(14, 9, 2, DK);
  } else if (is("dino")) {
    box(8, 12, 14, 12, 0x80ED99, 2); box(16, 4, 12, 10, 0x80ED99, 2); box(23, 7, 2, 2, DK, 0);
    box(3, 14, 6, 4, 0x80ED99, 1); box(10, 24, 4, 6, 0x80ED99, 1); box(17, 24, 4, 6, 0x80ED99, 1); box(2, 30, 28, 1, 0x5A6A9A, 0);
  } else if (is("flappy")) {
    box(24, 0, 6, 10, 0x4CD964, 1); box(24, 20, 6, 12, 0x4CD964, 1);
    circ(12, 15, 8, 0xFFD60A); circ(15, 12, 3, WH); circ(16, 12, 1, DK); box(19, 16, 6, 3, 0xFF9F1C, 1);
  } else if (is("shooter")) {
    tri(16, 3, 7, 22, 25, 22, 0x35D0FF); box(14, 22, 4, 6, 0xFF9F1C, 1);
    box(4, 6, 2, 6, 0xFFE066, 0); box(26, 10, 2, 6, 0xFFE066, 0);
  } else if (is("blocks")) {
    box(5, 5, 7, 7, 0x9B5DE5, 1); box(12, 5, 7, 7, 0x9B5DE5, 1); box(19, 5, 7, 7, 0x9B5DE5, 1); box(12, 12, 7, 7, 0x9B5DE5, 1);
    box(5, 21, 7, 7, 0x2EC4B6, 1); box(12, 21, 7, 7, 0x2EC4B6, 1); box(19, 21, 7, 7, 0xFFB347, 1);
  } else if (is("g2048")) {
    box(3, 3, 12, 12, 0xEDE0C8, 3); box(17, 3, 12, 12, 0xF2B179, 3); box(3, 17, 12, 12, 0xF59563, 3); box(17, 17, 12, 12, 0xF67C5F, 3);
  } else if (is("memory")) {
    box(3, 6, 12, 20, 0xFF5D8F, 3); box(17, 6, 12, 20, 0x2A3566, 3); circ(23, 16, 4, 0xFFD166); circ(9, 16, 3, WH);
  } else if (is("lights")) {
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) circ(7 + c * 9, 7 + r * 9, 4, ((r + c) & 1) ? 0x3A4570 : 0xFFD166);
  } else if (is("mines")) {
    box(3, 3, 26, 26, 0x8D99AE, 4); circ(16, 16, 6, 0x1F2937);
    line(16, 7, 16, 25, 2, 0x1F2937); line(7, 16, 25, 16, 2, 0x1F2937); line(10, 10, 22, 22, 2, 0x1F2937); line(22, 10, 10, 22, 2, 0x1F2937);
    circ(14, 14, 2, 0xFF4D5E);
  } else if (is("ttt")) {
    box(11, 3, 2, 26, WH, 1); box(19, 3, 2, 26, WH, 1); box(3, 11, 26, 2, WH, 1); box(3, 19, 26, 2, WH, 1);
    line(4, 4, 10, 10, 2, 0xFF5D8F); line(10, 4, 4, 10, 2, 0xFF5D8F); circ(24, 24, 3, 0xFFD166);
  } else if (is("c4")) {
    box(2, 4, 28, 24, 0x3A86FF, 4);
    static const uint32_t C[9] = {0xFF4D5E, 0x1B2A5A, 0xFFD60A, 0x1B2A5A, 0xFF4D5E, 0xFFD60A, 0xFFD60A, 0xFF4D5E, 0x1B2A5A};
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) circ(8 + c * 8, 10 + r * 8, 3, C[r * 3 + c]);
  } else if (is("whack")) {
    box(5, 22, 22, 7, 0x1A0F08, 3); circ(16, 16, 8, 0x9C7A4B); box(6, 21, 20, 4, 0x1A0F08, 2);
    circ(13, 13, 1, DK); circ(19, 13, 1, DK); circ(16, 17, 2, 0xFF9AA2);
    box(25, 3, 3, 13, 0xB0804A, 1); box(21, 2, 11, 6, 0xE5E7EB, 2);
  } else if (is("frogger")) {
    box(8, 10, 16, 14, 0x57CC99, 5); circ(11, 9, 3, 0x57CC99); circ(21, 9, 3, 0x57CC99);
    circ(11, 9, 1, DK); circ(21, 9, 1, DK); box(4, 20, 5, 7, 0x57CC99, 2); box(23, 20, 5, 7, 0x57CC99, 2);
  } else if (is("doodle")) {
    box(10, 5, 12, 13, 0xF4A261, 4); box(13, 9, 2, 2, DK, 0); box(18, 9, 2, 2, DK, 0);
    box(12, 18, 2, 5, 0xF4A261, 0); box(18, 18, 2, 5, 0xF4A261, 0); box(4, 26, 24, 4, 0x5AD26E, 2);
  } else if (is("airhockey")) {
    circ(16, 16, 4, WH); circ(8, 8, 6, 0xFF4D5E); circ(8, 8, 3, 0xA02030); circ(24, 24, 6, 0x35D0FF); circ(24, 24, 3, 0x1F6F8B);
  } else if (is("slide")) {
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) if (r * 3 + c != 8) box(3 + c * 9, 3 + r * 9, 8, 8, 0x8E5BD9 + (r * 3 + c) * 0x050A02, 2);
  } else if (is("simon")) {
    box(3, 3, 12, 12, 0xFF4757, 3); box(17, 3, 12, 12, 0x2ED573, 3); box(3, 17, 12, 12, 0x3742FA, 3); box(17, 17, 12, 12, 0xFFD32A, 3);
  } else if (is("reversi")) {
    box(3, 3, 26, 26, 0x2A9D8F, 3); circ(11, 11, 5, 0x111111); circ(21, 11, 5, WH); circ(11, 21, 5, WH); circ(21, 21, 5, 0x111111);
  } else if (is("match3")) {
    circ(9, 9, 6, 0xFF4D6D); box(17, 4, 11, 11, 0x4CC9F0, 3); tri(9, 17, 3, 28, 15, 28, 0xFFD60A);
    tri(22, 17, 28, 23, 22, 29, 0x9B5DE5); tri(22, 17, 16, 23, 22, 29, 0xB88CFF);
  } else if (is("slicer")) {
    circ(14, 17, 10, 0xFF9F1C); circ(11, 14, 3, 0xFFD39B); box(14, 3, 3, 6, 0x4CD964, 1); tri(17, 5, 24, 4, 19, 9, 0x4CD964);
    line(3, 29, 29, 5, 3, WH);
  } else if (is("asteroids")) {
    circ(12, 13, 9, 0x8D99AE); circ(9, 10, 2, 0x6B7280); circ(15, 16, 3, 0x6B7280);
    tri(24, 16, 30, 30, 18, 30, 0x35D0FF);
  } else if (is("sudoku")) {
    box(3, 3, 26, 26, 0x1B2A5A, 3); box(11, 3, 1, 26, WH, 0); box(20, 3, 1, 26, WH, 0); box(3, 11, 26, 1, WH, 0); box(3, 20, 26, 1, WH, 0);
    box(5, 5, 5, 5, 0x35D0FF, 1); box(22, 13, 5, 5, 0xFFD60A, 1); box(13, 22, 5, 5, 0xFF5D8F, 1); box(13, 13, 5, 5, 0x4CD964, 1);
  } else {
    circ(16, 16, 11, 0x35D0FF);
  }
}
