#include "game.h"
#include "game_manager.h"

namespace {
const int N = 20, CELL = 12, MAXLEN = N * N;
const uint16_t BG = rgb(8, 14, 32), BODY = rgb(40, 200, 110), HEAD = rgb(120, 255, 170),
               APPLE = rgb(255, 70, 90), PANEL = rgb(10, 16, 38);
}

class Snake : public RetroGame {
  uint8_t bx[MAXLEN], by[MAXLEN];
  int tail = 0, len = 0, dx = 1, dy = 0, ndx = 1, ndy = 0, ax = 0, ay = 0;
  int hx = 0, hy = 0, phx = -1, phy = -1, ex = 0, ey = 0;
  uint32_t score = 0, best = 0, acc = 0, interval = 150;
  int baseIv = 150, minIv = 70;
  bool over = false, newBest = false;
  bool full = true, dScore = true, dOver = false, dApple = false, dMove = false, dErase = false;

  bool occupied(int x, int y) {
    for (int i = 0; i < len; i++) { int k = (tail + i) % MAXLEN; if (bx[k] == x && by[k] == y) return true; }
    return false;
  }
  void placeApple() {
    for (int t = 0; t < 200; t++) {
      int x = random(N), y = random(N);
      if (!occupied(x, y)) { ax = x; ay = y; return; }
    }
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (!occupied(x, y)) { ax = x; ay = y; return; }
  }
  void reset() {
    tail = 0; len = 3;
    for (int i = 0; i < 3; i++) { bx[i] = 8 + i; by[i] = 10; }
    hx = 10; hy = 10; phx = -1;
    dx = ndx = 1; dy = ndy = 0;
    score = 0; acc = 0; interval = baseIv; over = newBest = false;
    placeApple();
    full = true; dScore = true; dOver = dApple = dMove = dErase = false;
  }
  void die() {
    over = true;
    newBest = GameManager::submitScore("snake", score);
    if (newBest) best = score;
    dOver = true; dScore = true;
  }
  void step() {
    dx = ndx; dy = ndy;
    int nx = hx + dx, ny = hy + dy;
    if (nx < 0 || ny < 0 || nx >= N || ny >= N) { die(); return; }
    bool grow = (nx == ax && ny == ay);
    for (int i = grow ? 0 : 1; i < len; i++) {   // tail cell is vacated when not growing
      int k = (tail + i) % MAXLEN;
      if (bx[k] == nx && by[k] == ny) { die(); return; }
    }
    phx = hx; phy = hy;
    if (!grow) { ex = bx[tail]; ey = by[tail]; dErase = true; tail = (tail + 1) % MAXLEN; }
    else { len++; score += 10; dScore = true; }
    int hi = (tail + len - 1) % MAXLEN;
    bx[hi] = nx; by[hi] = ny; hx = nx; hy = ny; dMove = true;
    if (grow) {
      if (len >= MAXLEN) { die(); return; }
      placeApple(); dApple = true;
      int iv = baseIv - (int)(score / 50) * 8;
      interval = iv < minIv ? minIv : iv;
    }
  }
  void cell(LGFX &g, int x, int y, uint16_t c) { g.fillRect(x * CELL + 1, y * CELL + 1, CELL - 2, CELL - 2, c); }
  void apple(LGFX &g) { g.fillCircle(ax * CELL + CELL / 2, ay * CELL + CELL / 2, 4, APPLE); }
  void text(LGFX &g, const char *s, int y, uint16_t c) {
    g.setTextColor(c, PANEL); g.drawString(s, 246, y);
  }

public:
  bool onStart(LGFX &) override { baseIv = dmi(190, 150, 110); minIv = dmi(100, 70, 50); best = GameManager::highScore("snake"); reset(); return true; }
  void onTouch(int, int) override { if (over) reset(); }
  void onSwipe(int in) override {
    if (in == IN_UP    && dy != 1)  { ndx = 0;  ndy = -1; }
    if (in == IN_DOWN  && dy != -1) { ndx = 0;  ndy = 1; }
    if (in == IN_LEFT  && dx != 1)  { ndx = -1; ndy = 0; }
    if (in == IN_RIGHT && dx != -1) { ndx = 1;  ndy = 0; }
  }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    acc += dt;
    if (acc >= interval) { acc -= interval; if (acc > interval) acc = 0; step(); }
  }
  void onRender(LGFX &g) override {
    g.startWrite();
    if (full) {
      g.fillRect(0, 0, 240, 240, BG);
      for (int i = 0; i < len; i++) { int k = (tail + i) % MAXLEN; cell(g, bx[k], by[k], BODY); }
      cell(g, hx, hy, HEAD); apple(g);
      g.setFont(&lgfx::fonts::Font2);
      text(g, "SCORE", 50, rgb(150, 170, 210));
      text(g, "BEST", 90, rgb(150, 170, 210));
      full = false; dScore = true; dApple = dMove = dErase = false;
      if (over) dOver = true;
    }
    if (dErase) { g.fillRect(ex * CELL, ey * CELL, CELL, CELL, BG); dErase = false; }
    if (dMove) { if (phx >= 0) cell(g, phx, phy, BODY); cell(g, hx, hy, HEAD); dMove = false; }
    if (dApple) { apple(g); dApple = false; }
    if (dScore) {
      char b[12];
      g.setFont(&lgfx::fonts::Font2);
      snprintf(b, sizeof(b), "%-6lu", (unsigned long)score); text(g, b, 68, rgb(255, 255, 255));
      snprintf(b, sizeof(b), "%-6lu", (unsigned long)best);  text(g, b, 108, rgb(255, 255, 255));
      dScore = false;
    }
    if (dOver) {
      g.fillRoundRect(40, 84, 160, 72, 8, rgb(0, 0, 0));
      g.drawRoundRect(40, 84, 160, 72, 8, rgb(53, 208, 255));
      g.setFont(&lgfx::fonts::Font2);
      g.setTextColor(rgb(255, 255, 255), rgb(0, 0, 0));
      g.drawCenterString("GAME OVER", 120, 94);
      g.drawCenterString(newBest ? "NEW BEST!" : "Tap to restart", 120, 114);
      if (newBest) g.drawCenterString("Tap to restart", 120, 132);
      dOver = false;
    }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createSnake() { return new Snake(); }
