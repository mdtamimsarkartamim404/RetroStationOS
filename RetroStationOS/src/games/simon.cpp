#include "game.h"
#include "game_manager.h"

namespace {
const uint16_t BG = rgb(8, 14, 32);
const uint16_t LIT[4] = {rgb(255, 70, 80), rgb(70, 220, 120), rgb(80, 130, 255), rgb(255, 225, 60)};
const uint16_t DIM[4] = {rgb(100, 30, 36), rgb(24, 80, 46), rgb(30, 48, 110), rgb(104, 92, 24)};
}

// Simon Says: watch the pattern, then tap the pads in the same order.
class Simon : public RetroGame {
  uint8_t seq[80];
  int len = 1, step = 0, inIdx = 0, lit = -1, phase = 0;   // phase: 0 pause, 1 show, 2 input
  int timerMs = 600, flashMs = 520;
  uint32_t score = 0, best = 0;
  bool over = false, newBest = false, dPads = true, dHud = true, dOver = false;

  void reset() {
    len = 1; seq[0] = random(4); step = 0; inIdx = 0; lit = -1; phase = 0; timerMs = 700;
    score = 0; over = newBest = false; dPads = dHud = true; dOver = false;
  }
  void setLit(int v) { if (v != lit) { lit = v; dPads = true; } }
  void drawPad(LGFX &g, int i) {
    int x = 4 + (i % 2) * 116, y = 4 + (i / 2) * 116;
    g.fillRoundRect(x, y, 112, 112, 14, lit == i ? LIT[i] : DIM[i]);
  }

public:
  bool onStart(LGFX &) override { flashMs = dmi(700, 520, 340); best = GameManager::highScore("simon"); reset(); return true; }
  void onTouch(int x, int y) override {
    if (over) { reset(); return; }
    if (phase != 2) return;
    int c = x >= 120 ? 1 : 0, r = y >= 120 ? 1 : 0;
    if (x > 236) return;
    int pad = r * 2 + c;
    setLit(pad); timerMs = 200;                          // tap feedback
    if (pad != seq[inIdx]) {
      over = true; dOver = true; setLit(-1);
      score = len - 1;
      newBest = GameManager::submitScore("simon", score);
      if (newBest) best = score;
      return;
    }
    if (++inIdx >= len) {                                // round complete
      score = len; dHud = true;
      if (len < 79) seq[len++] = random(4);
      phase = 0; timerMs = 800; inIdx = 0; step = 0;
    }
  }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    timerMs -= (int)dt;
    if (timerMs > 0) return;
    if (phase == 0) { phase = 1; step = 0; timerMs = 200; setLit(-1); dPads = true; }
    else if (phase == 1) {
      if (step % 2 == 0) { setLit(seq[step / 2]); timerMs = flashMs; }       // flash
      else { setLit(-1); timerMs = 180; }                                    // gap
      step++;
      if (step > len * 2) { phase = 2; setLit(-1); dPads = true; timerMs = 100000; }       // your turn
    } else { setLit(-1); timerMs = 100000; }                                 // end of tap feedback
  }
  void onRender(LGFX &g) override {
    if (!dPads && !dHud && !dOver) return;
    g.startWrite();
    if (dPads) {
      g.fillRect(0, 0, 240, 240, BG);
      for (int i = 0; i < 4; i++) drawPad(g, i);
      g.fillCircle(120, 120, 22, BG);
      g.setFont(&lgfx::fonts::Font2); g.setTextColor(rgb(255, 255, 255), BG);
      g.drawCenterString(phase == 2 ? "GO" : "WATCH", 120, 112);
      dPads = false; if (over) dOver = true;
    }
    if (dHud) { hudPair(g, 50, "ROUND", len); hudPair(g, 90, "BEST", best); dHud = false; }
    if (dOver) { overlayResult(g, "WRONG!", newBest); dOver = false; }
    g.endWrite();
  }
  void onExit() override {}
};

RetroGame *createSimon() { return new Simon(); }
