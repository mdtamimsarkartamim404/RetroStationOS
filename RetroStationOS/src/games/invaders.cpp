#include <math.h>
#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, RN = 4, CN = 8, AW = 16, AH = 12, DX = 24, DY = 20, PYY = 220, PWD = 20, PHT = 10;
const uint16_t BG = rgb(8, 14, 32), SHIP = rgb(53, 208, 255);
const uint16_t ROWC[RN] = {rgb(255, 90, 140), rgb(255, 170, 60), rgb(120, 230, 120), rgb(100, 180, 255)};
const int ROWPTS[RN] = {30, 20, 20, 10};
struct Shot { float x, y; bool a; };
}

class Invaders : public RetroGame {
  Tiler tiler;
  bool alive[RN][CN];
  Shot pb[3], ab[4];
  float fx = 20, fy = 30, px = 110, target = 110;
  int dir = 1, aliveN = 0, lives = 3, wave = 1;
  uint32_t score = 0, best = 0, fireAcc = 0, bombAcc = 0, hurtMs = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void spawnWave() {
    for (int r = 0; r < RN; r++) for (int c = 0; c < CN; c++) alive[r][c] = true;
    aliveN = RN * CN; fx = 20; fy = 30; dir = 1; tiler.markAll();
    for (int i = 0; i < 3; i++) pb[i].a = false;
    for (int i = 0; i < 4; i++) ab[i].a = false;
  }
  void reset() {
    lives = dmi(5, 3, 2); score = 0; wave = 1; px = target = (W - PWD) / 2; fireAcc = bombAcc = hurtMs = 0;
    over = newBest = false; dHud = true; dOver = false;
    spawnWave();
  }
  void die() {
    over = true; dOver = true;
    newBest = GameManager::submitScore("invaders", score);
    if (newBest) best = score;
  }
  void hurt() {
    lives--; dHud = true; hurtMs = 700;
    for (int i = 0; i < 4; i++) ab[i].a = false;
    if (lives <= 0) die();
  }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("invaders"); reset(); return true;
  }
  void onTouch(int x, int) override { if (over) { reset(); return; } target = x - PWD / 2.0f; }
  void onTouchMove(int x, int) override { target = x - PWD / 2.0f; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    float m = 420.0f * s, d = target - px;
    px += d > m ? m : (d < -m ? -m : d);
    if (px < 0) px = 0; if (px > W - PWD) px = W - PWD;
    if (hurtMs > 0) hurtMs = dt >= hurtMs ? 0 : hurtMs - dt;

    fireAcc += dt;
    if (fireAcc >= 380) {
      fireAcc = 0;
      for (int i = 0; i < 3; i++) if (!pb[i].a) { pb[i].a = true; pb[i].x = px + PWD / 2 - 1; pb[i].y = PYY - 6; break; }
    }
    // formation movement
    int minC = CN, maxC = -1, maxR = -1;
    for (int r = 0; r < RN; r++) for (int c = 0; c < CN; c++) if (alive[r][c]) { if (c < minC) minC = c; if (c > maxC) maxC = c; if (r > maxR) maxR = r; }
    float speed = (16.0f + (RN * CN - aliveN) * 2.4f + wave * 6.0f) * dmf(0.75f, 1.0f, 1.3f);
    fx += dir * speed * s;
    float left = fx + minC * DX, right = fx + maxC * DX + AW;
    if (dir > 0 && right >= W - 3) { dir = -1; fy += 10; }
    else if (dir < 0 && left <= 3) { dir = 1; fy += 10; }
    if (maxR >= 0 && fy + maxR * DY + AH >= PYY) { die(); return; }

    // alien bombs
    bombAcc += dt;
    int iv = dmi(1500, 1100, 800) - wave * 90; uint32_t interval = iv < 300 ? 300 : iv;
    if (bombAcc >= interval) {
      bombAcc = 0;
      int c = random(CN), r = -1;
      for (int rr = RN - 1; rr >= 0; rr--) if (alive[rr][c]) { r = rr; break; }
      if (r >= 0) for (int i = 0; i < 4; i++) if (!ab[i].a) { ab[i].a = true; ab[i].x = fx + c * DX + AW / 2; ab[i].y = fy + r * DY + AH; break; }
    }
    for (int i = 0; i < 3; i++) if (pb[i].a) {
      pb[i].y -= 320.0f * s;
      if (pb[i].y < -8) { pb[i].a = false; continue; }
      int c = (int)((pb[i].x - fx) / DX), r = (int)((pb[i].y - fy) / DY);
      if (pb[i].x >= fx && pb[i].y >= fy && c >= 0 && c < CN && r >= 0 && r < RN && alive[r][c] &&
          (pb[i].x - fx) - c * DX < AW && (pb[i].y - fy) - r * DY < AH) {
        alive[r][c] = false; aliveN--; pb[i].a = false; score += ROWPTS[r]; dHud = true;
        if (aliveN == 0) { wave++; spawnWave(); dHud = true; }
      }
    }
    for (int i = 0; i < 4; i++) if (ab[i].a) {
      ab[i].y += (120.0f + wave * 12.0f) * s;
      if (ab[i].y > H) { ab[i].a = false; continue; }
      if (hurtMs == 0 && ab[i].x >= px && ab[i].x <= px + PWD && ab[i].y >= PYY && ab[i].y <= PYY + PHT) { ab[i].a = false; hurt(); if (over) return; }
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    int minC = CN, maxC = -1, minR = RN, maxR = -1;
    for (int r = 0; r < RN; r++) for (int c = 0; c < CN; c++) if (alive[r][c]) {
      if (c < minC) minC = c; if (c > maxC) maxC = c; if (r < minR) minR = r; if (r > maxR) maxR = r;
    }
    if (maxC >= 0) tiler.add((int)fx + minC * DX - 3, (int)fy + minR * DY - 3, (maxC - minC) * DX + AW + 8, (maxR - minR) * DY + AH + 8);
    for (int i = 0; i < 3; i++) if (pb[i].a) tiler.add((int)pb[i].x, (int)pb[i].y, 2, 8);
    for (int i = 0; i < 4; i++) if (ab[i].a) tiler.add((int)ab[i].x, (int)ab[i].y, 3, 8);
    tiler.add((int)px - 1, PYY - 1, PWD + 2, PHT + 2);
    if (dOver) tiler.markAll();
    int frame = ((int)(fx / 8)) & 1;
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int r = 0; r < RN; r++) {
        int ay = (int)fy + r * DY;
        if (!cv.hit(0, ay, W, AH)) continue;
        for (int c = 0; c < CN; c++) {
          if (!alive[r][c]) continue;
          int ax = (int)fx + c * DX;
          if (!cv.hit(ax, ay, AW, AH)) continue;
          cv.fillRoundRect(ax, ay, AW, AH - 3, 3, ROWC[r]);
          cv.fillRect(ax + 3, ay + 3, 3, 3, BG);
          cv.fillRect(ax + AW - 6, ay + 3, 3, 3, BG);
          if (frame) { cv.fillRect(ax + 1, ay + AH - 3, 3, 3, ROWC[r]); cv.fillRect(ax + AW - 4, ay + AH - 3, 3, 3, ROWC[r]); }
          else { cv.fillRect(ax + 4, ay + AH - 3, 3, 3, ROWC[r]); cv.fillRect(ax + AW - 7, ay + AH - 3, 3, 3, ROWC[r]); }
        }
      }
      for (int i = 0; i < 3; i++) if (pb[i].a && cv.hit((int)pb[i].x, (int)pb[i].y, 2, 8)) cv.fillRect((int)pb[i].x, (int)pb[i].y, 2, 8, rgb(255, 255, 255));
      for (int i = 0; i < 4; i++) if (ab[i].a && cv.hit((int)ab[i].x, (int)ab[i].y, 3, 8)) cv.fillRect((int)ab[i].x, (int)ab[i].y, 3, 8, rgb(255, 80, 80));
      if (!over && (hurtMs == 0 || ((hurtMs / 80) & 1)) && cv.hit((int)px, PYY, PWD, PHT)) {
        int x = (int)px;
        cv.fillRect(x, PYY + 4, PWD, PHT - 4, SHIP);
        cv.fillRect(x + PWD / 2 - 2, PYY, 4, 5, SHIP);
      }
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "LIVES", lives); hudPair(g, 130, "WAVE", wave); hudPair(g, 170, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createInvaders() { return new Invaders(); }
