#include "game.h"
#include "game_manager.h"

namespace {
const uint16_t BG = rgb(8, 14, 32), GRID = rgb(30, 40, 78);
uint16_t tileColor(int v) {
  switch (v) {
    case 0: return rgb(20, 30, 62);
    case 2: return rgb(205, 215, 235);
    case 4: return rgb(180, 200, 235);
    case 8: return rgb(255, 160, 80);
    case 16: return rgb(255, 125, 60);
    case 32: return rgb(255, 90, 60);
    case 64: return rgb(235, 55, 55);
    case 128: return rgb(240, 205, 80);
    case 256: return rgb(240, 195, 50);
    case 512: return rgb(235, 185, 30);
    case 1024: return rgb(225, 175, 10);
    default: return rgb(150, 90, 240);
  }
}
}

class Game2048 : public RetroGame {
  int b[4][4];
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, full = true, dHud = true, dOver = false;

  static void cellAt(int dir, int i, int k, int &r, int &c) {
    switch (dir) {
      case IN_LEFT:  r = i; c = k; break;
      case IN_RIGHT: r = i; c = 3 - k; break;
      case IN_UP:    r = k; c = i; break;
      default:       r = 3 - k; c = i; break;   // IN_DOWN
    }
  }
  bool slide(int dir) {
    bool changed = false;
    for (int i = 0; i < 4; i++) {
      int tmp[4], n = 0, old[4], out[4] = {0, 0, 0, 0}, m = 0, r, c;
      for (int k = 0; k < 4; k++) { cellAt(dir, i, k, r, c); old[k] = b[r][c]; if (b[r][c]) tmp[n++] = b[r][c]; }
      for (int j = 0; j < n; j++) {
        if (j + 1 < n && tmp[j] == tmp[j + 1]) { out[m++] = tmp[j] * 2; score += tmp[j] * 2; j++; }
        else out[m++] = tmp[j];
      }
      for (int k = 0; k < 4; k++) { cellAt(dir, i, k, r, c); b[r][c] = out[k]; if (out[k] != old[k]) changed = true; }
    }
    return changed;
  }
  void addTile() {
    int free_[16], n = 0;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) if (!b[r][c]) free_[n++] = r * 4 + c;
    if (!n) return;
    int k = free_[random(n)];
    b[k / 4][k % 4] = (random(10) == 0) ? 4 : 2;
  }
  bool canMove() {
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      if (!b[r][c]) return true;
      if (c < 3 && b[r][c] == b[r][c + 1]) return true;
      if (r < 3 && b[r][c] == b[r + 1][c]) return true;
    }
    return false;
  }
  void reset() {
    memset(b, 0, sizeof(b)); score = 0; over = newBest = false;
    addTile(); addTile();
    full = true; dHud = true; dOver = false;
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("g2048"); reset(); return true; }
  void onInput(int) override {}
  void onTouch(int, int) override { if (over) reset(); }
  void onSwipe(int in) override {
    if (over) return;
    if (in == IN_LEFT || in == IN_RIGHT || in == IN_UP || in == IN_DOWN) {
      if (slide(in)) {
        addTile(); full = true; dHud = true;
        if (!canMove()) {
          over = true; dOver = true;
          newBest = GameManager::submitScore("g2048", score);
          if (newBest) best = score;
        }
      }
    }
  }
  void onUpdate(uint32_t) override {}
  void onRender(LGFX &g) override {
    if (!full && !dHud && !dOver) return;
    g.startWrite();
    if (full) {
      g.fillRect(0, 0, 240, 240, GRID);
      for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
        int x = 6 + c * 58, y = 6 + r * 58, v = b[r][c];
        uint16_t col = tileColor(v);
        g.fillRoundRect(x, y, 52, 52, 5, col);
        if (v) {
          char s[8]; snprintf(s, sizeof(s), "%d", v);
          g.setFont(v < 1000 ? &lgfx::fonts::Font4 : &lgfx::fonts::Font2);
          g.setTextColor(v <= 4 ? rgb(40, 50, 80) : rgb(255, 255, 255), col);
          g.drawCenterString(s, x + 26, y + (v < 1000 ? 13 : 18));
        }
      }
      full = false;
      if (over) dOver = true;
    }
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "BEST", best > score ? best : score); dHud = false; }
    if (dOver) { overlayResult(g, "GAME OVER", newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *create2048() { return new Game2048(); }
