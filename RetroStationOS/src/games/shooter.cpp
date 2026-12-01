#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, PWD = 18, PHT = 14, PYY = 218, EW = 16, EH = 14, NB = 6, NE = 8;
const uint16_t BG = rgb(8, 14, 32), SHIP = rgb(53, 208, 255), BUL = rgb(255, 230, 80), ENM = rgb(235, 60, 80);
struct Obj { float x, y, vy; bool a; };
}

class Shooter : public RetroGame {
  Tiler tiler;
  Obj bl[NB], en[NE];
  float px = 111, target = 111;
  int lives = 3;
  uint32_t score = 0, best = 0, fireAcc = 0, spawnAcc = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void reset() {
    for (int i = 0; i < NB; i++) bl[i].a = false;
    for (int i = 0; i < NE; i++) en[i].a = false;
    px = target = (W - PWD) / 2; lives = dmi(5, 3, 2); score = 0; fireAcc = spawnAcc = 0;
    over = newBest = false; dHud = true; dOver = false; tiler.markAll();
  }
  static bool hit(float ax, float ay, int aw, int ah, float bx, float by, int bw, int bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
  }
  void loseLife() {
    lives--; dHud = true;
    if (lives <= 0) {
      over = true; dOver = true;
      newBest = GameManager::submitScore("shooter", score);
      if (newBest) best = score;
    }
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("shooter"); reset(); return true;
  }
  void onTouch(int x, int) override { if (over) { reset(); return; } target = x - PWD / 2.0f; }
  void onTouchMove(int x, int) override { target = x - PWD / 2.0f; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    float m = 480.0f * s, d = target - px;
    px += d > m ? m : (d < -m ? -m : d);
    if (px < 0) px = 0; if (px > W - PWD) px = W - PWD;
    fireAcc += dt;
    if (fireAcc >= 260) {
      fireAcc = 0;
      for (int i = 0; i < NB; i++) if (!bl[i].a) { bl[i].a = true; bl[i].x = px + PWD / 2 - 1; bl[i].y = PYY - 8; break; }
    }
    uint32_t sb = (uint32_t)dmi(1150, 900, 700);
    uint32_t interval = score * 2 > sb - 350 ? 350 : sb - score * 2;
    spawnAcc += dt;
    if (spawnAcc >= interval) {
      spawnAcc = 0;
      for (int i = 0; i < NE; i++) if (!en[i].a) {
        en[i].a = true; en[i].x = (float)random(0, W - EW); en[i].y = -EH;
        float v = (50.0f + score * 0.3f) * dmf(0.75f, 1.0f, 1.3f); en[i].vy = v > 190 ? 190 : v; break;
      }
    }
    for (int i = 0; i < NB; i++) if (bl[i].a) { bl[i].y -= 360.0f * s; if (bl[i].y < -8) bl[i].a = false; }
    for (int j = 0; j < NE && !over; j++) {
      if (!en[j].a) continue;
      en[j].y += en[j].vy * s;
      if (en[j].y > H) { en[j].a = false; loseLife(); continue; }
      if (hit(en[j].x, en[j].y, EW, EH, px, PYY, PWD, PHT)) { en[j].a = false; loseLife(); continue; }
      for (int i = 0; i < NB; i++) {
        if (bl[i].a && hit(bl[i].x, bl[i].y, 3, 8, en[j].x, en[j].y, EW, EH)) {
          bl[i].a = false; en[j].a = false; score += 10; dHud = true; break;
        }
      }
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    for (int i = 0; i < NE; i++) if (en[i].a) tiler.add((int)en[i].x, (int)en[i].y, EW, EH);
    for (int i = 0; i < NB; i++) if (bl[i].a) tiler.add((int)bl[i].x, (int)bl[i].y, 3, 8);
    if (!over) tiler.add((int)px, PYY, PWD, PHT);
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int i = 0; i < NE; i++) if (en[i].a) {
        int x = (int)en[i].x, y = (int)en[i].y;
        if (!cv.hit(x, y, EW, EH)) continue;
        cv.fillRoundRect(x, y, EW, EH, 3, ENM);
        cv.fillRect(x + 3, y + 4, 3, 3, BG);
        cv.fillRect(x + 10, y + 4, 3, 3, BG);
      }
      for (int i = 0; i < NB; i++) if (bl[i].a && cv.hit((int)bl[i].x, (int)bl[i].y, 3, 8)) cv.fillRect((int)bl[i].x, (int)bl[i].y, 3, 8, BUL);
      if (!over && cv.hit((int)px, PYY, PWD, PHT)) {
        int x = (int)px;
        cv.fillTriangle(x + PWD / 2, PYY, x, PYY + PHT - 1, x + PWD - 1, PYY + PHT - 1, SHIP);
      }
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "LIVES", lives); hudPair(g, 130, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createShooter() { return new Shooter(); }
