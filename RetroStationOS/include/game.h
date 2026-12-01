#pragma once
#include <Arduino.h>
#include "lgfx_cyd.h"
#include "pins.h"
#include "settings.h"

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// difficulty helpers: pick a value for Easy / Normal / Hard (Settings or the Mode button on the dashboard)
inline int dmi(int e, int n, int h) { int d = settings().diff; return d == 0 ? e : (d == 2 ? h : n); }
inline float dmf(float e, float n, float h) { int d = settings().diff; return d == 0 ? e : (d == 2 ? h : n); }

enum GameInput { IN_NONE = 0, IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_A, IN_BACK };

// Play area is x 0..239 (240x240), fully touch controlled.
// The right 80 px is the info panel: BACK button at the top, games print score text
// at x=246 (y 50..230) with hudPair().
class RetroGame {
public:
  virtual bool onStart(LGFX &g) = 0;
  virtual void onUpdate(uint32_t deltaMs) = 0;
  virtual void onRender(LGFX &g) = 0;
  virtual void onExit() = 0;

  virtual void onInput(int) {}              // unused (kept for old games)
  virtual void onPress(int) {}              // unused
  virtual void onTouch(int x, int y) {}     // finger down in the play area
  virtual void onTouchMove(int x, int y) {} // every frame while the finger stays down
  virtual void onRelease(int x, int y) {}   // finger up
  virtual void onSwipe(int dir) {}          // IN_UP / IN_DOWN / IN_LEFT / IN_RIGHT (>= 24 px drag)
  virtual ~RetroGame() {}
};

struct GameInfo {
  const char *id;
  const char *name;
  const char *category;
  const char *desc;
  uint32_t color;            // cover colour (0xRRGGBB) until SD artwork exists
  RetroGame *(*create)();
};

RetroGame *createSnake();
RetroGame *createPong();
RetroGame *createBreakout();
RetroGame *createBlocks();
RetroGame *create2048();
RetroGame *createTicTacToe();
RetroGame *createShooter();
RetroGame *createFlappy();
RetroGame *createMemory();
RetroGame *createConnect4();
RetroGame *createWhack();
RetroGame *createLightsOut();
RetroGame *createMines();
RetroGame *createInvaders();
RetroGame *createPacman();
RetroGame *createDino();
RetroGame *createSlide();
RetroGame *createSimon();
RetroGame *createReversi();
RetroGame *createFrogger();
RetroGame *createDoodle();
RetroGame *createHockey();
RetroGame *createMatch3();
RetroGame *createSlicer();
RetroGame *createAsteroids();
RetroGame *createSudoku();

// ---- Dirty-rectangle tile renderer -------------------------------------------------
// The 240x240 play area is split into 24x24 tiles. A game reports the rectangles of
// everything that moved (add() = current position; the previous frame's rectangles are
// remembered automatically so old positions get erased). Only tiles touched by a rectangle
// are re-composed in a tiny off-screen sprite and sent by DMA (double buffered), so a
// frame moves only a few KB instead of the whole 115 KB screen. No full-screen buffer.
constexpr int TILE_W = 24, TILE_H = 24, TILES_X = 10, TILES_Y = 10;

struct Cv {   // drawing canvas for one tile: use ABSOLUTE play-area coordinates
  lgfx::LGFX_Sprite *s; int ox, oy;
  bool hit(int x, int y, int w, int h) const { return x < ox + TILE_W && x + w > ox && y < oy + TILE_H && y + h > oy; }
  void fillRect(int x, int y, int w, int h, uint16_t c) { s->fillRect(x - ox, y - oy, w, h, c); }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) { s->fillRoundRect(x - ox, y - oy, w, h, r, c); }
  void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) { s->drawRoundRect(x - ox, y - oy, w, h, r, c); }
  void fillCircle(int x, int y, int r, uint16_t c) { s->fillCircle(x - ox, y - oy, r, c); }
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    s->fillTriangle(x0 - ox, y0 - oy, x1 - ox, y1 - oy, x2 - ox, y2 - oy, c);
  }
  void line(int x0, int y0, int x1, int y1, uint16_t c) { s->drawLine(x0 - ox, y0 - oy, x1 - ox, y1 - oy, c); }
  void text(const char *t, int cx, int y, uint16_t fg, uint16_t bg) {
    s->setFont(&lgfx::fonts::Font2); s->setTextColor(fg, bg); s->drawCenterString(t, cx - ox, y - oy);
  }
};

struct Tiler {
  static const int MAXR = 64;
  struct R { int16_t x, y, w, h; };
  lgfx::LGFX_Sprite *buf[2] = {nullptr, nullptr};
  int cur = 0, np = 0, nc = 0;
  bool all = true;
  uint8_t dirty[TILES_X * TILES_Y];
  R prevR[MAXR], curR[MAXR];

