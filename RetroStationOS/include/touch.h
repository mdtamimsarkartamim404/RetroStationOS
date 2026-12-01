#pragma once
#include <Arduino.h>
// Own XPT2046 driver (bit-bang on GPIO 25/32/39/33, IRQ 36) + calibration.
uint8_t cfg_rotation();                      // saved screen rotation (1 or 3)
void cfg_toggle_rotation();                  // flip 180 deg; call ESP.restart() afterwards
void touch_begin(uint8_t rotation);          // init pins, load calibration, 1.5 s recalibrate window
void touch_calibrate();                      // 4-point calibration, saved per rotation
bool touch_read(uint16_t &x, uint16_t &y);   // screen coordinates (landscape 320x240)
