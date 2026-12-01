#include "game.h"
#include "game_manager.h"

namespace {
const int N = 8, CS = 28, OX = 8, OY = 8;
const uint16_t BG = rgb(8, 14, 32), BOARD = rgb(20, 110, 60), LINE = rgb(10, 70, 38);
const int WGT[8][8] = {{100,-20,10,5,5,10,-20,100},{-20,-40,-2,-2,-2,-2,-40,-20},{10,-2,5,1,1,5,-2,10},{5,-2,1,0,0,1,-2,5},
                       {5,-2,1,0,0,1,-2,5},{10,-2,5,1,1,5,-2,10},{-20,-40,-2,-2,-2,-2,-40,-20},{100,-20,10,5,5,10,-20,100}};
const int DIRS[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
}

// Reversi / Othello. You are black and move first. Tap a highlighted square.
class Reversi : public RetroGame {
  int b[N][N];                 // 0 empty, 1 you, 2 AI
  bool turnPlayer = true, over = false, newBest = false, dBoard = true, dHud = true, dOver = false;
  int aiWait = 0, nYou = 2, nAi = 2;
  uint32_t best = 0;

  int flipsDir(int r, int c, int who, int dr, int dc) {
    int k = 0, rr = r + dr, cc = c + dc;
    while (rr >= 0 && rr < N && cc >= 0 && cc < N && b[rr][cc] == 3 - who) { k++; rr += dr; cc += dc; }
    if (k && rr >= 0 && rr < N && cc >= 0 && cc < N && b[rr][cc] == who) return k;
    return 0;
  }
  int flipCount(int r, int c, int who) {
    if (b[r][c]) return 0;
    int t = 0;
    for (int d = 0; d < 8; d++) t += flipsDir(r, c, who, DIRS[d][0], DIRS[d][1]);
    return t;
  }
  void place(int r, int c, int who) {
    for (int d = 0; d < 8; d++) {
      int k = flipsDir(r, c, who, DIRS[d][0], DIRS[d][1]);
      for (int i = 1; i <= k; i++) b[r + DIRS[d][0] * i][c + DIRS[d][1] * i] = who;
    }
    b[r][c] = who;
    count(); dBoard = true; dHud = true;
  }
  bool hasMove(int who) { for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (flipCount(r, c, who)) return true; return false; }
  void count() { nYou = nAi = 0; for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) { if (b[r][c] == 1) nYou++; else if (b[r][c] == 2) nAi++; } }
  void finish() {
    over = true; dOver = true; dBoard = true;
    newBest = GameManager::submitScore("reversi", nYou);
    if (newBest) best = nYou;
  }
  void advance(int justMoved) {
    int next = 3 - justMoved;
    if (hasMove(next)) turnPlayer = (next == 1);
    else if (hasMove(justMoved)) turnPlayer = (justMoved == 1);      // opponent passes
    else { finish(); return; }
    if (!turnPlayer) aiWait = 500;
    dBoard = true; dHud = true;
  }
  void aiMove() {
    int mr = -1, mc = -1, bestS = -100000, cnt = 0;
    int mode = settings().diff;
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) {
      int f = flipCount(r, c, 2);
      if (!f) continue;
      int sc = mode == 0 ? random(100) : (mode == 1 ? f * 10 + random(5) : WGT[r][c] * 3 + f);
      if (sc > bestS) { bestS = sc; mr = r; mc = c; }
      cnt++;
    }
    if (mr >= 0) place(mr, mc, 2);
    advance(2);
  }
  void reset() {
    memset(b, 0, sizeof(b));
    b[3][3] = b[4][4] = 2; b[3][4] = b[4][3] = 1;
    turnPlayer = true; over = newBest = false; aiWait = 0;
    count(); dBoard = dHud = true; dOver = false;
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("reversi"); reset(); return true; }
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    if (!turnPlayer || aiWait) return;
    int c = (x - OX) / CS, r = (y - OY) / CS;
    if (x < OX || y < OY || c < 0 || c >= N || r < 0 || r >= N) return;
    if (!flipCount(r, c, 1)) return;
    place(r, c, 1);
    advance(1);
  }
  void onUpdate(uint32_t dt) override {
    if (over || turnPlayer || !aiWait) return;
    aiWait -= (int)dt;
    if (aiWait <= 0) { aiWait = 0; aiMove(); }
  }
  void onRender(LGFX &g) override {
    if (!dBoard && !dHud && !dOver) return;
    g.startWrite();
    if (dBoard) {
      g.fillRect(0, 0, 240, 240, BG);
      g.fillRoundRect(OX - 3, OY - 3, N * CS + 6, N * CS + 6, 6, BOARD);
      for (int i = 0; i <= N; i++) {
        g.fillRect(OX + i * CS, OY, 1, N * CS, LINE);
        g.fillRect(OX, OY + i * CS, N * CS, 1, LINE);
      }
      for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) {
        int cx = OX + c * CS + CS / 2, cy = OY + r * CS + CS / 2;
        if (b[r][c] == 1) g.fillCircle(cx, cy, 11, rgb(15, 15, 15));
        else if (b[r][c] == 2) g.fillCircle(cx, cy, 11, rgb(245, 245, 245));
        else if (turnPlayer && !over && flipCount(r, c, 1)) g.fillCircle(cx, cy, 3, rgb(255, 230, 90));
      }
      dBoard = false; if (over) dOver = true;
    }
    if (dHud) {
      hudPair(g, 50, "YOU", nYou); hudPair(g, 90, "AI", nAi); hudPair(g, 130, "BEST", best);
      hudText(g, 176, turnPlayer ? "Your turn" : "AI thinks", accent565());
      dHud = false;
    }
    if (dOver) { overlayResult(g, nYou > nAi ? "YOU WIN!" : (nYou < nAi ? "YOU LOSE" : "DRAW"), nYou > nAi && newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createReversi() { return new Reversi(); }
