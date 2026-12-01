#include "game.h"
#include "game_manager.h"

namespace {
const int OX = 12, OY = 12, CELL = 72;
const uint16_t BG = rgb(8, 30, 20), HOLE = rgb(20, 12, 8), MOLE = rgb(150, 105, 60), NOSE = rgb(240, 130, 140);
}

class Whack : public RetroGame {
  int mole = -1, moleMs = 0, spawnMs = 500, timeLeft = 30000, lastSec = 30;
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, dBoard = true, dHud = true, dOver = false;

  void reset() {
    mole = -1; moleMs = 0; spawnMs = 500; timeLeft = 30000; lastSec = 30; score = 0;
    over = newBest = false; dBoard = true; dHud = true; dOver = false;
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("whack"); reset(); return true; }
  void onInput(int) override {}
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    int c = (x - OX) / CELL, r = (y - OY) / CELL;
    if (x < OX || y < OY || c < 0 || c > 2 || r < 0 || r > 2) return;
    if (mole == r * 3 + c) { score++; mole = -1; spawnMs = 150; dBoard = true; dHud = true; }
  }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    timeLeft -= (int)dt;
    if (timeLeft <= 0) {
      timeLeft = 0; over = true; mole = -1; dBoard = true; dOver = true;
      newBest = GameManager::submitScore("whack", score);
      if (newBest) best = score;
    }
    int sec = (timeLeft + 999) / 1000;
    if (sec != lastSec) { lastSec = sec; dHud = true; }
    if (over) return;
    if (mole >= 0) {
      moleMs -= (int)dt;
      if (moleMs <= 0) { mole = -1; spawnMs = 200 + random(300); dBoard = true; }
    } else {
      spawnMs -= (int)dt;
      if (spawnMs <= 0) {
        mole = random(9);
        int d = dmi(1200, 900, 700) - (int)score * 12, mn = dmi(550, 350, 260); moleMs = d < mn ? mn : d;
        dBoard = true;
      }
    }
  }
  void onRender(LGFX &g) override {
    if (!dBoard && !dHud && !dOver) return;
    g.startWrite();
    if (dBoard) {
      g.fillRect(0, 0, 240, 240, BG);
      for (int i = 0; i < 9; i++) {
        int cx = OX + (i % 3) * CELL + CELL / 2, cy = OY + (i / 3) * CELL + CELL / 2;
        g.fillEllipse(cx, cy + 14, 26, 12, HOLE);
        if (i == mole) {
          g.fillCircle(cx, cy, 22, MOLE);
          g.fillRect(cx - 22, cy + 8, 44, 14, BG);                 // sinks into the hole
          g.fillEllipse(cx, cy + 14, 26, 12, HOLE);
          g.fillCircle(cx, cy, 20, MOLE);
          g.fillRect(cx - 24, cy + 10, 48, 16, BG);
          g.fillEllipse(cx, cy + 14, 24, 10, HOLE);
          g.fillCircle(cx - 8, cy - 5, 3, rgb(0, 0, 0));
          g.fillCircle(cx + 8, cy - 5, 3, rgb(0, 0, 0));
          g.fillCircle(cx, cy + 3, 4, NOSE);
        }
      }
      dBoard = false; if (over) dOver = true;
    }
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "TIME", (timeLeft + 999) / 1000); dHud = false; }
    if (dOver) { overlayResult(g, "TIME UP", newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createWhack() { return new Whack(); }
