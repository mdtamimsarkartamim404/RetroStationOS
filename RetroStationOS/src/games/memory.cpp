#include "game.h"
#include "game_manager.h"

namespace {
const uint16_t BG = rgb(8, 14, 32), HIDDEN = rgb(30, 50, 110);
const uint16_t PAL[8] = {rgb(235, 60, 70), rgb(255, 150, 40), rgb(250, 215, 50), rgb(60, 200, 110),
                         rgb(40, 190, 230), rgb(70, 110, 250), rgb(170, 90, 240), rgb(255, 100, 170)};
}

class Memory : public RetroGame {
  int id[16], st[16];            // st: 0 hidden, 1 shown, 2 matched
  int first = -1, second = -1;
  int hideMs = 0;
  uint32_t moves = 0, score = 0, best = 0;
  uint16_t dMask = 0xFFFF;
  bool over = false, newBest = false, full = true, dHud = true, dOver = false;

  void reset() {
    for (int i = 0; i < 16; i++) { id[i] = i / 2; st[i] = 0; }
    for (int i = 15; i > 0; i--) { int j = random(i + 1); int t = id[i]; id[i] = id[j]; id[j] = t; }
    first = second = -1; hideMs = 0; moves = 0; score = 0;
    over = newBest = false; dMask = 0xFFFF; full = true; dHud = true; dOver = false;
  }
  void drawCard(LGFX &g, int i) {
    int x = 6 + (i % 4) * 58, y = 6 + (i / 4) * 58;
    if (st[i] == 0) {
      g.fillRoundRect(x, y, 52, 52, 6, HIDDEN);
      g.setFont(&lgfx::fonts::Font4); g.setTextColor(rgb(110, 140, 220), HIDDEN);
      g.drawCenterString("?", x + 26, y + 13);
    } else {
      uint16_t c = PAL[id[i]];
      if (st[i] == 2) c = rgb(((c >> 11) << 3) / 2, (((c >> 5) & 63) << 2) / 2, ((c & 31) << 3) / 2);
      g.fillRoundRect(x, y, 52, 52, 6, c);
      char s[2] = {(char)('A' + id[i]), 0};
      g.setFont(&lgfx::fonts::Font4); g.setTextColor(rgb(255, 255, 255), c);
      g.drawCenterString(s, x + 26, y + 13);
    }
  }

public:
  bool onStart(LGFX &) override { best = GameManager::highScore("memory"); reset(); return true; }
  void onInput(int) override {}
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    if (hideMs > 0) return;
    int c = (x - 6) / 58, r = (y - 6) / 58;
    if (x < 6 || y < 6 || c < 0 || c > 3 || r < 0 || r > 3) return;
    int i = r * 4 + c;
    if (st[i] != 0) return;
    st[i] = 1; dMask |= 1 << i;
    if (first < 0) { first = i; return; }
    second = i; moves++; dHud = true;
    if (id[first] == id[second]) {
      st[first] = st[second] = 2; dMask |= (1 << first) | (1 << second);
      first = second = -1;
      bool all = true;
      for (int k = 0; k < 16; k++) if (st[k] != 2) all = false;
      if (all) {
        over = true; dOver = true;
        score = moves >= 25 ? 0 : 150 - moves * 6;
        newBest = GameManager::submitScore("memory", score);
        if (newBest) best = score;
      }
    } else hideMs = dmi(1100, 700, 450);
  }
  void onUpdate(uint32_t dt) override {
    if (hideMs > 0) {
      hideMs -= (int)dt;
      if (hideMs <= 0) {
        hideMs = 0;
        st[first] = st[second] = 0;
        dMask |= (1 << first) | (1 << second);
        first = second = -1;
      }
    }
  }
  void onRender(LGFX &g) override {
    if (!dMask && !full && !dHud && !dOver) return;
    g.startWrite();
    if (full) { g.fillRect(0, 0, 240, 240, BG); full = false; dMask = 0xFFFF; dHud = true; if (over) dOver = true; }
    if (dMask) { for (int i = 0; i < 16; i++) if (dMask & (1 << i)) drawCard(g, i); dMask = 0; }
    if (dHud) { hudPair(g, 50, "MOVES", moves); hudPair(g, 90, "BEST", best); dHud = false; }
    if (dOver) { overlayResult(g, "ALL PAIRS!", newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createMemory() { return new Memory(); }
