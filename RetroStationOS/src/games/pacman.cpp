#include <math.h>
#include "game.h"
#include "game_manager.h"

namespace {
const int T = 16, N = 15;
const char *MAZE[N] = {
  "###############", "#o...#...#...o#", "#.##.#.#.#.##.#", "#.............#", "#.##.#####.##.#",
  "#.....#.#.....#", "###.#.#.#.#.###", "#.............#", "###.#.#.#.#.###", "#.....#.#.....#",
  "#.##.#####.##.#", "#.............#", "#.##.#.#.#.##.#", "#o...........o#", "###############"};
const uint16_t BG = rgb(6, 10, 26), WALL = rgb(40, 70, 210), DOT = rgb(255, 220, 180), PAC = rgb(255, 230, 40);
const uint16_t GCOL[3] = {rgb(255, 70, 70), rgb(255, 150, 230), rgb(80, 230, 230)};
struct Actor { int tx, ty, dx, dy; float prog; };
const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
}

// Touch: swipe to steer.
class Pacman : public RetroGame {
  Tiler tiler;
  uint8_t dot[N][N];
  Actor pac, gh[3];
  bool scared[3];
  int wx = 0, wy = 0, lives = 3, dotsLeft = 0, level = 1;
  uint32_t score = 0, best = 0, scaredMs = 0, freezeMs = 0;
  bool over = false, newBest = false, dHud = true, dOver = false;

  static bool wall(int x, int y) { return x < 0 || y < 0 || x >= N || y >= N || MAZE[y][x] == '#'; }
  void initDots() {
    dotsLeft = 0;
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
      char c = MAZE[y][x];
      dot[y][x] = c == '.' ? 1 : (c == 'o' ? 2 : 0);
      if (dot[y][x]) dotsLeft++;
    }
    dot[11][7] = 0; if (dotsLeft > 0) dotsLeft--;     // pac start tile has no dot
    tiler.markAll();
  }
  void resetPositions() {
    pac = {7, 11, 0, 0, 0}; wx = wy = 0;
    gh[0] = {7, 7, 1, 0, 0}; gh[1] = {6, 7, -1, 0, 0}; gh[2] = {8, 7, 1, 0, 0};
    for (int i = 0; i < 3; i++) scared[i] = false;
    scaredMs = 0; freezeMs = 1000;
  }
  void reset() {
    lives = dmi(5, 3, 2); score = 0; level = 1; over = newBest = false; dHud = true; dOver = false;
    initDots(); resetPositions();
  }
  void eat(int x, int y) {
    if (!dot[y][x]) return;
    if (dot[y][x] == 2) { score += 50; scaredMs = dmi(8000, 6000, 4000); for (int i = 0; i < 3; i++) scared[i] = true; }
    else score += 10;
    dot[y][x] = 0; dotsLeft--; dHud = true;
    tiler.mark(x * T, y * T, T, T);
    if (dotsLeft <= 0) { level++; initDots(); resetPositions(); }
  }
  void stepPac(float s) {
    float sp = 6.0f + level * 0.2f;
    if ((pac.dx || pac.dy) && (wx || wy) && wx == -pac.dx && wy == -pac.dy) {      // reverse mid-tile
      pac.tx += pac.dx; pac.ty += pac.dy; pac.dx = wx; pac.dy = wy; pac.prog = 1.0f - pac.prog;
    }
    if (!pac.dx && !pac.dy && (wx || wy) && !wall(pac.tx + wx, pac.ty + wy)) { pac.dx = wx; pac.dy = wy; pac.prog = 0; }
    if (!pac.dx && !pac.dy) return;
    pac.prog += sp * s;
    while (pac.prog >= 1.0f) {
      pac.prog -= 1.0f; pac.tx += pac.dx; pac.ty += pac.dy;
      eat(pac.tx, pac.ty);
      if ((wx || wy) && !wall(pac.tx + wx, pac.ty + wy)) { pac.dx = wx; pac.dy = wy; }
      else if (wall(pac.tx + pac.dx, pac.ty + pac.dy)) { pac.dx = pac.dy = 0; pac.prog = 0; break; }
    }
  }
  void chooseDir(int i) {
    Actor &g = gh[i];
    int opts[4], n = 0;
    for (int d = 0; d < 4; d++) {
      if (wall(g.tx + DIRS[d][0], g.ty + DIRS[d][1])) continue;
      if ((g.dx || g.dy) && DIRS[d][0] == -g.dx && DIRS[d][1] == -g.dy) continue;
      opts[n++] = d;
    }
    if (!n) for (int d = 0; d < 4; d++) if (!wall(g.tx + DIRS[d][0], g.ty + DIRS[d][1])) opts[n++] = d;
    if (!n) { g.dx = g.dy = 0; return; }
    int pick = opts[random(n)];
    if (!scared[i] && random(100) >= 30) {
      int bestD = 9999;
      for (int k = 0; k < n; k++) {
        int d = opts[k];
        int dist = abs(g.tx + DIRS[d][0] - pac.tx) + abs(g.ty + DIRS[d][1] - pac.ty);
        if (dist < bestD) { bestD = dist; pick = d; }
      }
    }
    g.dx = DIRS[pick][0]; g.dy = DIRS[pick][1];
  }
  void stepGhost(int i, float s) {
    Actor &g = gh[i];
    float sp = scared[i] ? 3.2f : (4.4f + level * 0.2f) * dmf(0.8f, 1.0f, 1.2f);
    if (!g.dx && !g.dy) chooseDir(i);
    if (!g.dx && !g.dy) return;
    g.prog += sp * s;
    while (g.prog >= 1.0f) {
      g.prog -= 1.0f; g.tx += g.dx; g.ty += g.dy;
      chooseDir(i);
      if (!g.dx && !g.dy) { g.prog = 0; break; }
    }
  }
  static float cx(const Actor &a) { return (a.tx + a.dx * a.prog) * T + T / 2; }
  static float cy(const Actor &a) { return (a.ty + a.dy * a.prog) * T + T / 2; }

