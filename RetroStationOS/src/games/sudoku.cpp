#include "game.h"
#include "game_manager.h"

namespace {
const uint16_t BG = rgb(8, 14, 32), CELL = rgb(20, 32, 70), GIVEN = rgb(34, 50, 100), SELC = rgb(70, 100, 190), BAD = rgb(120, 30, 40);
const int OX = 6, OY = 6, CS = 20;
}

// Sudoku: tap a square, then tap a number below. Tap the same number again to clear it.
class Sudoku : public RetroGame {
  uint8_t sol[81], g[81], ord[81][9], tried[81];
  bool given[81];
  int sel = -1;
  uint32_t elapsed = 0, score = 0, best = 0;
  int secs = 0;
  bool over = false, newBest = false, dBoard = true, dHud = true, dOver = false;

  bool okAt(int i, int d) {
    int r = i / 9, c = i % 9, br = r / 3 * 3, bc = c / 3 * 3;
    for (int k = 0; k < 9; k++) {
      if (sol[r * 9 + k] == d && r * 9 + k != i) return false;
      if (sol[k * 9 + c] == d && k * 9 + c != i) return false;
      int rr = br + k / 3, cc = bc + k % 3;
      if (sol[rr * 9 + cc] == d && rr * 9 + cc != i) return false;
    }
    return true;
  }
  void generate() {                    // iterative randomised backtracking: always a valid full grid
    memset(sol, 0, sizeof(sol)); memset(tried, 0, sizeof(tried));
    int i = 0;
    while (i < 81) {
      if (tried[i] == 0) {
        for (int k = 0; k < 9; k++) ord[i][k] = k + 1;
        for (int k = 8; k > 0; k--) { int j = random(k + 1); uint8_t t = ord[i][k]; ord[i][k] = ord[i][j]; ord[i][j] = t; }
      }
      sol[i] = 0;
      bool placed = false;
      while (tried[i] < 9) { int d = ord[i][tried[i]++]; if (okAt(i, d)) { sol[i] = d; placed = true; break; } }
      if (placed) i++; else { tried[i] = 0; sol[i] = 0; i--; if (i < 0) { memset(tried, 0, sizeof(tried)); i = 0; } }
    }
  }
  bool conflict(int i) {
    int v = g[i]; if (!v) return false;
    int r = i / 9, c = i % 9, br = r / 3 * 3, bc = c / 3 * 3;
    for (int k = 0; k < 9; k++) {
      if (r * 9 + k != i && g[r * 9 + k] == v) return true;
      if (k * 9 + c != i && g[k * 9 + c] == v) return true;
      int rr = br + k / 3, cc = bc + k % 3;
      if (rr * 9 + cc != i && g[rr * 9 + cc] == v) return true;
    }
    return false;
  }
  bool solved() { for (int i = 0; i < 81; i++) if (!g[i] || conflict(i)) return false; return true; }
  void reset() {
    generate();
    memcpy(g, sol, 81);
    int clues = dmi(40, 32, 26), remove = 81 - clues;
    while (remove > 0) { int i = random(81); if (g[i]) { g[i] = 0; remove--; } }
    for (int i = 0; i < 81; i++) given[i] = g[i] != 0;
    sel = -1; elapsed = 0; secs = 0; over = newBest = false; dBoard = dHud = true; dOver = false;
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("sudoku"); reset(); return true; }
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    if (x >= OX && y >= OY && x < OX + 9 * CS && y < OY + 9 * CS) {          // pick a square
      sel = ((y - OY) / CS) * 9 + (x - OX) / CS; dBoard = true; return;
    }
    if (y >= 194 && y < 230 && sel >= 0 && !given[sel]) {                    // number pad
      int d = (x - 4) / 26 + 1;
      if (x < 4 || d < 1 || d > 9) return;
      g[sel] = (g[sel] == d) ? 0 : d; dBoard = true;
      if (solved()) {
        over = true; dOver = true;
        score = secs >= 1100 ? 100 : 1200 - secs;
        newBest = GameManager::submitScore("sudoku", score);
        if (newBest) best = score;
      }
    }
  }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    elapsed += dt;
    int s = elapsed / 1000;
    if (s != secs) { secs = s; dHud = true; }
  }
  void onRender(LGFX &gd) override {
    if (!dBoard && !dHud && !dOver) return;
    gd.startWrite();
    if (dBoard) {
      gd.fillRect(0, 0, 240, 240, BG);
      for (int i = 0; i < 81; i++) {
        int r = i / 9, c = i % 9, x = OX + c * CS, y = OY + r * CS;
        uint16_t col = given[i] ? GIVEN : CELL;
        if (conflict(i)) col = BAD;
        if (i == sel) col = SELC;
        gd.fillRect(x + 1, y + 1, CS - 1, CS - 1, col);
        if (g[i]) {
          char s[2] = {(char)('0' + g[i]), 0};
          gd.setFont(&lgfx::fonts::Font2);
          gd.setTextColor(given[i] ? rgb(255, 255, 255) : accent565(), col);
          gd.drawCenterString(s, x + CS / 2, y + 2);
        }
      }
      for (int k = 0; k <= 9; k += 3) {                                       // thick box lines
        gd.fillRect(OX + k * CS - 1, OY, 2, 9 * CS + 1, rgb(120, 150, 230));
        gd.fillRect(OX, OY + k * CS - 1, 9 * CS + 1, 2, rgb(120, 150, 230));
      }
      for (int d = 0; d < 9; d++) {                                           // number pad
        int x = 4 + d * 26;
        gd.fillRoundRect(x, 196, 24, 32, 6, card565());
        char s[2] = {(char)('1' + d), 0};
        gd.setFont(&lgfx::fonts::Font4);
        gd.setTextColor(rgb(255, 255, 255), card565());
        gd.drawCenterString(s, x + 12, 202);
      }
      dBoard = false; if (over) dOver = true;
    }
    if (dHud) { hudPair(gd, 50, "TIME", secs); hudPair(gd, 90, "BEST", best); dHud = false; }
    if (dOver) { overlayResult(gd, "SOLVED!", newBest); dOver = false; }
    gd.endWrite();
  }
  void onExit() override {}
};

RetroGame *createSudoku() { return new Sudoku(); }
