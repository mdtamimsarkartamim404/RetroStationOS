#include <math.h>
#include "game.h"
#include "game_manager.h"

namespace {
const int T = 16, W = 240, H = 240, NL = 10;
const uint16_t GRASS = rgb(30, 110, 60), RIVER = rgb(20, 60, 150), ROAD = rgb(40, 42, 52), GOAL = rgb(20, 70, 40), LOG = rgb(150, 95, 45);
const uint16_t CARS[5] = {rgb(235, 70, 70), rgb(250, 200, 50), rgb(90, 160, 255), rgb(240, 130, 220), rgb(240, 240, 240)};
struct Lane { int row; float speed; int w, spacing, n; bool isLog; float phase; };
const int SLOTX[5] = {24, 72, 120, 168, 216};
}

// Frogger. Swipe (or tap = up) to hop. Cross the road, ride the logs, reach the five homes.
class Frogger : public RetroGame {
  Tiler tiler;
  Lane ln[NL];
  float fx = 112;
  int frow = 14, minRow = 14, lives = 3, level = 1;
  float speedMul = 1;
  bool slot[5];
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void setupLanes() {
    static const struct { int row; float sp; int w, sep; bool lg; } L[NL] = {
      {1, 40, 64, 120, true}, {2, -55, 48, 110, true}, {3, 65, 80, 150, true}, {4, -35, 56, 100, true}, {5, 50, 64, 130, true},
      {7, -60, 24, 100, false}, {8, 80, 32, 130, false}, {9, -45, 24, 90, false}, {10, 95, 40, 160, false}, {11, -70, 24, 110, false}};
    for (int i = 0; i < NL; i++) {
      ln[i].row = L[i].row; ln[i].speed = L[i].sp; ln[i].w = L[i].w; ln[i].spacing = L[i].sep; ln[i].isLog = L[i].lg;
      ln[i].n = (W + L[i].w) / L[i].sep + 2;
      ln[i].phase = (float)random(L[i].sep * ln[i].n);
    }
  }
  float objX(const Lane &l, int i) const {                 // left edge of object i
    float loop = (float)(l.n * l.spacing);
    float b = fmodf(l.phase + i * l.spacing, loop);
    if (b < 0) b += loop;
    return b - l.w;
  }
  void respawn() { fx = 112; frow = 14; minRow = 14; tiler.markAll(); }
  void die() {
    lives--; dHud = true;
    if (lives <= 0) {
      over = true; dOver = true;
      newBest = GameManager::submitScore("frogger", score);
      if (newBest) best = score;
    } else respawn();
  }
  void reset() {
    setupLanes();
    lives = dmi(5, 3, 2); level = 1; speedMul = dmf(0.75f, 1.0f, 1.3f); score = 0;
    for (int i = 0; i < 5; i++) slot[i] = false;
    over = newBest = false; dHud = true; dOver = false;
    respawn();
  }
  int laneOfRow(int r) { for (int i = 0; i < NL; i++) if (ln[i].row == r) return i; return -1; }
  void hop(int dx, int dy) {
    if (over) return;
    fx += dx * T; frow += dy;
    if (frow > 14) frow = 14;
    if (dy < 0 && frow < minRow) { minRow = frow; score += 10; dHud = true; }
    if (fx < 0 || fx > W - 16) { die(); return; }
    if (frow == 0) {                                          // home row
      int cx = (int)fx + 8, hit = -1;
      for (int i = 0; i < 5; i++) if (abs(cx - SLOTX[i]) <= 14) hit = i;
      if (hit < 0 || slot[hit]) { die(); return; }
      slot[hit] = true; score += 50; dHud = true;
      tiler.mark(0, 0, W, T);
      bool all = true;
      for (int i = 0; i < 5; i++) if (!slot[i]) all = false;
      if (all) { score += 100; level++; speedMul *= 1.15f; for (int i = 0; i < 5; i++) slot[i] = false; }
      respawn();
    }
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("frogger"); reset(); return true;
  }
  void onTouch(int, int) override { if (over) { reset(); return; } hop(0, -1); }    // tap = forward
  void onSwipe(int dir) override {
    if (dir == IN_UP) hop(0, -1); else if (dir == IN_DOWN) hop(0, 1);
    else if (dir == IN_LEFT) hop(-1, 0); else if (dir == IN_RIGHT) hop(1, 0);
  }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    for (int i = 0; i < NL; i++) ln[i].phase += ln[i].speed * speedMul * s;
    int li = laneOfRow(frow);
    if (li >= 0) {
      Lane &l = ln[li];
      float fl = fx + 2, fr = fx + 14;
      bool onLog = false, hitCar = false;
      for (int k = 0; k < l.n; k++) {
        float x = objX(l, k);
        if (l.isLog) { if (fl >= x && fr <= x + l.w) onLog = true; }
        else if (fr > x + 2 && fl < x + l.w - 2) hitCar = true;
      }
      if (l.isLog) {
        if (!onLog) { die(); return; }
        fx += l.speed * speedMul * s;                         // ride the log
        if (fx < 0 || fx > W - 16) { die(); return; }
      } else if (hitCar) { die(); return; }
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    for (int i = 0; i < NL; i++) for (int k = 0; k < ln[i].n; k++) tiler.add((int)objX(ln[i], k) - 1, ln[i].row * T, ln[i].w + 2, T);
    tiler.add((int)fx - 1, frow * T, 18, T);
    if (dOver) tiler.markAll();
    tiler.flush(g, GRASS, [&](Cv &cv) {
      for (int r = 0; r < 15; r++) {
        if (!cv.hit(0, r * T, W, T)) continue;
        uint16_t col = r == 0 ? GOAL : (r <= 5 ? RIVER : (r == 6 || r >= 12 ? GRASS : ROAD));
        cv.fillRect(0, r * T, W, T, col);
      }
      for (int i = 0; i < 5; i++) if (cv.hit(SLOTX[i] - 14, 0, 28, T)) {
        cv.fillRoundRect(SLOTX[i] - 14, 1, 28, T - 2, 4, slot[i] ? rgb(80, 220, 90) : rgb(10, 40, 25));
      }
      for (int i = 0; i < NL; i++) {
        const Lane &l = ln[i];
        if (!cv.hit(0, l.row * T, W, T)) continue;
        for (int k = 0; k < l.n; k++) {
          int x = (int)objX(l, k);
          if (!cv.hit(x, l.row * T, l.w, T)) continue;
          if (l.isLog) cv.fillRoundRect(x, l.row * T + 2, l.w, T - 4, 5, LOG);
          else {
            cv.fillRoundRect(x, l.row * T + 2, l.w, T - 4, 3, CARS[i % 5]);
            cv.fillRect(l.speed > 0 ? x + l.w - 5 : x + 2, l.row * T + 4, 3, T - 8, rgb(30, 40, 60));
          }
        }
      }
      if (cv.hit((int)fx, frow * T, 16, T)) {
        int x = (int)fx, y = frow * T;
        cv.fillRoundRect(x + 2, y + 2, 12, 12, 4, rgb(90, 230, 70));
        cv.fillRect(x + 4, y + 3, 3, 3, rgb(255, 255, 255));
        cv.fillRect(x + 9, y + 3, 3, 3, rgb(255, 255, 255));
      }
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "LIVES", lives); hudPair(g, 130, "LEVEL", level); hudPair(g, 170, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createFrogger() { return new Frogger(); }
