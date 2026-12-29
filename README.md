# Focus Tracker

A desk display for focused work, built on the ESP8266. It shows the time, the current week and a Pomodoro timer on a 320×240 colour screen, and is controlled from a web page on your local network.

## Screenshots

| Dashboard | Focus |
|---|---|
| ![Dashboard with clock, timer and week](docs/images/dashboard.png) | ![Large timer with the current task](docs/images/focus.png) |
| **Stats** | **Clock** |
| ![Focus time for each day this week](docs/images/stats.png) | ![Large clock and date](docs/images/clock.png) |

**Web page**

![Timer controls and weekly history in the browser](docs/images/web-page.png)

## Features

- **Pomodoro timer** that runs on the device, with adjustable focus, break and long break lengths
- **Four views:** dashboard, focus, weekly stats and clock
- **Web page** to control the timer, switch views and name the current task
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

Connect power, ground and backlight as specified for your display module.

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

## Data storage

The full history is kept in the first computer browser that opens the page. Finished sessions wait on the device until that browser has saved them, so the page does not need to stay open. Clearing the browser's site data deletes the history, so download a CSV backup regularly.

The web page has no login. Anyone on the same network can control the tracker.

## Development

| Task | Command |
|---|---|
| Run the timer tests | `pio test -e native` |
| Flash the display test build | `pio run -e screens -t upload` |
| Compare the display with the designs | `python3 tools/compare_screens.py <port> <output folder>` |

The comparison needs Pillow and pyserial. Flash the main firmware again afterwards.

- `src/`: firmware
- `web/`: web page, embedded in the firmware at build time
- `docs/images/`: screenshots
- `design/`: screen designs and the script that renders them
- `tools/`: build and test scripts
- `test/`: timer tests