public:
  bool onStart(LGFX &g) override {
    if (!tiler.begin(g)) return false;
    best = GameManager::highScore("pacman"); reset(); return true;
  }
  void onTouch(int, int) override { if (over) reset(); }
  void onSwipe(int in) override {
    if (in == IN_UP) { wx = 0; wy = -1; } else if (in == IN_DOWN) { wx = 0; wy = 1; }
    else if (in == IN_LEFT) { wx = -1; wy = 0; } else if (in == IN_RIGHT) { wx = 1; wy = 0; }
  }
  void onUpdate(uint32_t dt) override {
    if (over) return;
    if (freezeMs > 0) { freezeMs = dt >= freezeMs ? 0 : freezeMs - dt; return; }
    float s = dt / 1000.0f;
    stepPac(s);
    if (scaredMs > 0) {
      scaredMs = dt >= scaredMs ? 0 : scaredMs - dt;
      if (scaredMs == 0) for (int i = 0; i < 3; i++) scared[i] = false;
    }
    for (int i = 0; i < 3; i++) stepGhost(i, s);
    float pxp = cx(pac), pyp = cy(pac);
    for (int i = 0; i < 3; i++) {
      float ddx = cx(gh[i]) - pxp, ddy = cy(gh[i]) - pyp;
      if (ddx * ddx + ddy * ddy > 100) continue;
      if (scared[i]) { score += 200; dHud = true; scared[i] = false; gh[i] = {7, 7, 0, 0, 0}; }
      else {
        lives--; dHud = true;
        if (lives <= 0) {
          over = true; dOver = true;
          newBest = GameManager::submitScore("pacman", score);
          if (newBest) best = score;
        } else resetPositions();
        return;
      }
    }
  }
  void onRender(LGFX &g) override {
    if (over && !dOver && !dHud) return;
    tiler.beginFrame();
    bool mouth = (millis() / 130) & 1;
    bool blink = (millis() / 250) & 1;
    int pxp = (int)cx(pac), pyp = (int)cy(pac);
    tiler.add(pxp - 9, pyp - 9, 18, 18);
    for (int i = 0; i < 3; i++) tiler.add((int)cx(gh[i]) - 9, (int)cy(gh[i]) - 10, 18, 19);
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (dot[r][c] == 2) tiler.add(c * T, r * T, T, T);   // blinking pellets
    if (dOver) tiler.markAll();
    tiler.flush(g, BG, [&](Cv &cv) {
      int r0 = cv.oy / T, r1 = (cv.oy + TILE_H - 1) / T, c0 = cv.ox / T, c1 = (cv.ox + TILE_W - 1) / T;
      for (int r = r0; r <= r1 && r < N; r++) for (int c = c0; c <= c1 && c < N; c++) {
        int x = c * T, y = r * T;
        if (MAZE[r][c] == '#') cv.fillRoundRect(x + 1, y + 1, T - 2, T - 2, 4, WALL);
        else if (dot[r][c] == 1) cv.fillCircle(x + T / 2, y + T / 2, 2, DOT);
        else if (dot[r][c] == 2 && blink) cv.fillCircle(x + T / 2, y + T / 2, 5, DOT);
      }
      if (cv.hit(pxp - 9, pyp - 9, 18, 18)) {
        cv.fillCircle(pxp, pyp, 7, PAC);
        if (mouth) {
          float fxd = pac.dx, fyd = pac.dy;
          if (!pac.dx && !pac.dy) { fxd = wx ? wx : 1; fyd = wy; }
          float qx = -fyd, qy = fxd;
          cv.fillTriangle(pxp, pyp, pxp + (int)(fxd * 9 + qx * 6), pyp + (int)(fyd * 9 + qy * 6),
                          pxp + (int)(fxd * 9 - qx * 6), pyp + (int)(fyd * 9 - qy * 6), BG);
        }
      }
      for (int i = 0; i < 3; i++) {
        int gx = (int)cx(gh[i]), gy = (int)cy(gh[i]);
        if (!cv.hit(gx - 9, gy - 10, 18, 19)) continue;
        bool flash = scared[i] && scaredMs < 1800 && ((millis() / 150) & 1);
        uint16_t col = scared[i] ? (flash ? rgb(255, 255, 255) : rgb(60, 80, 255)) : GCOL[i];
        cv.fillCircle(gx, gy - 1, 7, col);
        cv.fillRect(gx - 7, gy - 1, 15, 8, col);
        cv.fillRect(gx - 4, gy - 3, 3, 3, rgb(255, 255, 255));
        cv.fillRect(gx + 2, gy - 3, 3, 3, rgb(255, 255, 255));
      }
      if (over) overlayCv(cv, "GAME OVER", newBest);
    });
    if (dHud) { hudPair(g, 50, "SCORE", score); hudPair(g, 90, "LIVES", lives); hudPair(g, 130, "LEVEL", level); hudPair(g, 170, "BEST", best); dHud = false; }
    dOver = false;
  }
  void onExit() override { tiler.end(); }
};

RetroGame *createPacman() { return new Pacman(); }
