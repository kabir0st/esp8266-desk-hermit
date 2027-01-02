# ESP8266 Desk Hermit

A small desk companion for focused work. It shows the time, the current week and a Pomodoro timer on a 320×240 colour screen, and is controlled from a web page on your local network.

![The tracker on a desk, showing the dashboard](images/PXL_20261229_155537976.MP.jpg)

**[See all screens](docs/screens.md)**

## Brightness without a backlight pin

The display used here, a GMT020-02-7P, has no backlight pin, so its backlight is always fully on. The tracker dims the picture instead:

- Every colour is multiplied by the chosen brightness before it is drawn. Darker pixels let less of the backlight through.
- The design is mostly black, so nearly all the visible light comes from text and bars. Darkening those dims the whole screen.
- Bars and lines are dimmed less than text, so the timer's progress stays readable at 20%.

Black areas still glow faintly in a dark room, and power use stays about the same. The code is in `viewsBrightness()` in `src/views.cpp`.

## Features

- **Pomodoro timer** that runs on the device, with adjustable focus, break and long break lengths
- **Five views:** dashboard, focus, weekly stats, clock and analog clock
- **Four analog clock faces**, with the running timer marked on the dial
- **Schedule** of daily activities, such as a workout from 17:00 to 18:00, shown on the clocks
- **Web page** to control the timer, switch views, name the current task and set the screen brightness
- **Chime on your phone** when focus and break change, also with the phone locked
- **Weekly history** by day and task, with CSV backup and restore
- **Wi-Fi setup from a phone**, with no credentials in the code

## Hardware

- NodeMCU v2 or another ESP8266 board with 4 MB of flash
- 240×320 SPI TFT with an ST7789 controller

| TFT | NodeMCU |
|---|---|
| SCK / SCL | D5 |
| MOSI / SDA | D7 |
| DC | D3 |
| CS | D8 |
| RST | D0 |

Connect power and ground as specified for your display module, and the backlight if it has a pin for it.

Tested with a GMT020-02-7P 2.0-inch display and an ideaspark ESP8266 board. That board's built-in 0.96-inch OLED is not used.

![Back of the tracker, with the display wired to the ESP8266 board](images/backward.webp)

## Getting started

Requires [PlatformIO](https://platformio.org/).

1. Set your timezone in `src/config.h`.
2. Build and flash the firmware:
   ```sh
   pio run -t upload
   ```
3. Scan the QR code on the screen to join the `Focus-Setup` network, then choose your Wi-Fi. The ESP8266 supports 2.4 GHz networks only.
4. Open `http://focus.local` on your computer, or use the IP address shown on the screen.

If black appears as white on your display, change `panel_cfg.invert` in `src/display.h`.

## Sound

The tracker has no speaker, so the web page makes the sound: rising notes when focus starts, falling notes when a break starts.

1. Open the page on your phone and turn on **Sound on this device**. The choice is saved for that browser only.
2. Start the timer from the phone. You can then lock it, but keep the page open in a tab.

- The chime uses the phone's media volume.
- While the timer runs, the page plays a hum too quiet to hear, because phones suspend a locked page that is not playing anything. This can pause music on the phone, and may show a media player on its lock screen.
- After a reload, or when another app has taken over the sound, the page asks for a tap to turn the sound back on.
- If you start the timer from another device while the phone is locked, the phone may not notice until you unlock it.
- If the chime stops coming when the phone is locked, set the browser's battery use to unrestricted in the Android settings.

## Schedule

Add activities under **Schedule** on the web page, each with a name, start and end, days of the week and a colour. Tap one to change or delete it.

- The analog clock marks the next 12 hours as coloured arcs, so a mark at 5 is never both morning and evening. What has passed of the current activity is darker.
- The dashboard and both clocks name the current activity and when it ends, or else the next one and when it starts.
- There is room for 12 activities, each from 5 minutes to 12 hours long. An activity can run past midnight, and then belongs to the day it starts on.
- The schedule is only shown. It does not start the timer or play a sound.

## Data storage

The schedule and the settings are stored on the device, so every browser shows the same ones.

The full history is kept in the first computer browser that opens the page. Finished sessions wait on the device until that browser has saved them, so the page does not need to stay open. Clearing the browser's site data deletes the history, so download a CSV backup regularly.

The web page has no login. Anyone on the same network can control the tracker.

## Development

| Task | Command |
|---|---|
| Run the timer and schedule tests | `pio test -e native` |
| Flash the display test build | `pio run -e screens -t upload` |
| Compare the display with the designs | `python3 tools/compare_screens.py <port> <output folder>` |

The comparison needs Pillow and pyserial. Flash the main firmware again afterwards.

- `src/`: firmware
- `web/`: web page, embedded in the firmware at build time
- `docs/`: screenshots of every screen
- `images/`: photos
- `design/`: screen designs and the script that renders them
- `tools/`: build and test scripts
- `test/`: timer and schedule tests
