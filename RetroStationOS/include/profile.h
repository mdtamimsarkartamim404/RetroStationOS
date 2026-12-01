#pragma once
#include <Arduino.h>
// XP / level / achievements. XP is earned from play time, new high scores and Hard mode.
struct ProfileInfo { uint32_t xp = 0; uint32_t plays = 0; uint32_t playSec = 0; uint32_t tried = 0; uint32_t ach = 0; };
void profile_load();
void profile_on_game_end(int gameIdx, uint32_t seconds, bool newBest);
const ProfileInfo &profile();
int profile_level();
uint32_t profile_level_base();          // xp needed for the current level
uint32_t profile_level_next();          // xp needed for the next level
int profile_tried_count();
int ach_count();
const char *ach_name(int i);
const char *ach_desc(int i);
bool ach_unlocked(int i);
const char *profile_take_toast();       // name of a newly unlocked achievement (once), or nullptr
