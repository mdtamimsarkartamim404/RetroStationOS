#pragma once
#include <Arduino.h>
#include <time.h>
// The CYD has no battery RTC. The clock starts from the last saved time (or the build time),
// runs from the ESP32 timer, is saved every 5 minutes, and is corrected over Wi-Fi (NTP).
void softclock_begin();
void softclock_save();                 // store the current time in flash
void softclock_loop();                 // call from loop()
bool softclock_get(struct tm &t);
void softclock_set(int year, int mon, int day, int hour, int min);
