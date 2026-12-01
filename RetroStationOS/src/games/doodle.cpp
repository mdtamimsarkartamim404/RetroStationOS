#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, PW = 40, PH = 8, NP = 9;
const uint16_t BG = rgb(10, 20, 44);
struct Plat { float x, y, vx; int type; bool broken; };    // type 0 normal, 1 moving, 2 breakable, 3 spring
}

// Doodle Jump: drag your finger left/right to steer; you bounce automatically.
class Doodle : public RetroGame {
  Tiler tiler;
  Plat p[NP];
  float px = 120, py = 200, vy = 0, target = 120, climbed = 0;
  int gapMin = 40, gapMax = 90;
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void placeAbove(Plat &pl, float topY) {
    pl.y = topY - random(gapMin, gapMax + 1);
    pl.x = (float)random(0, W - PW);
    int r = random(100);
    pl.type = r < 15 ? 2 : (r < 35 ? 1 : (r < 42 ? 3 : 0));
    pl.vx = pl.type == 1 ? (random(2) ? 45.0f : -45.0f) : 0;
    pl.broken = false;
    if (pl.type == 2 && topY > H) pl.type = 0;
  }
  float topMost() { float m = 9999; for (int i = 0; i < NP; i++) if (p[i].y < m) m = p[i].y; return m; }
  void reset() {
    gapMin = dmi(35, 40, 55); gapMax = dmi(70, 90, 118);
    for (int i = 0; i < NP; i++) { p[i].y = H - 10 - i * 26.0f; p[i].x = (float)random(0, W - PW); p[i].type = 0; p[i].vx = 0; p[i].broken = false; }
    p[0].x = 100; p[0].y = 230;
    px = target = 120; py = 205; vy = -520; climbed = 0; score = 0;
    over = newBest = false; dHud = true; dOver = false; tiler.markAll();
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("doodle"); reset(); return true;
  }
  void onTouch(int x, int) override { if (over) { reset(); return; } target = x; }
  void onTouchMove(int x, int) override { target = x; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    float m = 420.0f * s, d = target - px;
    px += d > m ? m : (d < -m ? -m : d);
    float prevFeet = py + 16;
    vy += 900.0f * s; py += vy * s;
    for (int i = 0; i < NP; i++) {
      if (p[i].type == 1) { p[i].x += p[i].vx * s; if (p[i].x < 0) { p[i].x = 0; p[i].vx = -p[i].vx; } if (p[i].x > W - PW) { p[i].x = W - PW; p[i].vx = -p[i].vx; } }
      if (vy > 0 && !p[i].broken && prevFeet <= p[i].y + 3 && py + 16 >= p[i].y && px + 8 > p[i].x && px - 8 < p[i].x + PW) {
        if (p[i].type == 2) { p[i].broken = true; continue; }
        vy = p[i].type == 3 ? -820 : -520;
      }
    }
    if (py < 110) {                                           // camera follows the climb
      float shift = 110 - py; py = 110; climbed += shift;
      for (int i = 0; i < NP; i++) p[i].y += shift;
      uint32_t ns = (uint32_t)(climbed / 10);
      if (ns != score) { score = ns; dHud = true; }
    }
    for (int i = 0; i < NP; i++) if (p[i].y > H + 12 || (p[i].broken && p[i].y > H)) placeAbove(p[i], topMost());
    if (py > H + 10) {
      over = true; dOver = true;
      newBest = GameManager::submitScore("doodle", score);
      if (newBest) best = score;
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    for (int i = 0; i < NP; i++) if (p[i].y > -12 && p[i].y < H + 12) tiler.add((int)p[i].x - 1, (int)p[i].y - 8, PW + 2, PH + 10);
    tiler.add((int)px - 12, (int)py - 6, 24, 30);
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int i = 0; i < NP; i++) {
        int x = (int)p[i].x, y = (int)p[i].y;
        if (!cv.hit(x, y - 8, PW, PH + 8)) continue;
        uint16_t col = p[i].type == 1 ? rgb(80, 150, 255) : (p[i].type == 2 ? rgb(170, 110, 60) : rgb(90, 210, 100));
        if (p[i].broken) { cv.fillRoundRect(x, y + 4, PW / 2 - 2, 4, 2, col); cv.fillRoundRect(x + PW / 2 + 4, y + 8, PW / 2 - 4, 4, 2, col); continue; }
        cv.fillRoundRect(x, y, PW, PH, 4, col);
        if (p[i].type == 3) { cv.fillRect(x + PW / 2 - 4, y - 7, 8, 7, rgb(230, 230, 230)); cv.fillRect(x + PW / 2 - 5, y - 9, 10, 3, rgb(255, 90, 90)); }
      }
      int x = (int)px - 8, y = (int)py;
      if (cv.hit(x - 2, y - 4, 20, 24)) {
        cv.fillRoundRect(x, y, 16, 16, 5, rgb(255, 215, 70));
        cv.fillRect(x + 3, y + 4, 3, 3, rgb(20, 20, 20));
        cv.fillRect(x + 10, y + 4, 3, 3, rgb(20, 20, 20));
        cv.fillRect(x + 2, y + 16, 3, 4, rgb(255, 215, 70));
        cv.fillRect(x + 11, y + 16, 3, 4, rgb(255, 215, 70));
      }
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "HEIGHT", score); hudPair(g, 90, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createDoodle() { return new Doodle(); }
