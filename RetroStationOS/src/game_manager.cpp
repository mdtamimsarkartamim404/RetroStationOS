#include <Preferences.h>
#include <lvgl.h>
#include "game_manager.h"
#include "gfx.h"
#include "touch.h"
#include "profile.h"

static const GameInfo GAMES[] = {
  {"snake",    "Snake",      "Arcade",   "Swipe to steer. Eat apples, avoid walls and your own tail.",    0x1FAF5A, createSnake},
  {"pacman",   "Pac-Man",    "Arcade",   "Swipe to steer. Eat every dot, chase ghosts after a pellet.",   0xF2B705, createPacman},
  {"invaders", "Invaders",   "Arcade",   "Drag to move, auto-fire. Stop the alien invasion.",             0x2BB673, createInvaders},
  {"asteroids","Asteroids",  "Arcade",   "Drag to fly and aim. Blast the rocks before they hit you.",     0x5C6B8A, createAsteroids},
  {"breakout", "Breakout",   "Arcade",   "Drag to move the paddle and smash all the bricks.",             0xE4572E, createBreakout},
  {"pong",     "Pong",       "Arcade",   "Drag your finger up and down. First to 7 points wins.",        0x2D7CFF, createPong},
  {"dino",     "Dino Run",   "Arcade",   "Tap to jump over the cacti. Swipe down to fall faster.",        0x4CAF7A, createDino},
  {"flappy",   "Flappy",     "Arcade",   "Tap to flap through the gaps. Do not touch the pipes.",         0x2EC4B6, createFlappy},
  {"slicer",   "Fruit Slicer","Arcade",  "Swipe across fruit to slice it. Avoid the bombs.",              0xF77F00, createSlicer},
  {"frogger",  "Frogger",    "Arcade",   "Swipe to hop. Cross the road, ride the logs, reach home.",      0x57CC99, createFrogger},
  {"doodle",   "Doodle Jump","Arcade",   "Drag left and right. Bounce from platform to platform.",        0xF4A261, createDoodle},
  {"airhockey","Air Hockey", "Arcade",   "Drag your striker and score 7 goals before the AI does.",       0x4CC9F0, createHockey},
  {"shooter",  "Shooter",    "Arcade",   "Drag to fly, auto-fire. Destroy the falling enemies.",          0xE63946, createShooter},
  {"whack",    "Whack-Mole", "Arcade",   "Tap the moles as they pop up. 30 seconds on the clock.",        0x8D6E4B, createWhack},
  {"blocks",   "Blocks",     "Puzzle",   "Drag to move, tap to rotate, flick down to drop.",              0x9B5DE5, createBlocks},
  {"match3",   "Gem Swap",   "Puzzle",   "Swipe a gem to swap it. Match three or more to clear them.",    0xE0457B, createMatch3},
  {"g2048",    "2048",       "Puzzle",   "Swipe to slide and merge tiles up to 2048.",                    0xF2B134, create2048},
  {"sudoku",   "Sudoku",     "Puzzle",   "Tap a square, then a number. Fill every row, column and box.",  0x3A86FF, createSudoku},
  {"slide",    "15 Puzzle",  "Puzzle",   "Tap a tile to slide it. Put the numbers in order.",             0x7209B7, createSlide},
  {"memory",   "Memory",     "Puzzle",   "Flip two cards at a time and find all 8 matching pairs.",       0xFF5D8F, createMemory},
  {"lights",   "Lights Out", "Puzzle",   "Tap a light to toggle it and its neighbours. Turn all off.",    0xFFD166, createLightsOut},
  {"mines",    "Mines",      "Puzzle",   "Tap to open a square. Press and hold to place a flag.",         0x6C757D, createMines},
  {"simon",    "Simon",      "Puzzle",   "Watch the colour pattern, then repeat it by tapping the pads.", 0xF72585, createSimon},
  {"reversi",  "Reversi",    "Strategy", "Flip the AI's discs. Tap a highlighted square to play.",        0x2A9D8F, createReversi},
  {"c4",       "Connect 4",  "Strategy", "Tap a column to drop a disc. Connect four before the AI.",      0x3A86FF, createConnect4},
  {"ttt",      "Tic-Tac-Toe","Strategy", "Tap a square to play X against the computer.",                  0x00B4D8, createTicTacToe},
};

static RetroGame *cur = nullptr;
static int curIdx = -1, req = -1;
static bool stopReq = false, sessionBest = false;
static uint32_t lastMs = 0, sessionStart = 0;
static bool touching = false, armed = false, backDown = false;
static int missFrames = 0, sx = 0, sy = 0, lastX = 0, lastY = 0;

// phone control
static bool rtActive = false;
static uint32_t rtUntil = 0;
static int rtx = 0, rty = 0, pendSwipe = 0;

static const int BX = 248, BY = 8, BW = 64, BH = 32, SWIPE = 24;

static void drawBack(bool pressed) {
  uint16_t fill = pressed ? accent565() : card565();
  tft.fillRoundRect(BX, BY, BW, BH, 8, fill);
  tft.setFont(&lgfx::fonts::Font2);
  tft.setTextColor(pressed ? rgb(0, 0, 0) : rgb(255, 255, 255), fill);
  tft.drawCenterString("BACK", BX + BW / 2, BY + (BH - 16) / 2);
}

