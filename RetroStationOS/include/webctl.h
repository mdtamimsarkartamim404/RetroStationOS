#pragma once
// Phone control: a small web server (port 80) with a touch-pad remote, game library and settings.
void webctl_start();
void webctl_stop();
void webctl_loop();                // call from loop(): handles pending requests (no threads)
bool webctl_running();
bool webctl_take_ui_dirty();       // true once after the phone changed theme / accent / clock format
