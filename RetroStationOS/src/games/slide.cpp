#include "game.h"
#include "game_manager.h"

namespace {
const uint16_t BG = rgb(8, 14, 32), GRID = rgb(30, 40, 78);
}

// 15-puzzle. Tap a tile in the same row or column as the gap to slide it (and the tiles in between).
class Slide : public RetroGame {
  int b[4][4], br = 3, bc = 3;
  uint32_t moves = 0, score = 0, best = 0;
  bool over = false, newBest = false, dBoard = true, dHud = true, dOver = false;

  bool solved() {
    for (int i = 0; i < 15; i++) if (b[i / 4][i % 4] != i + 1) return false;
    return true;
  }
  void swapBlank(int r, int c) { b[br][bc] = b[r][c]; b[r][c] = 0; br = r; bc = c; }
  void reset() {
    for (int i = 0; i < 16; i++) b[i / 4][i % 4] = (i + 1) % 16;
    br = bc = 3;
    int n = dmi(20, 60, 160), lastR = -1, lastC = -1;
    for (int k = 0; k < n || solved(); k++) {          // random walk of the gap: always solvable
      static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
      int d = random(4), r = br + D[d][0], c = bc + D[d][1];
      if (r < 0 || r > 3 || c < 0 || c > 3 || (r == lastR && c == lastC)) continue;
      lastR = br; lastC = bc;
      swapBlank(r, c);
    }
    moves = 0; score = 0; over = newBest = false; dBoard = true; dHud = true; dOver = false;
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("slide"); reset(); return true; }
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    int c = (x - 6) / 58, r = (y - 6) / 58;
    if (x < 6 || y < 6 || c < 0 || c > 3 || r < 0 || r > 3) return;
    if (r == br && c != bc) { int step = c > bc ? 1 : -1; while (bc != c) swapBlank(br, bc + step); }
    else if (c == bc && r != br) { int step = r > br ? 1 : -1; while (br != r) swapBlank(br + step, bc); }
    else return;
    moves++; dBoard = true; dHud = true;
    if (solved()) {
      over = true; dOver = true;
      score = moves >= 400 ? 1 : 400 - moves;
      newBest = GameManager::submitScore("slide", score);
      if (newBest) best = score;
    }
  }
  void onUpdate(uint32_t) override {}
  void onRender(LGFX &g) override {
    if (!dBoard && !dHud && !dOver) return;
    g.startWrite();
    if (dBoard) {
      g.fillRect(0, 0, 240, 240, GRID);
      for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
        int x = 6 + c * 58, y = 6 + r * 58, v = b[r][c];
        if (!v) { g.fillRoundRect(x, y, 52, 52, 6, BG); continue; }
        uint16_t col = rgb(40 + (v * 13) % 150, 90 + (v * 29) % 130, 170 + (v * 7) % 80);
        g.fillRoundRect(x, y, 52, 52, 6, col);
        char s[4]; snprintf(s, sizeof(s), "%d", v);
        g.setFont(&lgfx::fonts::Font4); g.setTextColor(rgb(255, 255, 255), col);
        g.drawCenterString(s, x + 26, y + 13);
      }
      dBoard = false; if (over) dOver = true;
    }
    if (dHud) { hudPair(g, 50, "MOVES", moves); hudPair(g, 90, "BEST", best); dHud = false; }
    if (dOver) { overlayResult(g, "SOLVED!", newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createSlide() { return new Slide(); }
