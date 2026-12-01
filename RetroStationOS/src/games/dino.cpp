#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, GY = 190, DXP = 30, DW = 20, DH = 24, NO = 3;
const uint16_t BG = rgb(8, 14, 32), GROUND = rgb(90, 110, 170), DINO = rgb(130, 235, 160), CAC = rgb(60, 190, 100), CLOUD = rgb(30, 44, 90);
struct Obs { float x; int w, h; bool a; };
}

// Touch: tap = jump, swipe down = fast fall.
class Dino : public RetroGame {
  Tiler tiler;
  Obs ob[NO];
  float y = GY - DH, vy = 0, speed = 150, dist = 0, spawnCd = 150, groundOff = 0, cloudX[3] = {30, 120, 200};
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void reset() {
    y = GY - DH; vy = 0; speed = 150; dist = 0; spawnCd = 150; score = 0;
    for (int i = 0; i < NO; i++) ob[i].a = false;
    over = newBest = false; dHud = true; dOver = false; tiler.markAll();
  }
  bool onGround() { return y >= GY - DH - 0.5f; }
  void die() {
    over = true; dOver = true;
    newBest = GameManager::submitScore("dino", score);
    if (newBest) best = score;
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("dino"); reset(); return true;
  }
  void onTouch(int, int) override {
    if (over) { reset(); return; }
    if (onGround()) vy = -440;
  }
  void onSwipe(int in) override { if (in == IN_DOWN && !over && !onGround()) vy = 700; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    vy += 1500.0f * s; y += vy * s;
    if (y >= GY - DH) { y = GY - DH; vy = 0; }
    speed = dmf(125.0f, 150.0f, 185.0f) + score * 0.35f; if (speed > 340) speed = 340;
    dist += speed * s; groundOff += speed * s;
    uint32_t ns = (uint32_t)(dist / 10);
    if (ns != score) { score = ns; dHud = true; }
    for (int i = 0; i < 3; i++) { cloudX[i] -= speed * 0.2f * s; if (cloudX[i] < -30) cloudX[i] = W + 10; }
    spawnCd -= speed * s;
    if (spawnCd <= 0) {
      for (int i = 0; i < NO; i++) if (!ob[i].a) {
        ob[i].a = true; ob[i].x = W + 10;
        ob[i].w = random(3) == 0 ? random(26, 40) : random(10, 20);
        ob[i].h = random(22, 38);
        break;
      }
      spawnCd = random(150, 280) + speed * 0.45f + dmf(50.0f, 0.0f, -25.0f);
    }
    for (int i = 0; i < NO; i++) if (ob[i].a) {
      ob[i].x -= speed * s;
      if (ob[i].x + ob[i].w < 0) { ob[i].a = false; continue; }
      float ax = DXP + 3, ay = y + 3, aw = DW - 6, ah = DH - 6;
      float bx = ob[i].x + 2, by = GY - ob[i].h + 2, bw = ob[i].w - 4, bh = ob[i].h - 2;
      if (ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by) { die(); return; }
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    bool legs = ((int)(dist / 14)) & 1;
    tiler.add(DXP - 3, (int)y - 3, DW + 6, DH + 6);
    for (int i = 0; i < NO; i++) if (ob[i].a) tiler.add((int)ob[i].x - 6, GY - ob[i].h - 2, ob[i].w + 12, ob[i].h + 4);
    for (int i = 0; i < 3; i++) tiler.add((int)cloudX[i] - 1, 40 + i * 28 - 1, 36, 12);
    tiler.add(0, GY - 2, W, 20);                                  // scrolling ground
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int i = 0; i < 3; i++) if (cv.hit((int)cloudX[i], 40 + i * 28, 34, 10)) cv.fillRoundRect((int)cloudX[i], 40 + i * 28, 34, 10, 5, CLOUD);
      if (cv.hit(0, GY, W, 20)) {
        cv.fillRect(0, GY, W, 2, GROUND);
        for (int x = -((int)groundOff % 40); x < W; x += 40) cv.fillRect(x, GY + 8, 12, 2, GROUND);
        for (int x = -((int)(groundOff * 1.3f) % 56); x < W; x += 56) cv.fillRect(x + 20, GY + 16, 6, 2, GROUND);
      }
      for (int i = 0; i < NO; i++) if (ob[i].a) {
        int x = (int)ob[i].x, h = ob[i].h, w = ob[i].w, top = GY - h;
        if (!cv.hit(x - 6, top - 2, w + 12, h + 4)) continue;
        int stems = w > 24 ? 2 : 1;
        for (int k = 0; k < stems; k++) {
          int sx = x + (stems == 1 ? (w - 8) / 2 : (k == 0 ? 0 : w - 8));
          cv.fillRoundRect(sx, top + (k ? 6 : 0), 8, h - (k ? 6 : 0), 3, CAC);
          cv.fillRect(sx - 4, top + 10 + (k ? 6 : 0), 4, 3, CAC);
          cv.fillRect(sx - 4, top + 6 + (k ? 6 : 0), 3, 7, CAC);
        }
      }
      int dy = (int)y;
      if (cv.hit(DXP, dy, DW, DH)) {
        cv.fillRect(DXP + 4, dy + 6, 14, 14, DINO);
        cv.fillRect(DXP + 10, dy, 10, 10, DINO);
        cv.fillRect(DXP + 16, dy + 2, 2, 2, BG);
        cv.fillRect(DXP, dy + 10, 6, 4, DINO);
        if (onGround() && !over) {
          cv.fillRect(DXP + 5, dy + 20, 4, legs ? 4 : 2, DINO);
          cv.fillRect(DXP + 13, dy + 20, 4, legs ? 2 : 4, DINO);
        } else { cv.fillRect(DXP + 5, dy + 20, 4, 4, DINO); cv.fillRect(DXP + 13, dy + 20, 4, 4, DINO); }
      }
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "BEST", best > score ? best : score); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createDino() { return new Dino(); }
