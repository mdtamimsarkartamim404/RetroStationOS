#pragma once
#include "game.h"

namespace GameManager {
size_t count();
const GameInfo &info(size_t i);

void requestLaunch(size_t i);   // safe to call from an LVGL callback or the web server
void requestStop();             // same as pressing BACK
bool hasRequest();
void startRequested();          // call from loop(), never from a callback
bool running();
const char *runningId();        // "" when no game is running
void tick();                    // one non-blocking game frame step

// phone control (web): inject a touch / swipe into the running game
void remoteTouch(int state, int x, int y);   // state 0 up, 1 down, 2 move; x,y in play-area pixels (0..239)
void remoteSwipe(int dir);                   // IN_UP / IN_DOWN / IN_LEFT / IN_RIGHT

uint32_t highScore(const char *id);
bool submitScore(const char *id, uint32_t score);  // true if new best
}
