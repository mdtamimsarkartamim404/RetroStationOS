#include <math.h>
#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, NA = 16, NB = 6;
const uint16_t BG = rgb(6, 8, 20), ROCK = rgb(170, 185, 215);
struct Ast { float x, y, vx, vy, rot, rs, rad[8]; int size; bool a; };
struct Bul { float x, y, vx, vy, life; bool a; };
inline float radOf(int size) { return size == 3 ? 17.0f : (size == 2 ? 10.0f : 6.0f); }
}

// Asteroids: drag to fly (the ship faces where it moves) - it fires automatically. Split the rocks.
class Asteroids : public RetroGame {
  Tiler tiler;
  Ast a[NA];
  Bul b[NB];
  float sx = 120, sy = 120, ang = -1.5708f, tx = 120, ty = 120;
  int lives = 3, wave = 0, invul = 0, fireAcc = 0;
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void addRock(float x, float y, int size, float spd) {
    for (int i = 0; i < NA; i++) if (!a[i].a) {
      a[i].a = true; a[i].x = x; a[i].y = y; a[i].size = size;
      float dir = random(628) / 100.0f, sp = spd * (0.6f + random(80) / 100.0f);
      a[i].vx = cosf(dir) * sp; a[i].vy = sinf(dir) * sp;
      a[i].rot = 0; a[i].rs = (random(200) - 100) / 100.0f;
      for (int k = 0; k < 8; k++) a[i].rad[k] = radOf(size) * (0.72f + random(40) / 100.0f);
      return;
    }
  }
  void newWave() {
    wave++;
    int n = wave + 2; if (n > 8) n = 8;
    for (int i = 0; i < n; i++) {
      float x, y;
      do { x = (float)random(W); y = (float)random(H); } while (fabsf(x - sx) < 60 && fabsf(y - sy) < 60);
      addRock(x, y, 3, dmf(22, 34, 50) + wave * 4);
    }
  }
  void reset() {
    for (int i = 0; i < NA; i++) a[i].a = false;
    for (int i = 0; i < NB; i++) b[i].a = false;
    sx = tx = 120; sy = ty = 120; ang = -1.5708f; lives = dmi(5, 3, 2); wave = 0; score = 0; invul = 1200; fireAcc = 0;
    over = newBest = false; dHud = true; dOver = false; tiler.markAll();
    newWave();
  }
  void hurt() {
    lives--; dHud = true; invul = 1600;
    if (lives <= 0) {
      over = true; dOver = true;
      newBest = GameManager::submitScore("asteroids", score);
      if (newBest) best = score;
    }
  }
  int liveRocks() { int n = 0; for (int i = 0; i < NA; i++) if (a[i].a) n++; return n; }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("asteroids"); reset(); return true;
  }
  void onTouch(int x, int y) override { if (over) { reset(); return; } tx = x; ty = y; }
  void onTouchMove(int x, int y) override { tx = x; ty = y; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    float dx = tx - sx, dy = ty - sy, d = sqrtf(dx * dx + dy * dy);
    if (d > 6) {
      ang = atan2f(dy, dx);
      float sp = d * 7.0f; if (sp > 170) sp = 170;
      sx += dx / d * sp * s; sy += dy / d * sp * s;
    }
    if (sx < 8) sx = 8; if (sx > W - 8) sx = W - 8; if (sy < 8) sy = 8; if (sy > H - 8) sy = H - 8;
    if (invul > 0) invul -= (int)dt;
    fireAcc += (int)dt;
    if (fireAcc >= 260) {
      fireAcc = 0;
      for (int i = 0; i < NB; i++) if (!b[i].a) {
        b[i].a = true; b[i].x = sx + cosf(ang) * 10; b[i].y = sy + sinf(ang) * 10;
        b[i].vx = cosf(ang) * 320; b[i].vy = sinf(ang) * 320; b[i].life = 0.9f; break;
      }
    }
    for (int i = 0; i < NB; i++) if (b[i].a) {
      b[i].x += b[i].vx * s; b[i].y += b[i].vy * s; b[i].life -= s;
      if (b[i].x < 0) b[i].x += W; if (b[i].x >= W) b[i].x -= W;
      if (b[i].y < 0) b[i].y += H; if (b[i].y >= H) b[i].y -= H;
      if (b[i].life <= 0) b[i].a = false;
    }
    for (int i = 0; i < NA; i++) if (a[i].a) {
      float r = radOf(a[i].size);
      a[i].x += a[i].vx * s; a[i].y += a[i].vy * s; a[i].rot += a[i].rs * s;
      if (a[i].x < -r) a[i].x = W + r; if (a[i].x > W + r) a[i].x = -r;
      if (a[i].y < -r) a[i].y = H + r; if (a[i].y > H + r) a[i].y = -r;
      for (int k = 0; k < NB; k++) if (b[k].a) {
        float ex = b[k].x - a[i].x, ey = b[k].y - a[i].y;
        if (ex * ex + ey * ey < r * r) {
          b[k].a = false; a[i].a = false;
          score += a[i].size == 3 ? 20 : (a[i].size == 2 ? 50 : 100); dHud = true;
          if (a[i].size > 1) { addRock(a[i].x, a[i].y, a[i].size - 1, 50 + wave * 5); addRock(a[i].x, a[i].y, a[i].size - 1, 50 + wave * 5); }
          break;
        }
      }
      if (a[i].a && invul <= 0) {
        float ex = sx - a[i].x, ey = sy - a[i].y;
        if (ex * ex + ey * ey < (r + 5) * (r + 5)) { hurt(); if (over) return; }
      }
    }
    if (liveRocks() == 0) newWave();
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    for (int i = 0; i < NA; i++) if (a[i].a) { int r = (int)radOf(a[i].size) + 4; tiler.add((int)a[i].x - r, (int)a[i].y - r, 2 * r, 2 * r); }
    for (int i = 0; i < NB; i++) if (b[i].a) tiler.add((int)b[i].x - 2, (int)b[i].y - 2, 5, 5);
    tiler.add((int)sx - 14, (int)sy - 14, 28, 28);
    if (dOver) tiler.markAll();
    const uint16_t shipCol = accent565();
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int i = 0; i < NA; i++) {
        if (!a[i].a) continue;
        int rr = (int)radOf(a[i].size) + 4;
        if (!cv.hit((int)a[i].x - rr, (int)a[i].y - rr, 2 * rr, 2 * rr)) continue;
        int px0 = 0, py0 = 0, fx = 0, fy = 0;
        for (int k = 0; k <= 8; k++) {
          int kk = k % 8;
          float an = a[i].rot + kk * 0.7854f;
          int px = (int)(a[i].x + cosf(an) * a[i].rad[kk]), py = (int)(a[i].y + sinf(an) * a[i].rad[kk]);
          if (k == 0) { fx = px; fy = py; } else { cv.line(px0, py0, px, py, ROCK); cv.line(px0 + 1, py0, px + 1, py, ROCK); }
          px0 = px; py0 = py;
        }
        (void)fx; (void)fy;
      }
      for (int i = 0; i < NB; i++) if (b[i].a && cv.hit((int)b[i].x - 2, (int)b[i].y - 2, 5, 5)) cv.fillRect((int)b[i].x - 1, (int)b[i].y - 1, 3, 3, rgb(255, 240, 120));
      if (!over && (invul <= 0 || ((invul / 90) & 1)) && cv.hit((int)sx - 14, (int)sy - 14, 28, 28)) {
        int nx = (int)(sx + cosf(ang) * 11), ny = (int)(sy + sinf(ang) * 11);
        int lx = (int)(sx + cosf(ang + 2.5f) * 9), ly = (int)(sy + sinf(ang + 2.5f) * 9);
        int rx = (int)(sx + cosf(ang - 2.5f) * 9), ry = (int)(sy + sinf(ang - 2.5f) * 9);
        cv.line(nx, ny, lx, ly, shipCol); cv.line(nx, ny, rx, ry, shipCol); cv.line(lx, ly, rx, ry, shipCol);
        cv.line(nx + 1, ny, lx + 1, ly, shipCol); cv.line(nx + 1, ny, rx + 1, ry, shipCol);
      }
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "LIVES", lives); hudPair(g, 130, "WAVE", wave); hudPair(g, 170, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createAsteroids() { return new Asteroids(); }
