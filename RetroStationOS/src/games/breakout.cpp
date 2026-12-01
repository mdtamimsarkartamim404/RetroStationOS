#include <math.h>
#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, COLS = 8, ROWS = 5, BY0 = 28, PW = 44, PH = 6, PY = 224, BS = 6;
const uint16_t BG = rgb(8, 14, 32), BALL = rgb(255, 255, 255), PAD = rgb(53, 208, 255);
const uint16_t ROWC[ROWS] = {rgb(230, 57, 70), rgb(255, 140, 50), rgb(250, 200, 50), rgb(60, 200, 110), rgb(50, 130, 255)};
}

class Breakout : public RetroGame {
  Tiler tiler;
  bool alive[ROWS][COLS];
  float px = 98, bx = 0, by = 0, vx = 0, vy = 0, speed = 170, target = 98;
  int lives = 3, remaining = 0;
  uint32_t score = 0, best = 0, wait = 800;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void fillBricks() {
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) alive[r][c] = true;
    remaining = ROWS * COLS;
  }
  void launch() {
    wait = 800;
    vx = (float)random(-60, 61); vy = -speed;
    bx = px + PW / 2 - BS / 2; by = PY - BS - 1;
  }
  void reset() {
    px = target = (W - PW) / 2; lives = dmi(5, 3, 2); score = 0; speed = dmf(140, 170, 215); over = newBest = false;
    fillBricks(); launch();
    dHud = true; dOver = false; tiler.markAll();
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("breakout"); reset(); return true;
  }
  void onTouch(int x, int) override { if (over) { reset(); return; } target = x - PW / 2.0f; }
  void onTouchMove(int x, int) override { target = x - PW / 2.0f; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    float m = 900.0f * s, d = target - px;
    px += d > m ? m : (d < -m ? -m : d);
    if (px < 0) px = 0; if (px > W - PW) px = W - PW;
    if (wait > 0) { wait = dt >= wait ? 0 : wait - dt; bx = px + PW / 2 - BS / 2; by = PY - BS - 1; return; }
    bx += vx * s; by += vy * s;
    if (bx < 0) { bx = 0; vx = -vx; }
    if (bx > W - BS) { bx = W - BS; vx = -vx; }
    if (by < 0) { by = 0; vy = -vy; }
    if (vy > 0 && by + BS >= PY && by + BS <= PY + PH + 6 && bx + BS >= px && bx <= px + PW) {
      by = PY - BS;
      float off = ((bx + BS / 2.0f) - (px + PW / 2.0f)) / (PW / 2.0f);
      vx = off * speed * 0.8f;
      vy = -sqrtf(speed * speed - vx * vx);
    }
    int cx = (int)(bx + BS / 2), cy = (int)(by + BS / 2);
    if (cy >= BY0 && cy < BY0 + ROWS * 12) {
      int r = (cy - BY0) / 12, c = cx / 30;
      if (c >= 0 && c < COLS && alive[r][c] && (cy - BY0) - r * 12 < 10) {
        alive[r][c] = false; remaining--; score += 10; dHud = true;
        tiler.mark(c * 30 + 1, BY0 + r * 12, 28, 10);
        vy = -vy;
        if (speed < 320) speed += 2;
        if (remaining == 0) { speed = speed * 1.08f > 320 ? 320 : speed * 1.08f; fillBricks(); launch(); tiler.markAll(); }
      }
    }
    if (by > H) {
      lives--; dHud = true;
      if (lives <= 0) {
        over = true; dOver = true;
        newBest = GameManager::submitScore("breakout", score);
        if (newBest) best = score;
      } else launch();
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    tiler.add((int)px - 2, PY - 2, PW + 4, PH + 4);
    if (!over) tiler.add((int)bx - 1, (int)by - 1, BS + 2, BS + 2);
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int r = 0; r < ROWS; r++) {
        int y = BY0 + r * 12;
        if (!cv.hit(0, y, W, 10)) continue;
        for (int c = 0; c < COLS; c++) if (alive[r][c] && cv.hit(c * 30 + 1, y, 28, 10)) cv.fillRect(c * 30 + 1, y, 28, 10, ROWC[r]);
      }
      if (cv.hit((int)px, PY, PW, PH)) cv.fillRect((int)px, PY, PW, PH, PAD);
      if (!over && cv.hit((int)bx, (int)by, BS, BS)) cv.fillRect((int)bx, (int)by, BS, BS, BALL);
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "LIVES", lives); hudPair(g, 130, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createBreakout() { return new Breakout(); }
