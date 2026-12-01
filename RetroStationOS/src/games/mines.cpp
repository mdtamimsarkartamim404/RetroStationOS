#include "game.h"
#include "game_manager.h"

namespace {
const int N = 8, CS = 28, OX = 8, OY = 8, MINES = 10;
const uint16_t BG = rgb(8, 14, 32), HID = rgb(60, 90, 170), OPEN = rgb(20, 30, 62);
const uint16_t NUMC[9] = {0, rgb(80, 160, 255), rgb(70, 210, 110), rgb(255, 90, 90), rgb(170, 110, 255),
                          rgb(255, 150, 60), rgb(60, 220, 220), rgb(255, 255, 255), rgb(180, 180, 180)};
}

// Touch: tap = open a square, press and hold (0.45 s) = place / remove a flag.
class Mines : public RetroGame {
  uint8_t mine[N][N], adj[N][N], st[N][N];   // st: 0 hidden, 1 open, 2 flag
  bool placed = false, over = false, won = false, newBest = false;
  bool dBoard = true, dHud = true, dOver = false;
  bool holding = false, longDone = false;
  int mines = 10;
  int pr = -1, pc = -1, opened = 0, secs = 0, flags = 0;
  uint32_t elapsed = 0, holdMs = 0, best = 0, score = 0;

  void reset() {
    memset(mine, 0, sizeof(mine)); memset(adj, 0, sizeof(adj)); memset(st, 0, sizeof(st));
    placed = over = won = newBest = holding = longDone = false;
    opened = 0; secs = 0; flags = 0; elapsed = 0; score = 0;
    dBoard = dHud = true; dOver = false;
  }
  void place(int sr, int sc) {
    int n = 0;
    while (n < mines) {
      int r = random(N), c = random(N);
      if (mine[r][c] || (abs(r - sr) <= 1 && abs(c - sc) <= 1)) continue;
      mine[r][c] = 1; n++;
    }
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) {
      int k = 0;
      for (int dr = -1; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) {
        int rr = r + dr, cc = c + dc;
        if ((dr || dc) && rr >= 0 && rr < N && cc >= 0 && cc < N && mine[rr][cc]) k++;
      }
      adj[r][c] = k;
    }
    placed = true;
  }
  void reveal(int r0, int c0) {
    int stack[N * N * 2], sp = 0;
    stack[sp++] = r0 * N + c0;
    while (sp > 0) {
      int v = stack[--sp], r = v / N, c = v % N;
      if (st[r][c] != 0) continue;
      st[r][c] = 1; opened++;
      if (adj[r][c] == 0) {
        for (int dr = -1; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) {
          int rr = r + dr, cc = c + dc;
          if ((dr || dc) && rr >= 0 && rr < N && cc >= 0 && cc < N && st[rr][cc] == 0 && sp < N * N * 2 - 1) stack[sp++] = rr * N + cc;
        }
      }
    }
  }
  void finish(bool win) {
    over = true; won = win; dOver = true; dBoard = true;
    if (win) {
      score = secs >= 599 ? 1 : 600 - secs;
      newBest = GameManager::submitScore("mines", score);
      if (newBest) best = score;
    }
  }
  void toggleFlag(int r, int c) {
    if (st[r][c] == 1) return;
    if (st[r][c] == 2) { st[r][c] = 0; flags--; } else { st[r][c] = 2; flags++; }
    dBoard = true; dHud = true;
  }
  void openCell(int r, int c) {
    if (st[r][c] != 0) return;
    if (!placed) place(r, c);
    if (mine[r][c]) { finish(false); return; }
    reveal(r, c); dBoard = true;
    if (opened == N * N - mines) finish(true);
  }
  void drawCell(LGFX &g, int r, int c) {
    int x = OX + c * CS, y = OY + r * CS;
    if (st[r][c] == 1) {
      g.fillRoundRect(x, y, CS - 2, CS - 2, 4, OPEN);
      if (adj[r][c]) {
        char s[2] = {(char)('0' + adj[r][c]), 0};
        g.setFont(&lgfx::fonts::Font2); g.setTextColor(NUMC[adj[r][c]], OPEN);
        g.drawCenterString(s, x + CS / 2 - 1, y + 5);
      }
    } else if (over && mine[r][c] && st[r][c] != 2) {
      g.fillRoundRect(x, y, CS - 2, CS - 2, 4, OPEN);
      g.fillCircle(x + CS / 2 - 1, y + CS / 2 - 1, 7, rgb(235, 60, 70));
    } else {
      g.fillRoundRect(x, y, CS - 2, CS - 2, 4, HID);
      if (st[r][c] == 2) {
        g.fillTriangle(x + 8, y + 6, x + 8, y + 16, x + 19, y + 11, rgb(235, 60, 70));
        g.fillRect(x + 8, y + 6, 2, 16, rgb(255, 255, 255));
      }
    }
  }

public:
  bool onStart(LGFX &) override { mines = dmi(6, 10, 14); best = GameManager::highScore("mines"); reset(); return true; }
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    int c = (x - OX) / CS, r = (y - OY) / CS;
    if (x < OX || y < OY || c < 0 || c >= N || r < 0 || r >= N) return;
    pr = r; pc = c; holding = true; longDone = false; holdMs = 0;
  }
  void onRelease(int, int) override {
    if (holding && !longDone && !over) openCell(pr, pc);
    holding = false;
  }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    if (holding && !longDone) {
      holdMs += dt;
      if (holdMs >= 450) { longDone = true; toggleFlag(pr, pc); }
    }
    if (placed) {
      elapsed += dt;
      int s = elapsed / 1000;
      if (s != secs) { secs = s; dHud = true; }
    }
  }
  void onRender(LGFX &g) override {
    if (!dBoard && !dHud && !dOver) return;
    g.startWrite();
    if (dBoard) {
      g.fillRect(0, 0, 240, 240, BG);
      for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) drawCell(g, r, c);
      dBoard = false; if (over) dOver = true;
    }
    if (dHud) {
      hudPair(g, 50, "TIME", secs);
      hudPair(g, 90, "MINES", mines - flags > 0 ? mines - flags : 0);
      hudText(g, 140, "Tap: open", rgb(120, 255, 170));
      hudText(g, 158, "Hold: flag", rgb(255, 150, 150));
      dHud = false;
    }
    if (dOver) { overlayResult(g, won ? "CLEARED!" : "BOOM!", won && newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createMines() { return new Mines(); }
