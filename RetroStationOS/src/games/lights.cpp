#include "game.h"
#include "game_manager.h"

namespace {
const uint16_t BG = rgb(8, 14, 32), ON = rgb(255, 215, 80), OFF = rgb(24, 34, 70);
}

class LightsOut : public RetroGame {
  bool on[5][5];
  uint32_t moves = 0, score = 0, best = 0;
  bool over = false, newBest = false, dBoard = true, dHud = true, dOver = false;

  void press(int r, int c) {
    static const int D[5][2] = {{0,0},{1,0},{-1,0},{0,1},{0,-1}};
    for (int k = 0; k < 5; k++) {
      int rr = r + D[k][0], cc = c + D[k][1];
      if (rr >= 0 && rr < 5 && cc >= 0 && cc < 5) on[rr][cc] = !on[rr][cc];
    }
  }
  bool solved() { for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) if (on[r][c]) return false; return true; }
  void reset() {
    memset(on, 0, sizeof(on));
    int n = dmi(4, 8, 14) + random(4);
    for (int i = 0; i < n; i++) press(random(5), random(5));   // always solvable
    if (solved()) press(2, 2);
    moves = 0; score = 0; over = newBest = false; dBoard = true; dHud = true; dOver = false;
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("lights"); reset(); return true; }
  void onInput(int) override {}
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    int c = (x - 10) / 44, r = (y - 10) / 44;
    if (x < 10 || y < 10 || c < 0 || c > 4 || r < 0 || r > 4) return;
    press(r, c); moves++; dBoard = true; dHud = true;
    if (solved()) {
      over = true; dOver = true;
      score = moves >= 29 ? 10 : 300 - moves * 10;
      newBest = GameManager::submitScore("lights", score);
      if (newBest) best = score;
    }
  }
  void onUpdate(uint32_t) override {}
  void onRender(LGFX &g) override {
    if (!dBoard && !dHud && !dOver) return;
    g.startWrite();
    if (dBoard) {
      g.fillRect(0, 0, 240, 240, BG);
      for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++)
        g.fillRoundRect(10 + c * 44, 10 + r * 44, 40, 40, 6, on[r][c] ? ON : OFF);
      dBoard = false; if (over) dOver = true;
    }
    if (dHud) { hudPair(g, 50, "MOVES", moves); hudPair(g, 90, "BEST", best); dHud = false; }
    if (dOver) { overlayResult(g, "ALL OFF!", newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createLightsOut() { return new LightsOut(); }
