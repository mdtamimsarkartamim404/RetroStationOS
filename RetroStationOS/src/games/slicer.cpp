#include <math.h>
#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, NF = 10, R = 16, NT = 8;
const uint16_t BG = rgb(14, 12, 30);
const uint16_t FC[5] = {rgb(255, 77, 94), rgb(255, 159, 28), rgb(126, 217, 87), rgb(255, 224, 102), rgb(155, 93, 229)};
struct Fr { float x, y, vx, vy, sl; int type; bool a, sliced, bomb; };
}

// Fruit Slicer: drag your finger across fruit to slice it. Do not slice the bombs. Missing fruit costs a life.
class Slicer : public RetroGame {
  Tiler tiler;
  Fr f[NF];
  int tx[NT], ty[NT], tl[NT], lastX = 0, lastY = 0, lives = 3;
  bool blade = false;
  float spawnMs = 600;
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void reset() {
    for (int i = 0; i < NF; i++) f[i].a = false;
    for (int i = 0; i < NT; i++) tl[i] = 0;
    lives = dmi(5, 3, 2); score = 0; spawnMs = 600; blade = false;
    over = newBest = false; dHud = true; dOver = false; tiler.markAll();
  }
  void spawn() {
    for (int i = 0; i < NF; i++) if (!f[i].a) {
      f[i].a = true; f[i].sliced = false; f[i].sl = 0;
      f[i].x = (float)random(30, 210); f[i].y = H + 20;
      f[i].vx = (float)random(-60, 61); f[i].vy = -(float)random(340, 440);
      f[i].bomb = random(100) < dmi(10, 15, 24);
      f[i].type = random(5);
      return;
    }
  }
  void hurt() {
    lives--; dHud = true;
    if (lives <= 0) {
      over = true; dOver = true;
      newBest = GameManager::submitScore("slicer", score);
      if (newBest) best = score;
    }
  }
  static float segDist(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    float t = l2 > 0 ? ((px - ax) * dx + (py - ay) * dy) / l2 : 0;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    float cx = ax + t * dx - px, cy = ay + t * dy - py;
    return sqrtf(cx * cx + cy * cy);
  }
  void addTrail(int x, int y) {
    for (int i = NT - 1; i > 0; i--) { tx[i] = tx[i - 1]; ty[i] = ty[i - 1]; tl[i] = tl[i - 1]; }
    tx[0] = x; ty[0] = y; tl[0] = 160;
  }
  void cut(int x, int y) {
    for (int i = 0; i < NF; i++) {
      if (!f[i].a || f[i].sliced) continue;
      if (segDist(f[i].x, f[i].y, lastX, lastY, x, y) > R + 3) continue;
      f[i].sliced = true; f[i].sl = 0;
      if (f[i].bomb) hurt(); else { score++; dHud = true; }
      if (over) return;
    }
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("slicer"); reset(); return true;
  }
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    blade = true; lastX = x; lastY = y; addTrail(x, y);
  }
  void onTouchMove(int x, int y) override {
    if (over || !blade) return;
    cut(x, y);
    addTrail(x, y);
    lastX = x; lastY = y;
  }
  void onRelease(int, int) override { blade = false; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    for (int i = 0; i < NT; i++) if (tl[i] > 0) tl[i] -= (int)dt;
    spawnMs -= dt;
    if (spawnMs <= 0) {
      int n = 1 + random(3);
      for (int k = 0; k < n; k++) spawn();
      spawnMs = dmi(1200, 900, 680) + random(300);
    }
    for (int i = 0; i < NF; i++) {
      if (!f[i].a) continue;
      f[i].vy += 420.0f * s; f[i].x += f[i].vx * s; f[i].y += f[i].vy * s;
      if (f[i].sliced) { f[i].sl += s; if (f[i].sl > 0.8f || f[i].y > H + 40) f[i].a = false; }
      else if (f[i].y > H + 30 && f[i].vy > 0) {
        f[i].a = false;
        if (!f[i].bomb) { hurt(); if (over) return; }
      }
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    for (int i = 0; i < NF; i++) if (f[i].a) tiler.add((int)f[i].x - R - 22, (int)f[i].y - R - 8, 2 * R + 44, 2 * R + 16);
    for (int i = 0; i < NT - 1; i++) if (tl[i] > 0 && tl[i + 1] > 0) {
      int x0 = tx[i] < tx[i + 1] ? tx[i] : tx[i + 1], y0 = ty[i] < ty[i + 1] ? ty[i] : ty[i + 1];
      tiler.add(x0 - 3, y0 - 3, abs(tx[i] - tx[i + 1]) + 6, abs(ty[i] - ty[i + 1]) + 6);
    }
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int i = 0; i < NF; i++) {
        if (!f[i].a) continue;
        int x = (int)f[i].x, y = (int)f[i].y;
        if (!cv.hit(x - R - 22, y - R - 8, 2 * R + 44, 2 * R + 16)) continue;
        if (f[i].bomb) {
          if (!f[i].sliced) {
            cv.fillCircle(x, y, R - 2, rgb(30, 30, 40)); cv.fillCircle(x - 5, y - 5, 3, rgb(90, 90, 110));
            cv.fillRect(x - 1, y - R - 4, 3, 6, rgb(190, 160, 90)); cv.fillCircle(x, y - R - 5, 3, rgb(255, 120, 30));
          } else cv.fillCircle(x, y, R + (int)(f[i].sl * 40), rgb(255, 140, 40));
        } else if (!f[i].sliced) {
          cv.fillCircle(x, y, R, FC[f[i].type]); cv.fillCircle(x - 5, y - 6, 3, rgb(255, 255, 255));
          cv.fillRect(x - 1, y - R - 4, 3, 6, rgb(90, 160, 70));
        } else {
          int off = 3 + (int)(f[i].sl * 50);
          cv.fillCircle(x - off, y + (int)(f[i].sl * 20), R - 3, FC[f[i].type]);
          cv.fillCircle(x + off, y + (int)(f[i].sl * 20), R - 3, FC[f[i].type]);
          cv.fillCircle(x - off, y + (int)(f[i].sl * 20), R - 8, rgb(255, 240, 200));
          cv.fillCircle(x + off, y + (int)(f[i].sl * 20), R - 8, rgb(255, 240, 200));
        }
      }
      for (int i = 0; i < NT - 1; i++) if (tl[i] > 0 && tl[i + 1] > 0) {
        cv.line(tx[i], ty[i], tx[i + 1], ty[i + 1], rgb(255, 255, 255));
        cv.line(tx[i] + 1, ty[i], tx[i + 1] + 1, ty[i + 1], rgb(160, 220, 255));
        cv.line(tx[i], ty[i] + 1, tx[i + 1], ty[i + 1] + 1, rgb(160, 220, 255));
      }
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "LIVES", lives); hudPair(g, 130, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createSlicer() { return new Slicer(); }
