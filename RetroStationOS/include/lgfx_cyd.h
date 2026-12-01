#pragma once
#include <LovyanGFX.hpp>
#include "pins.h"

// ESP32-2432S028R. Panel type is chosen in pins.h (PANEL_ST7789 / PANEL_INVERT).
class LGFX : public lgfx::LGFX_Device {
#if PANEL_ST7789
  lgfx::Panel_ST7789  _panel;
#else
  lgfx::Panel_ILI9341 _panel;
#endif
  lgfx::Bus_SPI       _bus;
  lgfx::Light_PWM     _light;

public:
  void setSpeed(uint32_t hz) {           // call before init()
    auto c = _bus.config();
    c.freq_write = hz;
    _bus.config(c);
  }
  LGFX() {
    {
      auto c = _bus.config();
      c.spi_host   = HSPI_HOST;
      c.spi_mode   = 0;
      c.freq_write = PANEL_SPI_MHZ * 1000000;
      c.freq_read  = 16000000;
      c.spi_3wire  = false;
      c.use_lock   = true;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = PIN_TFT_SCK;
      c.pin_mosi = PIN_TFT_MOSI;
      c.pin_miso = PIN_TFT_MISO;
      c.pin_dc   = PIN_TFT_DC;
      _bus.config(c);
      _panel.setBus(&_bus);
    }
    {
      auto c = _panel.config();
      c.pin_cs   = PIN_TFT_CS;
      c.pin_rst  = PIN_TFT_RST;
      c.pin_busy = -1;
      c.panel_width  = 240;
      c.panel_height = 320;
      c.offset_x = 0;
      c.offset_y = 0;
      c.offset_rotation = PANEL_OFFSET_ROTATION;
      c.dummy_read_pixel = 8;
      c.dummy_read_bits  = 1;
      c.readable   = false;
      c.invert     = PANEL_INVERT;
      c.rgb_order  = PANEL_RGB_ORDER;
      c.dlen_16bit = false;
      c.bus_shared = false;
      _panel.config(c);
    }
    {
      auto c = _light.config();
      c.pin_bl      = PIN_TFT_BL;
      c.invert      = false;
      c.freq        = 44100;
      c.pwm_channel = 7;
      _light.config(c);
      _panel.setLight(&_light);
    }
    setPanel(&_panel);
  }
};
