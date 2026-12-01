#include "game.h"
#include "game_manager.h"

namespace {
const int OX = 12, OY = 12, CELL = 72;
const uint16_t BG = rgb(8, 14, 32), LINE = rgb(53, 208, 255), XC = rgb(255, 120, 150), OC = rgb(250, 220, 60);
const int WINS[8][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
}

class TicTacToe : public RetroGame {
  int cell[9];                 // 0 empty, 1 player X, 2 computer O
  int result = 0;              // 0 playing, 1 win, 2 lose, 3 draw
  uint32_t streak = 0, best = 0, aiWait = 0;
  bool newBest = false, dBoard = true, dHud = true, dOver = false;

  int winner() {
    for (int i = 0; i < 8; i++) {
      int a = cell[WINS[i][0]];
      if (a && a == cell[WINS[i][1]] && a == cell[WINS[i][2]]) return a;
    }
    for (int i = 0; i < 9; i++) if (!cell[i]) return 0;
    return 3;
  }
  int findLine(int who) {      // empty square that completes a line for `who`, or -1
    for (int i = 0; i < 8; i++) {
      int cnt = 0, empty = -1;
      for (int k = 0; k < 3; k++) { int v = cell[WINS[i][k]]; if (v == who) cnt++; else if (!v) empty = WINS[i][k]; }
      if (cnt == 2 && empty >= 0) return empty;
    }
    return -1;
  }
  void aiMove() {
    int m = -1;
    if (random(100) >= dmi(45, 20, 0)) {          // chance of a random (weak) move depends on difficulty
      m = findLine(2);
      if (m < 0) m = findLine(1);
      if (m < 0 && !cell[4]) m = 4;
      if (m < 0) { static const int pref[8] = {0, 2, 6, 8, 1, 3, 5, 7}; for (int i = 0; i < 8; i++) if (!cell[pref[i]]) { m = pref[i]; break; } }
    }
    if (m < 0) { int n = 0, fr[9]; for (int i = 0; i < 9; i++) if (!cell[i]) fr[n++] = i; m = fr[random(n)]; }
    cell[m] = 2;
    dBoard = true;
    check();
  }
  void check() {
    int w = winner();
    if (!w) return;
    result = (w == 1) ? 1 : (w == 2 ? 2 : 3);
    if (result == 1) {
      streak++;
      newBest = GameManager::submitScore("ttt", streak);
      if (newBest) best = streak;
    } else if (result == 2) streak = 0;
    dOver = true; dHud = true;
  }
  void reset() {
    memset(cell, 0, sizeof(cell)); result = 0; aiWait = 0; newBest = false;
    dBoard = true; dOver = false; dHud = true;
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("ttt"); streak = 0; reset(); return true; }
  void onInput(int) override {}
  void onTouch(int x, int y) override {
    if (result) { reset(); return; }
    if (aiWait) return;
    int cx = (x - OX) / CELL, cy = (y - OY) / CELL;
    if (x < OX || y < OY || cx < 0 || cx > 2 || cy < 0 || cy > 2) return;
    int i = cy * 3 + cx;
    if (cell[i]) return;
    cell[i] = 1; dBoard = true;
    check();
    if (!result) aiWait = 350;
  }
  void onUpdate(uint32_t dt) override {
    if (aiWait) { if (dt >= aiWait) { aiWait = 0; aiMove(); } else aiWait -= dt; }
  }
  void onRender(LGFX &g) override {
    if (!dBoard && !dHud && !dOver) return;
    g.startWrite();
    if (dBoard) {
      g.fillRect(0, 0, 240, 240, BG);
      for (int i = 1; i < 3; i++) {
        g.fillRect(OX + i * CELL - 1, OY, 3, CELL * 3, LINE);
        g.fillRect(OX, OY + i * CELL - 1, CELL * 3, 3, LINE);
      }
      for (int i = 0; i < 9; i++) {
        int cx = OX + (i % 3) * CELL + CELL / 2, cy = OY + (i / 3) * CELL + CELL / 2;
        if (cell[i] == 1) {
          for (int d = -1; d <= 1; d++) {
            g.drawLine(cx - 20 + d, cy - 20, cx + 20 + d, cy + 20, XC);
            g.drawLine(cx - 20 + d, cy + 20, cx + 20 + d, cy - 20, XC);
          }
        } else if (cell[i] == 2) {
          for (int r = 20; r <= 22; r++) g.drawCircle(cx, cy, r, OC);
        }
      }
      dBoard = false;
      if (result) dOver = true;
    }
    if (dHud) { hudPair(g, 50, "STREAK", streak); hudPair(g, 90, "BEST", best); dHud = false; }
    if (dOver) {
      overlayResult(g, result == 1 ? "YOU WIN!" : (result == 2 ? "YOU LOSE" : "DRAW"), result == 1 && newBest);
      dOver = false;
    }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createTicTacToe() { return new TicTacToe(); }
