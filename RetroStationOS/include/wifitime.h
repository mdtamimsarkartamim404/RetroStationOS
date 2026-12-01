#pragma once
#include <Arduino.h>
// Non-blocking Wi-Fi + NTP time sync, and the Wi-Fi side of "Phone control".
// With phone control off, Wi-Fi is switched on only for the sync and then off again.
// With phone control on, Wi-Fi stays up: it joins the saved network, or starts its own
// access point "RetroStation" (password retro1234) when none is saved or it cannot connect.
void wifitime_begin();
void wifitime_loop();                            // call from loop()
void wifitime_sync_now();
void wifitime_set_creds(const char *ssid, const char *pass);
bool wifitime_has_creds();
const char *wifitime_saved_ssid();
bool wifitime_busy();
const char *wifitime_status();
int wifitime_scan(char *out, size_t n);          // blocking (~3 s): "ssid1\nssid2\n..." -> count
void wifitime_apply_web(bool on);                // phone control switch
const char *wifitime_web_info();                 // "Open http://192.168.x.x ..."
