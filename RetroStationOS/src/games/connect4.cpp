#include "game.h"
#include "game_manager.h"

namespace {
const int COLS = 7, ROWS = 6, CELL = 32, OX = 8, OY = 40;
const uint16_t BG = rgb(8, 14, 32), BOARD = rgb(30, 70, 190), HOLE = rgb(8, 14, 32),
               RED = rgb(235, 60, 70), YEL = rgb(250, 215, 50);
}

class Connect4 : public RetroGame {
  int b[ROWS][COLS];            // 0 empty, 1 player, 2 AI
  int result = 0;               // 0 playing, 1 win, 2 lose, 3 draw
  int aiWait = 0;
  uint32_t streak = 0, best = 0;
  bool newBest = false, dBoard = true, dHud = true, dOver = false;

  int dropRow(int c) { for (int r = ROWS - 1; r >= 0; r--) if (!b[r][c]) return r; return -1; }
  bool wins(int who) {
    static const int D[4][2] = {{0,1},{1,0},{1,1},{1,-1}};
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) {
      if (b[r][c] != who) continue;
      for (int d = 0; d < 4; d++) {
        int k = 1;
        for (; k < 4; k++) {
          int rr = r + D[d][0] * k, cc = c + D[d][1] * k;
          if (rr < 0 || rr >= ROWS || cc < 0 || cc >= COLS || b[rr][cc] != who) break;
        }
        if (k == 4) return true;
      }
    }
    return false;
  }
  bool full() { for (int c = 0; c < COLS; c++) if (!b[0][c]) return false; return true; }
  bool winsAt(int c, int who) {
    int r = dropRow(c); if (r < 0) return false;
    b[r][c] = who; bool w = wins(who); b[r][c] = 0; return w;
  }
  int aiPick() {
    int valid[COLS], n = 0;
    for (int c = 0; c < COLS; c++) if (dropRow(c) >= 0) valid[n++] = c;
    if (random(100) < dmi(35, 15, 3)) return valid[random(n)];
    for (int i = 0; i < n; i++) if (winsAt(valid[i], 2)) return valid[i];
    for (int i = 0; i < n; i++) if (winsAt(valid[i], 1)) return valid[i];
    int bestC = -1, bestD = 99;
    for (int i = 0; i < n; i++) {
      int c = valid[i], r = dropRow(c);
      b[r][c] = 2;
      bool bad = (r > 0) && winsAt(c, 1);     // would hand the player a win right above
      b[r][c] = 0;
      if (bad) continue;
      int d = abs(c - 3) * 2 + random(2);
      if (d < bestD) { bestD = d; bestC = c; }
    }
    return bestC >= 0 ? bestC : valid[random(n)];
  }
  void finish(int res) {
    result = res; dOver = true; dHud = true;
    if (res == 1) { streak++; newBest = GameManager::submitScore("c4", streak); if (newBest) best = streak; }
    else if (res == 2) streak = 0;
  }
  void reset() { memset(b, 0, sizeof(b)); result = 0; aiWait = 0; newBest = false; dBoard = true; dHud = true; dOver = false; }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("c4"); streak = 0; reset(); return true; }
  void onInput(int) override {}
  void onTouch(int x, int y) override {
    if (result) { reset(); return; }
    if (aiWait) return;
    int c = (x - OX) / CELL;
    if (x < OX || c < 0 || c >= COLS) return;
    int r = dropRow(c);
    if (r < 0) return;
    b[r][c] = 1; dBoard = true;
    if (wins(1)) finish(1);
    else if (full()) finish(3);
    else aiWait = 400;
  }
  void onUpdate(uint32_t dt) override {
    if (!aiWait) return;
    aiWait -= (int)dt;
    if (aiWait > 0) return;
    aiWait = 0;
    int c = aiPick(), r = dropRow(c);
    b[r][c] = 2; dBoard = true;
    if (wins(2)) finish(2);
    else if (full()) finish(3);
  }
  void onRender(LGFX &g) override {
    if (!dBoard && !dHud && !dOver) return;
    g.startWrite();
    if (dBoard) {
      g.fillRect(0, 0, 240, 240, BG);
      g.setFont(&lgfx::fonts::Font2); g.setTextColor(rgb(150, 170, 210), BG);
      g.drawCenterString("Tap a column", 120, 12);
      g.fillRoundRect(OX - 2, OY - 2, COLS * CELL + 4, ROWS * CELL + 4, 8, BOARD);
      for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) {
        int v = b[r][c];
        g.fillCircle(OX + c * CELL + CELL / 2, OY + r * CELL + CELL / 2, 13, v == 1 ? RED : (v == 2 ? YEL : HOLE));
      }
      dBoard = false; if (result) dOver = true;
    }
    if (dHud) { hudPair(g, 50, "STREAK", streak); hudPair(g, 90, "BEST", best); dHud = false; }
    if (dOver) { overlayResult(g, result == 1 ? "YOU WIN!" : (result == 2 ? "YOU LOSE" : "DRAW"), result == 1 && newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createConnect4() { return new Connect4(); }
