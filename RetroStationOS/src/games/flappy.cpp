#include <math.h>
#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, BX = 60, BSZ = 14, PWD = 30, NP = 3, SPACING = 110;
const uint16_t BG = rgb(8, 14, 32), PIPE = rgb(60, 200, 110), CAP = rgb(110, 240, 150), BIRD = rgb(255, 215, 60);
struct Pipe { float x; int gy; bool passed; };
}

class Flappy : public RetroGame {
  Tiler tiler;
  Pipe p[NP];
  int gapPx = 78;
  float pipeV = 100;
  float by = 110, vy = 0;
  uint32_t score = 0, best = 0;
  bool started = false, over = false, newBest = false, dHud = true, dOver = false;

  int newGap() { return random(30, H - 30 - gapPx); }
  void reset() {
    by = 110; vy = 0; score = 0; started = false; over = newBest = false;
    for (int i = 0; i < NP; i++) { p[i].x = W + 40 + i * SPACING; p[i].gy = newGap(); p[i].passed = false; }
    dHud = true; dOver = false; tiler.markAll();
  }
  void flap() {
    if (over) { reset(); return; }
    if (!started) tiler.mark(40, 50, 160, 24);
    started = true; vy = -230;
  }
  void die() {
    over = true; dOver = true;
    newBest = GameManager::submitScore("flappy", score);
    if (newBest) best = score;
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    gapPx = dmi(96, 78, 64); pipeV = dmf(88, 100, 122);
    best = GameManager::highScore("flappy"); reset(); return true;
  }
  void onTouch(int, int) override { flap(); }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    if (!started) { by = 110 + sinf(millis() / 250.0f) * 6; return; }   // idle bob until the first tap
    vy += 720.0f * s; by += vy * s;
    for (int i = 0; i < NP; i++) {
      p[i].x -= pipeV * s;
      if (p[i].x + PWD < 0) { p[i].x += NP * SPACING; p[i].gy = newGap(); p[i].passed = false; }
      if (!p[i].passed && p[i].x + PWD < BX) { p[i].passed = true; score++; dHud = true; }
      if (BX + BSZ > p[i].x && BX < p[i].x + PWD && (by < p[i].gy || by + BSZ > p[i].gy + gapPx)) { die(); return; }
    }
    if (by < 0 || by + BSZ > H) die();
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    for (int i = 0; i < NP; i++) { int x = (int)p[i].x; if (x < W && x + PWD + 2 > 0) tiler.add(x - 2, 0, PWD + 4, H); }
    tiler.add(BX - 2, (int)by - 2, BSZ + 4, BSZ + 4);
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int i = 0; i < NP; i++) {
        int x = (int)p[i].x;
        if (!cv.hit(x - 2, 0, PWD + 4, H)) continue;
        cv.fillRect(x, 0, PWD, p[i].gy, PIPE);
        cv.fillRect(x - 2, p[i].gy - 8, PWD + 4, 8, CAP);
        cv.fillRect(x, p[i].gy + gapPx, PWD, H - p[i].gy - gapPx, PIPE);
        cv.fillRect(x - 2, p[i].gy + gapPx, PWD + 4, 8, CAP);
      }
      int by0 = (int)by;
      if (cv.hit(BX, by0, BSZ, BSZ)) { cv.fillRoundRect(BX, by0, BSZ, BSZ, 4, BIRD); cv.fillRect(BX + 9, by0 + 3, 3, 3, BG); }
      if (!started && !over && cv.hit(40, 50, 160, 24)) cv.text("TAP TO FLAP", 120, 56, rgb(255, 255, 255), BG);
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "BEST", best > score ? best : score); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createFlappy() { return new Flappy(); }
