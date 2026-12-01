// RetroStation OS - dashboard (LVGL 8.3), game manager, native games, phone control
#include <Arduino.h>
#include <lvgl.h>
#include "gfx.h"
#include "version.h"
#include "pins.h"
#include "touch.h"
#include "game_manager.h"
#include "ui_home.h"
#include "settings.h"
#include "softclock.h"
#include "wifitime.h"
#include "ui_theme.h"
#include "webctl.h"
#include "profile.h"

LGFX tft;

static const uint16_t SCR_W = 320;
static const uint16_t SCR_H = 240;

// Two small partial render buffers: 320 x 12 lines each (7.7 KB each). LVGL renders into one
// while DMA sends the other to the display. No full-screen framebuffer.
static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[SCR_W * 12];
static lv_color_t buf2[SCR_W * 12];

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *c) {
  uint32_t w = a->x2 - a->x1 + 1;
  uint32_t h = a->y2 - a->y1 + 1;
  // The write transaction is kept open (tft.startWrite() in setup), so this only queues the DMA.
  tft.pushImageDMA(a->x1, a->y1, w, h, (const lgfx::swap565_t *)&c->full);
  lv_disp_flush_ready(drv);
}

static void touch_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
  uint16_t x, y;
  if (touch_read(x, y)) {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = x;
    data->point.y = y;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

void setup() {
  Serial.begin(115200);
  settings_load();                                  // needed before init: display speed
  tft.setSpeed(settings().spi ? 80000000UL : PANEL_SPI_MHZ * 1000000UL);
  tft.init();
  // Force landscape: rotations alternate portrait/landscape, so if the chosen
  // one gives a portrait buffer, step to the next landscape-capable one.
  uint8_t rot = cfg_rotation();          // 1 or 3 (flip with the FLIP button or BOOT at startup)
  tft.setRotation(rot);
  if (tft.width() < tft.height()) tft.setRotation((rot + 1) & 3);
  Serial.printf("Display %dx%d\n", (int)tft.width(), (int)tft.height());
  tft.setBrightness(settings().bright);
  tft.fillScreen(TFT_BLACK);

  // Screen test (1.5 s): the red border must touch all 4 edges, text must read
  // normally, and "TL" must be at the top-left corner.
  tft.drawRect(0, 0, tft.width(), tft.height(), TFT_RED);
  tft.drawRect(1, 1, tft.width() - 2, tft.height() - 2, TFT_RED);
  tft.setFont(&lgfx::fonts::Font2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("TL", 6, 6);
  tft.drawRightString("TR", tft.width() - 6, 6);
  tft.drawString("BL", 6, tft.height() - 22);
  tft.drawRightString("BR", tft.width() - 6, tft.height() - 22);
  tft.drawCenterString("320x240 landscape test", tft.width() / 2, tft.height() / 2 - 8);
  tft.drawCenterString("Touch = recalibrate  |  BOOT = flip screen", tft.width() / 2, tft.height() / 2 + 20);
  touch_begin(rot);   // 1.5 s window, then loads saved calibration
  tft.fillScreen(TFT_BLACK);

  softclock_begin();
  profile_load();
  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf1, buf2, SCR_W * 12);

  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCR_W;
  disp_drv.ver_res = SCR_H;
  disp_drv.flush_cb = flush_cb;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = touch_cb;
  lv_indev_drv_register(&indev_drv);

  ui_theme_apply();       // LVGL theme with the saved accent colour, before any widget exists
  ui_home_create();
  ui_splash_run();        // animated boot splash, fades into the dashboard
  wifitime_begin();       // auto time / phone control: Wi-Fi starts in the background
  tft.startWrite();     // keep one transaction open: LVGL flushes then run by DMA without per-area setup
  Serial.printf("%s %s ready. Free heap: %u\n", RS_NAME, RS_VERSION, ESP.getFreeHeap());
}

// Rendering ownership: exactly one of {LVGL, running game} draws per loop pass.
void loop() {
  static bool wasRunning = false;
  wifitime_loop();
  webctl_loop();                                   // phone control requests (same task as LVGL: no locking)
  if (GameManager::hasRequest()) GameManager::startRequested();   // never from an LVGL callback
  if (GameManager::running()) {
    GameManager::tick();
    wasRunning = true;
    delay(1);
    return;
  }
  if (wasRunning) {
    wasRunning = false; tft.waitDMA(); ui_home_refresh();
    if (const char *t = profile_take_toast()) ui_home_toast(t);      // achievement unlocked
  }
  if (webctl_take_ui_dirty()) { ui_theme_apply(); ui_home_apply_theme(); }
  softclock_loop();
  uint32_t wait = lv_timer_handler();             // ms until LVGL needs to run again
  delay(wait > 6 ? 6 : (wait ? wait : 1));
}
