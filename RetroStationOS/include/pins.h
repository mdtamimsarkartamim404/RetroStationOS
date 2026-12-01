#pragma once
// All pin definitions live here. Verify against your CYD revision.

// TFT (HSPI)
#define PIN_TFT_SCK   14
#define PIN_TFT_MOSI  13
#define PIN_TFT_MISO  12
#define PIN_TFT_CS    15
#define PIN_TFT_DC     2
#define PIN_TFT_RST   -1
#define PIN_TFT_BL    21

// Touch XPT2046 (separate pins; GPIO36/39 are input-only)
#define PIN_TOUCH_CLK  25
#define PIN_TOUCH_MOSI 32
#define PIN_TOUCH_MISO 39
#define PIN_TOUCH_CS   33
#define PIN_TOUCH_IRQ  36

// microSD (VSPI) - used from the SD step onward
#define PIN_SD_SCK   18
#define PIN_SD_MISO  19
#define PIN_SD_MOSI  23
#define PIN_SD_CS     5

// Misc
#define PIN_LED_R  4
#define PIN_LED_G 16
#define PIN_LED_B 17
#define PIN_LDR   34
#define PIN_BOOT   0

// Orientation (forced landscape 320x240)
// SCREEN_ROTATION: 1 or 3 (180 degree flip). If the image is still portrait or
// mirrored, change PANEL_OFFSET_ROTATION (0..7). If only touch is flipped/rotated,
// change TOUCH_OFFSET_ROTATION (0..7).
#define SCREEN_ROTATION       3   // default; can be flipped at runtime (FLIP button / BOOT at startup)
#define PANEL_OFFSET_ROTATION 0
#define TOUCH_OFFSET_ROTATION 0

// Panel type. Two-USB CYD (ST7789) vs one-USB CYD (ILI9341).
// Wrong choice = mirrored text, shifted image, blank strip, wrong colours.
//   PANEL_ST7789 1  -> ST7789 (usually needs PANEL_INVERT 1)
//   PANEL_ST7789 0  -> ILI9341 (usually PANEL_INVERT 0)
#define PANEL_ST7789 1
#define PANEL_INVERT 1
#define PANEL_RGB_ORDER 0   // set 1 if red and blue are swapped

// Touch: read by our own bit-bang XPT2046 driver (touch.cpp), independent of LovyanGFX.
// TOUCH_USE_IRQ 1 -> pen detect via GPIO36 (IRQ low). Set 0 to use pressure instead.
#define TOUCH_USE_IRQ 1

// Display SPI write speed (MHz). 40 is safe. ST7789 boards often accept 80 (faster);
// if you see white lines / noise, go down to 27 or 20.
#define PANEL_SPI_MHZ 40
