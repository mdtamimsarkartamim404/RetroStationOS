#include "game.h"
#include "game_manager.h"

namespace {
const int W = 240, H = 240, PW = 6, PH = 44, BS = 6, PX = 8, AXX = W - 8 - PW, WIN = 7;
const uint16_t BG = rgb(8, 14, 32), FG = rgb(230, 240, 255), CYAN = rgb(53, 208, 255), DASH = rgb(40, 56, 100);
}

class Pong : public RetroGame {
  Tiler tiler;
  float ballV = 130, aiV = 100;
  float py = 0, ay = 0, bx = 0, by = 0, vx = 0, vy = 0, target = 0;
  int pScore = 0, aScore = 0;
  uint32_t waitMs = 0, best = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  void serve(int dir) {
    bx = W / 2 - BS / 2; by = H / 2 - BS / 2;
    vx = dir * ballV; vy = (float)random(-60, 61);
    waitMs = 700;
  }
  void reset() {
    py = ay = target = (H - PH) / 2.0f; pScore = aScore = 0; over = newBest = false;
    serve(random(2) ? 1 : -1);
    dHud = true; dOver = false; tiler.markAll();
  }
  void point(bool player) {
    if (player) pScore++; else aScore++;
    dHud = true;
    if (pScore >= WIN || aScore >= WIN) {
      over = true; dOver = true;
      newBest = GameManager::submitScore("pong", pScore);   // best = most points you scored in a match
      if (newBest) best = pScore;
    } else serve(player ? -1 : 1);
  }
  static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    ballV = dmf(110, 130, 165); aiV = dmf(70, 100, 145);
    best = GameManager::highScore("pong"); reset(); return true;
  }
  void onTouch(int, int y) override { if (over) { reset(); return; } target = y - PH / 2.0f; }
  void onTouchMove(int, int y) override { target = y - PH / 2.0f; }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    float s = dt / 1000.0f;
    float m = 700.0f * s;
    py = clampf(py + clampf(target - py, -m, m), 0, H - PH);
    float diff = (by + BS / 2.0f) - (ay + PH / 2.0f);
    ay = clampf(ay + clampf(diff, -aiV * s, aiV * s), 0, H - PH);
    if (waitMs > 0) { waitMs = (dt >= waitMs) ? 0 : waitMs - dt; return; }
    bx += vx * s; by += vy * s;
    if (by < 0) { by = 0; vy = -vy; }
    if (by > H - BS) { by = H - BS; vy = -vy; }
    if (vx < 0 && bx <= PX + PW && bx + BS >= PX && by + BS >= py && by <= py + PH) {
      bx = PX + PW; vx = clampf(-vx * 1.05f, -260, 260);
      vy = ((by + BS / 2.0f) - (py + PH / 2.0f)) / (PH / 2.0f) * 150.0f;
    } else if (vx > 0 && bx + BS >= AXX && bx <= AXX + PW && by + BS >= ay && by <= ay + PH) {
      bx = AXX - BS; vx = clampf(-vx * 1.05f, -260, 260);
      vy = ((by + BS / 2.0f) - (ay + PH / 2.0f)) / (PH / 2.0f) * 150.0f;
    }
    if (bx + BS < 0) point(false);
    else if (bx > W) point(true);
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    if (!over) tiler.add((int)bx - 1, (int)by - 1, BS + 2, BS + 2);
    tiler.add(PX - 1, (int)py - 1, PW + 2, PH + 2);
    tiler.add(AXX - 1, (int)ay - 1, PW + 2, PH + 2);
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      for (int y = 4; y < H; y += 16) if (cv.hit(W / 2 - 1, y, 2, 8)) cv.fillRect(W / 2 - 1, y, 2, 8, DASH);
      if (cv.hit(PX, (int)py, PW, PH)) cv.fillRect(PX, (int)py, PW, PH, CYAN);
      if (cv.hit(AXX, (int)ay, PW, PH)) cv.fillRect(AXX, (int)ay, PW, PH, FG);
      if (!over && cv.hit((int)bx, (int)by, BS, BS)) cv.fillRect((int)bx, (int)by, BS, BS, FG);
      if (over) overlayCv(cv, pScore >= WIN ? "YOU WIN!" : "YOU LOSE", newBest);
    });
    if (dHud) { hudPair(g, 50, "YOU", pScore); hudPair(g, 90, "AI", aScore); hudPair(g, 130, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createPong() { return new Pong(); }
