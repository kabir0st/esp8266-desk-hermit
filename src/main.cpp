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

    panel_cfg.invert = false;

    _panel.config(panel_cfg);

    setPanel(&_panel);
  }
};

LGFX lcd;


// animation
int bar = 0;
int speed = 2;

unsigned long fpsTimer;
int frames = 0;
int fps = 0;


void drawStaticUI()
{
  lcd.fillScreen(TFT_BLACK);

  lcd.setTextColor(TFT_WHITE);
  lcd.setTextSize(2);

  lcd.fillRoundRect(10,10,220,45,8,TFT_BLUE);

  lcd.setCursor(35,25);
  lcd.print("ESP8266 TFT");


  // gauge
  lcd.drawCircle(120,130,70,TFT_WHITE);
  lcd.drawCircle(120,130,65,TFT_WHITE);


  lcd.setCursor(70,220);
  lcd.print("STATUS");


  lcd.drawRect(20,260,200,25,TFT_WHITE);

}


void setup()
{
  lcd.init();
  lcd.setRotation(0);

  drawStaticUI();

  fpsTimer = millis();
}


void loop()
{
  // erase old bar
  lcd.fillRect(23,263,194,19,TFT_BLACK);


  bar += speed;

  if(bar >= 190 || bar <= 0)
    speed = -speed;


  lcd.fillRect(23,263,bar,19,TFT_GREEN);


  // FPS
  frames++;

  if(millis()-fpsTimer >= 1000)
  {
    fps = frames;
    frames = 0;
    fpsTimer = millis();


    lcd.fillRect(0,295,120,25,TFT_BLACK);

    lcd.setCursor(5,300);
    lcd.setTextColor(TFT_WHITE);
    lcd.setTextSize(2);

    lcd.print("FPS:");
    lcd.print(fps);

    Serial.println(fps);
  }
}