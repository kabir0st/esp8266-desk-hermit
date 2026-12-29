#pragma once
#include <LovyanGFX.hpp>

class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7789 _panel;
  lgfx::Bus_SPI _bus;

public:
  LGFX()
  {
    auto bus_cfg = _bus.config();
    bus_cfg.pin_sclk = D5;
    bus_cfg.pin_mosi = D7;
    bus_cfg.pin_miso = -1;
    bus_cfg.pin_dc   = D3;
    bus_cfg.freq_write = 40000000;
    _bus.config(bus_cfg);
    _panel.setBus(&_bus);

    auto panel_cfg = _panel.config();
    panel_cfg.pin_cs  = D8;
    panel_cfg.pin_rst = D0;
    panel_cfg.panel_width  = 240;
    panel_cfg.panel_height = 320;
    panel_cfg.invert = true;  // this panel shows black as white without it
    _panel.config(panel_cfg);

    setPanel(&_panel);
  }
};

extern LGFX lcd;