  bool begin(LGFX &g) {
    for (int i = 0; i < 2; i++) {
      buf[i] = new lgfx::LGFX_Sprite(&g);
      buf[i]->setColorDepth(16);
      if (!buf[i]->createSprite(TILE_W, TILE_H)) { end(); return false; }
    }
    memset(dirty, 1, sizeof(dirty)); np = nc = 0; all = true;
    return true;
  }
  void end() {
    for (int i = 0; i < 2; i++) if (buf[i]) { buf[i]->deleteSprite(); delete buf[i]; buf[i] = nullptr; }
  }
  void markAll() { memset(dirty, 1, sizeof(dirty)); }
  void mark(int x, int y, int w, int h) {          // flags only (events like "brick destroyed")
    if (w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w - 1, y1 = y + h - 1;
    if (x1 > 239) x1 = 239;
    if (y1 > 239) y1 = 239;
    if (x0 > x1 || y0 > y1) return;
    for (int ty = y0 / TILE_H; ty <= y1 / TILE_H; ty++)
      for (int tx = x0 / TILE_W; tx <= x1 / TILE_W; tx++) dirty[ty * TILES_X + tx] = 1;
  }
  void beginFrame() {                               // old positions of last frame become dirty
    if (all) { markAll(); all = false; }
    for (int i = 0; i < np; i++) mark(prevR[i].x, prevR[i].y, prevR[i].w, prevR[i].h);
    nc = 0;
  }
  void add(int x, int y, int w, int h) {            // object currently drawn here
    mark(x, y, w, h);
    if (nc < MAXR) curR[nc++] = {(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h};
    else all = true;                                 // too many rects: redraw everything next frame
  }
  template <class F> void flush(LGFX &g, uint16_t bg, F &&draw) {
    g.startWrite();
    for (int ty = 0; ty < TILES_Y; ty++) for (int tx = 0; tx < TILES_X; tx++) {
      if (!dirty[ty * TILES_X + tx]) continue;
      dirty[ty * TILES_X + tx] = 0;
      lgfx::LGFX_Sprite *s = buf[cur];
      s->fillSprite(bg);
      Cv cv{s, tx * TILE_W, ty * TILE_H};
      draw(cv);                                      // CPU draws this tile while DMA sends the previous one
      g.waitDMA();
      g.pushImageDMA(tx * TILE_W, ty * TILE_H, TILE_W, TILE_H, (const lgfx::swap565_t *)s->getBuffer());
      cur ^= 1;
    }
    g.waitDMA();
    g.endWrite();
    memcpy(prevR, curR, nc * sizeof(R)); np = nc;
  }
};

// ---- HUD helpers (panel x>=246) ----
inline void hudPair(LGFX &g, int y, const char *label, unsigned long v) {
  const uint16_t bg = panel565();
  char b[12];
  g.setFont(&lgfx::fonts::Font2);
  g.setTextColor(rgb(150, 170, 210), bg); g.drawString(label, 246, y);
  snprintf(b, sizeof(b), "%-7lu", v);
  g.setTextColor(rgb(255, 255, 255), bg); g.drawString(b, 246, y + 16);
}
inline void hudText(LGFX &g, int y, const char *s, uint16_t col) {
  g.setFont(&lgfx::fonts::Font2);
  g.setTextColor(col, panel565()); g.drawString(s, 246, y);
}
inline void overlayResult(LGFX &g, const char *title, bool newBest) {
  g.fillRoundRect(40, 84, 160, 72, 8, 0);
  g.drawRoundRect(40, 84, 160, 72, 8, accent565());
  g.setFont(&lgfx::fonts::Font2);
  g.setTextColor(rgb(255, 255, 255), 0);
  g.drawCenterString(title, 120, 94);
  g.drawCenterString(newBest ? "NEW BEST!" : "Tap to restart", 120, 114);
  if (newBest) g.drawCenterString("Tap to restart", 120, 132);
}
// same overlay for the tile renderer (draw it into every tile; clipping does the rest)
inline void overlayCv(Cv &cv, const char *title, bool newBest) {
  if (!cv.hit(40, 84, 160, 72)) return;
  cv.fillRoundRect(40, 84, 160, 72, 8, 0);
  cv.drawRoundRect(40, 84, 160, 72, 8, accent565());
  cv.text(title, 120, 94, rgb(255, 255, 255), 0);
  cv.text(newBest ? "NEW BEST!" : "Tap to restart", 120, 114, rgb(255, 255, 255), 0);
  if (newBest) cv.text("Tap to restart", 120, 132, rgb(255, 255, 255), 0);
}
