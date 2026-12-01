#include "game.h"
#include "game_manager.h"

namespace {
const int BW = 10, BH = 20, CS = 12, OX = 60;
const uint16_t BG = rgb(8, 14, 32), EMPTY = rgb(14, 22, 48);
const uint16_t PAL[8] = {0, rgb(0, 220, 240), rgb(250, 220, 40), rgb(170, 90, 240),
                         rgb(60, 210, 100), rgb(235, 60, 70), rgb(60, 110, 250), rgb(255, 150, 40)};
// 4x4 masks, bit = row*4+col: I O T S Z J L
const uint16_t SHAPES[7] = {0x00F0, 0x0660, 0x0270, 0x0360, 0x0630, 0x0710, 0x0740};
}

// Touch: drag left/right = move, drag down = soft drop, tap = rotate, fast flick down = hard drop.
class Blocks : public RetroGame {
  uint8_t board[BH][BW];
  uint16_t mask = 0;
  int px = 3, py = -1, color = 1;
  uint32_t score = 0, best = 0, lines = 0, acc = 0, pressMs = 0;
  int ancX = 0, ancY = 0, startY = 0;
  bool touching = false, moved = false;
  bool over = false, newBest = false, full = true, dBoard = true, dHud = true, dOver = false;

  static uint16_t rotate(uint16_t m) {
    uint16_t n = 0;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++)
      if (m & (1 << (r * 4 + c))) n |= 1 << (c * 4 + (3 - r));
    return n;
  }
  bool fits(uint16_t m, int x0, int y0) {
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      if (!(m & (1 << (r * 4 + c)))) continue;
      int x = x0 + c, y = y0 + r;
      if (x < 0 || x >= BW || y >= BH) return false;
      if (y >= 0 && board[y][x]) return false;
    }
    return true;
  }
  void spawn() {
    int t = random(7);
    mask = SHAPES[t]; color = t + 1; px = 3; py = -1;
    if (!fits(mask, px, py)) {
      over = true; dOver = true;
      newBest = GameManager::submitScore("blocks", score);
      if (newBest) best = score;
    }
  }
  void lockPiece() {
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++)
      if (mask & (1 << (r * 4 + c))) { int x = px + c, y = py + r; if (y >= 0) board[y][x] = color; }
    int cleared = 0;
    for (int y = BH - 1; y >= 0; y--) {
      bool fullRow = true;
      for (int x = 0; x < BW; x++) if (!board[y][x]) { fullRow = false; break; }
      if (fullRow) {
        for (int k = y; k > 0; k--) memcpy(board[k], board[k - 1], BW);
        memset(board[0], 0, BW);
        cleared++; y++;
      }
    }
    static const int PTS[5] = {0, 100, 300, 500, 800};
    score += PTS[cleared]; lines += cleared;
    dHud = true; dBoard = true;
    spawn();
  }
  void reset() {
    memset(board, 0, sizeof(board));
    score = 0; lines = 0; acc = 0; touching = false;
    over = newBest = false; full = true; dBoard = true; dHud = true; dOver = false;
    spawn();
  }
  void move(int dx, int dy) {
    if (fits(mask, px + dx, py + dy)) { px += dx; py += dy; dBoard = true; }
    else if (dy > 0) lockPiece();
  }
  void rotatePiece() {
    uint16_t r = rotate(mask);
    if (fits(r, px, py)) { mask = r; dBoard = true; }
    else if (fits(r, px - 1, py)) { mask = r; px--; dBoard = true; }
    else if (fits(r, px + 1, py)) { mask = r; px++; dBoard = true; }
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("blocks"); reset(); return true; }
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    touching = true; moved = false; ancX = x; ancY = y; startY = y; pressMs = 0;
  }
  void onTouchMove(int x, int y) override {
    if (!touching || over) return;
    while (x - ancX >= 18 && !over) { move(1, 0); ancX += 18; moved = true; }
    while (ancX - x >= 18 && !over) { move(-1, 0); ancX -= 18; moved = true; }
    while (y - ancY >= 16 && !over) { move(0, 1); ancY += 16; moved = true; }
  }
  void onRelease(int, int y) override {
    if (!touching) return;
    touching = false;
    if (over) return;
    if (y - startY >= 50 && pressMs <= 260) {                 // quick flick down = hard drop
      while (fits(mask, px, py + 1)) py++;
      lockPiece();
    } else if (!moved) rotatePiece();                         // plain tap = rotate
  }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    if (touching) pressMs += dt;
    int drop = dmi(800, 600, 430) - (int)(lines / 10) * 50;
    if (drop < 100) drop = 100;
    acc += dt;
    if (acc >= (uint32_t)drop) { acc = 0; move(0, 1); }
  }
  void onRender(LGFX &g) override {
    g.startWrite();
    if (full) {
      g.fillRect(0, 0, 240, 240, BG);
      g.drawRect(OX - 2, 0, BW * CS + 4, 240, rgb(53, 208, 255));
      full = false; dBoard = true; dHud = true; if (over) dOver = true;
    }
    if (dBoard) {
      for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) {
        int v = board[y][x];
        if (!over) {
          int r = y - py, c = x - px;
          if (r >= 0 && r < 4 && c >= 0 && c < 4 && (mask & (1 << (r * 4 + c)))) v = color;
        }
        g.fillRect(OX + x * CS + 1, y * CS + 1, CS - 1, CS - 1, v ? PAL[v] : EMPTY);
      }
      dBoard = false;
    }
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "LINES", lines); hudPair(g, 130, "BEST", best); dHud = false; }
    if (dOver) { overlayResult(g, "GAME OVER", newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createBlocks() { return new Blocks(); }
