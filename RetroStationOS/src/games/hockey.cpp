#include <math.h>
#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, RS = 14, RP = 8, GL = 80, GR = 160, WIN = 7;
const uint16_t BG = rgb(12, 24, 52), LINE = rgb(40, 70, 130);
}

// Air Hockey: drag your striker (bottom half). First to 7 goals wins.
class Hockey : public RetroGame {
  Tiler tiler;
  float sx = 120, sy = 200, tx = 120, ty = 200, svx = 0, svy = 0;     // player striker + target + velocity
  float ax = 120, ay = 40, avx = 0, avy = 0;                          // AI striker
  float bx = 120, by = 120, bvx = 0, bvy = 0;                         // puck
  float aiSpeed = 140;
  int pScore = 0, aScore = 0, wait = 700;
  uint32_t best = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
  void serve(bool towardsPlayer) { bx = 120; by = towardsPlayer ? 150 : 90; bvx = bvy = 0; wait = 700; }
  void reset() {
    sx = tx = 120; sy = ty = 200; ax = 120; ay = 40; pScore = aScore = 0;
    over = newBest = false; dHud = true; dOver = false; serve(true); tiler.markAll();
  }
  void goal(bool player) {
    if (player) pScore++; else aScore++;
    dHud = true;
    if (pScore >= WIN || aScore >= WIN) {
      over = true; dOver = true;
      newBest = GameManager::submitScore("airhockey", pScore);
      if (newBest) best = pScore;
    } else serve(!player);
  }
  void collide(float cx, float cy, float cvx, float cvy, float r) {   // puck vs striker
    float dx = bx - cx, dy = by - cy, d = sqrtf(dx * dx + dy * dy), minD = r + RP;
    if (d >= minD || d < 0.001f) return;
    float nx = dx / d, ny = dy / d;
    bx = cx + nx * minD; by = cy + ny * minD;
    float rvx = bvx - cvx, rvy = bvy - cvy, vn = rvx * nx + rvy * ny;
    if (vn < 0) { bvx -= 1.9f * vn * nx; bvy -= 1.9f * vn * ny; }
    float sp = sqrtf(bvx * bvx + bvy * bvy);
    if (sp > 420) { bvx *= 420 / sp; bvy *= 420 / sp; }
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    aiSpeed = dmf(100, 140, 205);
    best = GameManager::highScore("airhockey"); reset(); return true;
  }
  void onTouch(int x, int y) override { if (over) { reset(); return; } tx = x; ty = y; }
  void onTouchMove(int x, int y) override { tx = x; ty = y; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    // player striker follows the finger (bottom half only)
    float nx = clampf(tx, RS, W - RS), ny = clampf(ty, H / 2 + RS, H - RS);
    float mx = clampf(nx - sx, -900 * s, 900 * s), my = clampf(ny - sy, -900 * s, 900 * s);
    svx = mx / s; svy = my / s; sx += mx; sy += my;
    // AI striker
    float gx = bx, gy = 40;
    if (by < H / 2 + 10) { gy = clampf(by - 18, RS, H / 2 - RS); if (bvy < 0 && by > ay) gy = ay; }
    float amx = clampf(gx - ax, -aiSpeed * s, aiSpeed * s), amy = clampf(gy - ay, -aiSpeed * s, aiSpeed * s);
    avx = amx / s; avy = amy / s; ax = clampf(ax + amx, RS, W - RS); ay = clampf(ay + amy, RS, H / 2 - RS);
    if (wait > 0) { wait -= (int)dt; return; }
    bx += bvx * s; by += bvy * s;
    float fr = powf(0.55f, s);              // gentle friction
    bvx *= fr; bvy *= fr;
    collide(sx, sy, svx, svy, RS);
    collide(ax, ay, avx, avy, RS);
    if (bx < RP) { bx = RP; bvx = -bvx * 0.9f; }
    if (bx > W - RP) { bx = W - RP; bvx = -bvx * 0.9f; }
    if (by < RP) {
      if (bx > GL && bx < GR) { goal(true); return; }
      by = RP; bvy = -bvy * 0.9f;
    }
    if (by > H - RP) {
      if (bx > GL && bx < GR) { goal(false); return; }
      by = H - RP; bvy = -bvy * 0.9f;
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    tiler.add((int)bx - RP - 1, (int)by - RP - 1, RP * 2 + 2, RP * 2 + 2);
    tiler.add((int)sx - RS - 1, (int)sy - RS - 1, RS * 2 + 2, RS * 2 + 2);
    tiler.add((int)ax - RS - 1, (int)ay - RS - 1, RS * 2 + 2, RS * 2 + 2);
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      cv.fillRect(0, 119, W, 2, LINE);
      cv.fillCircle(120, 120, 30, LINE); cv.fillCircle(120, 120, 28, BG);
      cv.fillRect(0, 119, W, 2, LINE);
      cv.fillRect(GL, 0, GR - GL, 4, rgb(255, 255, 255));
      cv.fillRect(GL, H - 4, GR - GL, 4, rgb(255, 255, 255));
      cv.fillRect(0, 0, 3, H, LINE); cv.fillRect(W - 3, 0, 3, H, LINE);
      cv.fillRect(0, 0, GL, 3, LINE); cv.fillRect(GR, 0, W - GR, 3, LINE);
      cv.fillRect(0, H - 3, GL, 3, LINE); cv.fillRect(GR, H - 3, W - GR, 3, LINE);
      cv.fillCircle((int)ax, (int)ay, RS, rgb(235, 70, 80)); cv.fillCircle((int)ax, (int)ay, RS - 5, rgb(160, 30, 40));
      cv.fillCircle((int)sx, (int)sy, RS, accent565()); cv.fillCircle((int)sx, (int)sy, RS - 5, rgb(20, 60, 90));
      cv.fillCircle((int)bx, (int)by, RP, rgb(250, 250, 250));
      if (over) overlayCv(cv, pScore >= WIN ? "YOU WIN!" : "YOU LOSE", newBest);
    });
    if (dHud) { hudPair(g, 50, "YOU", pScore); hudPair(g, 90, "AI", aScore); hudPair(g, 130, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createHockey() { return new Hockey(); }
