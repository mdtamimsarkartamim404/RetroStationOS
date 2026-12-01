#include "game.h"
#include "game_manager.h"

namespace {
const int N = 8, CS = 28, OX = 8, OY = 8, TYPES = 6;
const uint16_t BG = rgb(8, 14, 32), CELLBG = rgb(18, 28, 60);
const uint16_t GC[TYPES] = {rgb(255, 77, 109), rgb(76, 201, 240), rgb(255, 214, 10), rgb(76, 217, 100), rgb(155, 93, 229), rgb(255, 159, 28)};
}

// Gem Swap (match-3): swipe a gem towards a neighbour (or tap two neighbouring gems) to swap them.
class Match3 : public RetroGame {
  int g[N][N];
  bool mark[N][N];
  int selR = -1, selC = -1, phase = 0, timerMs = 0, combo = 1, moves = 25, sw[4] = {0, 0, 0, 0};
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, dBoard = true, dHud = true, dOver = false;

  bool findMatches() {
    bool any = false;
    memset(mark, 0, sizeof(mark));
    for (int r = 0; r < N; r++) for (int c = 0; c < N - 2; c++)
      if (g[r][c] >= 0 && g[r][c] == g[r][c + 1] && g[r][c] == g[r][c + 2]) { mark[r][c] = mark[r][c + 1] = mark[r][c + 2] = true; any = true; }
    for (int c = 0; c < N; c++) for (int r = 0; r < N - 2; r++)
      if (g[r][c] >= 0 && g[r][c] == g[r + 1][c] && g[r][c] == g[r + 2][c]) { mark[r][c] = mark[r + 1][c] = mark[r + 2][c] = true; any = true; }
    return any;
  }
  void clearMarked() {
    int n = 0;
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (mark[r][c]) { g[r][c] = -1; n++; }
    score += n * 10 * combo; dHud = true;
  }
  void collapse() {
    for (int c = 0; c < N; c++) {
      int tmp[N], n = 0;
      for (int r = N - 1; r >= 0; r--) if (g[r][c] >= 0) tmp[n++] = g[r][c];
      for (int i = 0; i < n; i++) g[N - 1 - i][c] = tmp[i];
      for (int i = n; i < N; i++) g[N - 1 - i][c] = random(TYPES);
    }
  }
  void swapCells(int r1, int c1, int r2, int c2) { int t = g[r1][c1]; g[r1][c1] = g[r2][c2]; g[r2][c2] = t; }
  bool hasMove() {
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) {
      if (c + 1 < N) { swapCells(r, c, r, c + 1); bool m = findMatches(); swapCells(r, c, r, c + 1); if (m) return true; }
      if (r + 1 < N) { swapCells(r, c, r + 1, c); bool m = findMatches(); swapCells(r, c, r + 1, c); if (m) return true; }
    }
    return false;
  }
  void fillBoard() {
    do {
      for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) {
        int v;
        do { v = random(TYPES); }
        while ((c >= 2 && g[r][c - 1] == v && g[r][c - 2] == v) || (r >= 2 && g[r - 1][c] == v && g[r - 2][c] == v));
        g[r][c] = v;
      }
    } while (!hasMove());
    memset(mark, 0, sizeof(mark));
  }
  void reset() {
    fillBoard();
    selR = selC = -1; phase = 0; combo = 1; moves = dmi(30, 25, 20); score = 0;
    over = newBest = false; dBoard = dHud = true; dOver = false;
  }
  void trySwap(int r1, int c1, int r2, int c2) {
    selR = selC = -1;
    swapCells(r1, c1, r2, c2);
    sw[0] = r1; sw[1] = c1; sw[2] = r2; sw[3] = c2;
    if (findMatches()) { moves--; combo = 1; phase = 1; timerMs = 220; dHud = true; }
    else { phase = 3; timerMs = 260; }                     // invalid move: swap back
    dBoard = true;
  }
  void finish() {
    over = true; dOver = true; dBoard = true;
    newBest = GameManager::submitScore("match3", score);
    if (newBest) best = score;
  }
  void drawGem(LGFX &g2, int r, int c) {
    int x = OX + c * CS, y = OY + r * CS, cx = x + CS / 2, cy = y + CS / 2, t = g[r][c];
    g2.fillRoundRect(x + 1, y + 1, CS - 2, CS - 2, 5, (r == selR && c == selC) ? rgb(60, 80, 140) : CELLBG);
    if (t < 0) return;
    uint16_t col = mark[r][c] ? rgb(255, 255, 255) : GC[t];
    switch (t) {
      case 0: g2.fillCircle(cx, cy, 10, col); break;
      case 1: g2.fillRoundRect(cx - 9, cy - 9, 18, 18, 4, col); break;
      case 2: g2.fillTriangle(cx, cy - 11, cx - 10, cy, cx + 10, cy, col); g2.fillTriangle(cx, cy + 11, cx - 10, cy, cx + 10, cy, col); break;
      case 3: g2.fillTriangle(cx, cy - 10, cx - 11, cy + 9, cx + 11, cy + 9, col); break;
      case 4: g2.fillCircle(cx, cy, 10, col); g2.fillCircle(cx, cy, 4, CELLBG); break;
      default: g2.fillRoundRect(cx - 11, cy - 4, 22, 8, 3, col); g2.fillRoundRect(cx - 4, cy - 11, 8, 22, 3, col); break;
    }
    if (!mark[r][c]) g2.fillCircle(cx - 4, cy - 4, 2, rgb(255, 255, 255));
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("match3"); reset(); return true; }
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    if (phase != 0) return;
    int c = (x - OX) / CS, r = (y - OY) / CS;
    if (x < OX || y < OY || c < 0 || c >= N || r < 0 || r >= N) return;
    if (selR >= 0 && abs(selR - r) + abs(selC - c) == 1) { trySwap(selR, selC, r, c); return; }
    selR = r; selC = c; dBoard = true;
  }
  void onSwipe(int dir) override {
    if (over || phase != 0 || selR < 0) return;
    int r = selR, c = selC;
    if (dir == IN_UP) r--; else if (dir == IN_DOWN) r++; else if (dir == IN_LEFT) c--; else if (dir == IN_RIGHT) c++;
    if (r < 0 || r >= N || c < 0 || c >= N) return;
    trySwap(selR, selC, r, c);
  }
  void onUpdate(uint32_t dt) override {
    if (phase == 0 || over) return;
    timerMs -= (int)dt;
    if (timerMs > 0) return;
    if (phase == 3) { swapCells(sw[0], sw[1], sw[2], sw[3]); phase = 0; memset(mark, 0, sizeof(mark)); dBoard = true; return; }
    clearMarked(); collapse(); dBoard = true;                 // phase 1: remove, drop, refill
    if (findMatches()) { combo++; timerMs = 220; return; }    // cascade
    phase = 0;
    if (moves <= 0) finish();
    else if (!hasMove()) { fillBoard(); }
  }
  void onRender(LGFX &g) override {
    if (!dBoard && !dHud && !dOver) return;
    g.startWrite();
    if (dBoard) {
      g.fillRect(0, 0, 240, 240, BG);
      for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) drawGem(g, r, c);
      dBoard = false; if (over) dOver = true;
    }
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "MOVES", moves > 0 ? moves : 0); hudPair(g, 130, "BEST", best); dHud = false; }
    if (dOver) { overlayResult(g, "GAME OVER", newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createMatch3() { return new Match3(); }
