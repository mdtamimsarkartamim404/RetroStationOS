#include <Preferences.h>
#include <math.h>
#include "profile.h"
#include "game_manager.h"
#include "settings.h"

static ProfileInfo P;
static uint32_t toastQ = 0;

struct Ach { const char *name, *desc; };
static const Ach ACH[] = {
  {"First Steps", "Play your first game"},
  {"Regular", "Play 10 games"},
  {"Dedicated", "Play 50 games"},
  {"Explorer", "Try 5 different games"},
  {"Collector", "Try 15 different games"},
  {"Completionist", "Try every game"},
  {"Record Breaker", "Set a new high score"},
  {"Half Hour", "Play for 30 minutes"},
  {"Marathon", "Play for 2 hours"},
  {"Rising Star", "Reach level 5"},
  {"Challenger", "Finish a game on Hard"},
  {"Veteran", "Reach level 10"},
};

const ProfileInfo &profile() { return P; }
int ach_count() { return sizeof(ACH) / sizeof(ACH[0]); }
const char *ach_name(int i) { return ACH[i].name; }
const char *ach_desc(int i) { return ACH[i].desc; }
bool ach_unlocked(int i) { return (P.ach >> i) & 1; }
int profile_tried_count() { return __builtin_popcount(P.tried); }

int profile_level() { return 1 + (int)sqrtf(P.xp / 40.0f); }
uint32_t profile_level_base() { int l = profile_level(); return 40u * (l - 1) * (l - 1); }
uint32_t profile_level_next() { int l = profile_level(); return 40u * l * l; }

static void save() {
  Preferences p;
  if (!p.begin("rs_prof", false)) return;
  p.putUInt("xp", P.xp); p.putUInt("pl", P.plays); p.putUInt("ps", P.playSec);
  p.putUInt("tr", P.tried); p.putUInt("ac", P.ach);
  p.end();
}

void profile_load() {
  Preferences p;
  if (!p.begin("rs_prof", false)) return;
  P.xp = p.getUInt("xp", 0); P.plays = p.getUInt("pl", 0); P.playSec = p.getUInt("ps", 0);
  P.tried = p.getUInt("tr", 0); P.ach = p.getUInt("ac", 0);
  p.end();
}

static void unlock(int i) {
  if (ach_unlocked(i)) return;
  P.ach |= 1u << i;
  toastQ |= 1u << i;
}

void profile_on_game_end(int idx, uint32_t sec, bool newBest) {
  if (sec < 3) return;                              // ignore accidental launches
  P.plays++; P.playSec += sec;
  if (idx >= 0 && idx < 32) P.tried |= 1u << idx;
  uint32_t gain = 10 + (sec / 6 > 50 ? 50 : sec / 6) + (newBest ? 25 : 0) + (settings().diff == 2 ? 10 : 0);
  P.xp += gain;
  if (P.plays >= 1) unlock(0);
  if (P.plays >= 10) unlock(1);
  if (P.plays >= 50) unlock(2);
  int t = profile_tried_count();
  if (t >= 5) unlock(3);
  if (t >= 15) unlock(4);
  if (t >= (int)GameManager::count()) unlock(5);
  if (newBest) unlock(6);
  if (P.playSec >= 1800) unlock(7);
  if (P.playSec >= 7200) unlock(8);
  if (profile_level() >= 5) unlock(9);
  if (settings().diff == 2) unlock(10);
  if (profile_level() >= 10) unlock(11);
  save();
}

const char *profile_take_toast() {
  for (int i = 0; i < ach_count(); i++) if ((toastQ >> i) & 1) { toastQ &= ~(1u << i); return ACH[i].name; }
  return nullptr;
}