static void drawPanel() {
  tft.fillRect(240, 0, 80, 240, panel565());
  drawBack(false);
  hudText(tft, 214, diff_name(settings().diff), accent565());
}

static void leaveGame() {
  tft.waitDMA();
  if (cur) {
    cur->onExit(); delete cur; cur = nullptr;
    profile_on_game_end(curIdx, (millis() - sessionStart) / 1000, sessionBest);
  }
  curIdx = -1; sessionBest = false;
  touching = backDown = false; rtActive = false; pendSwipe = 0;
  tft.fillScreen(0);
  lv_obj_invalidate(lv_scr_act());   // hand the display back to LVGL
}

namespace GameManager {

size_t count() { return sizeof(GAMES) / sizeof(GAMES[0]); }
const GameInfo &info(size_t i) { return GAMES[i]; }

void requestLaunch(size_t i) { if (i < count()) req = (int)i; }
void requestStop() { if (cur) stopReq = true; }
bool hasRequest() { return req >= 0; }
bool running() { return cur != nullptr; }
const char *runningId() { return (cur && curIdx >= 0) ? GAMES[curIdx].id : ""; }

void remoteTouch(int state, int x, int y) {
  if (!cur) return;
  if (state == 0) { rtActive = false; return; }
  rtActive = true; rtx = x < 0 ? 0 : (x > 239 ? 239 : x); rty = y < 0 ? 0 : (y > 239 ? 239 : y);
  rtUntil = millis() + 70;               // a quick tap still lasts a few frames
}
void remoteSwipe(int dir) { if (cur) pendSwipe = dir; }

void startRequested() {
  if (req < 0) return;
  int idx = req;
  req = -1;
  if (cur) leaveGame();
  cur = GAMES[idx].create();
  if (!cur) return;
  curIdx = idx; sessionStart = millis(); sessionBest = false;
  tft.waitDMA();                   // LVGL's last DMA flush must be finished before we draw directly
  tft.fillScreen(0);
  drawPanel();
  touching = backDown = false; rtActive = false; pendSwipe = 0; stopReq = false;
  armed = false;                   // ignore the finger that tapped PLAY until it lifts
  missFrames = 0;
  if (!cur->onStart(tft)) { delete cur; cur = nullptr; curIdx = -1; leaveGame(); return; }
  lastMs = millis();
}

void tick() {
  if (!cur) return;
  if (stopReq) { stopReq = false; leaveGame(); return; }
  uint32_t now = millis();
  uint32_t dt = now - lastMs;
  if (dt < 10) return;               // up to ~100 fps cap, non-blocking
  lastMs = now;
  if (dt > 100) dt = 100;

  uint16_t x = 0, y = 0;
  bool t = touch_read(x, y);
  if (!t) armed = true;
  if (!armed) t = false;
  if (!t && (rtActive || millis() < rtUntil)) {      // phone control acts like a finger
    t = true; x = rtx; y = rty; armed = true;
  }
  if (pendSwipe) { cur->onSwipe(pendSwipe); pendSwipe = 0; }

  if (t) {
    missFrames = 0;
    bool inBack = (x >= BX && x < BX + BW && y >= BY && y < BY + BH);
    if (inBack) {
      if (!backDown) { backDown = true; drawBack(true); leaveGame(); return; }
    } else if (x < 240) {
      if (!touching) {
        touching = true; sx = x; sy = y; lastX = x; lastY = y;
        cur->onTouch(x, y);
      } else {
        lastX = x; lastY = y;
        cur->onTouchMove(x, y);
        int dx = x - sx, dy = y - sy;
        if (abs(dx) >= SWIPE || abs(dy) >= SWIPE) {
          int dir = abs(dx) > abs(dy) ? (dx > 0 ? IN_RIGHT : IN_LEFT) : (dy > 0 ? IN_DOWN : IN_UP);
          cur->onSwipe(dir);
          sx = x; sy = y;                    // re-anchor so continuous drags give repeated swipes
        }
      }
    }
  } else {
    if (touching && ++missFrames >= 2) {     // debounce: 2 empty reads = finger lifted
      touching = false;
      cur->onRelease(lastX, lastY);
    }
  }

  cur->onUpdate(dt);
  cur->onRender(tft);
}

// separate high-score tables per difficulty (Normal keeps the plain id)
static void scoreKey(char *out, const char *id) {
  int d = settings().diff;
  snprintf(out, 16, "%.12s%s", id, d == 0 ? "_e" : (d == 2 ? "_h" : ""));
}

uint32_t highScore(const char *id) {
  Preferences p;
  char k[16]; scoreKey(k, id);
  if (!p.begin("rs_scores", false)) return 0;
  uint32_t v = p.getUInt(k, 0);
  p.end();
  return v;
}

bool submitScore(const char *id, uint32_t score) {
  Preferences p;
  if (!p.begin("rs_scores", false)) return false;
  char k[16]; scoreKey(k, id);
  bool better = score > p.getUInt(k, 0);
  if (better) { p.putUInt(k, score); sessionBest = true; }   // saved once at game over, never per frame
  p.end();
  return better;
}

}  // namespace GameManager
