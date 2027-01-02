#ifndef SCREENS
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <WiFiManager.h>
#include <sys/time.h>

#include "config.h"
#include "history.h"
#include "pomodoro.h"
#include "settings.h"
#include "util.h"
#include "views.h"
#include "web.h"

static Pomodoro timer;
static uint32_t addressUntil;

static void connectWifi() {
  // A new password each time, only shown on the screen.
  static char password[9];
  snprintf(password, sizeof password, "%08u", (unsigned)(RANDOM_REG32 % 100000000u));

  WiFiManager wm;
  wm.setDebugOutput(false);
  wm.setHostname(HOSTNAME);
  wm.setConnectTimeout(30);
  wm.setConfigPortalTimeout(300);
  wm.setAPCallback([](WiFiManager*) {
    Serial.println("No Wi-Fi yet. Setup network: " SETUP_WIFI);
    viewsWifiSetup(SETUP_WIFI, password);
  });
  viewsMessage("Connecting to Wi-Fi...");
  // Try again from the start after five minutes, in case the router was only restarting.
  if (!wm.autoConnect(SETUP_WIFI, password)) ESP.restart();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  if (!LittleFS.begin()) Serial.println("Storage could not be opened");
  settingsBegin();
  historyBegin();
  for (int i = 0; i < 3; i++) timer.minutes[i] = settings.minutes[i];

  lcd.init();
  lcd.setRotation(settings.flip ? 3 : 1);
  viewsBrightness(settings.brightness);
  connectWifi();
  configTime(TIMEZONE, "pool.ntp.org", "time.google.com");
  webBegin(timer);

  String ip = WiFi.localIP().toString();
  Serial.printf("Ready at http://" HOSTNAME ".local or http://%s, %u bytes free\n", ip.c_str(), ESP.getFreeHeap());
  viewsMessage("Open on your computer", "http://" HOSTNAME ".local", ("or http://" + ip).c_str());
  addressUntil = millis() + 8000;
}

static void finishSession(const FocusSession& s) {
  uint32_t start = time(nullptr) - (millis() - s.startedMs) / 1000;
  if (!historyAdd(start, s.minutes, settings.task.c_str())) {
    saveFailed = true;
    Serial.println("Could not save a finished session");
  }
}

static void drawScreen() {
  static uint32_t last = 0;
  static bool flipped = settings.flip;
  static uint8_t brightness = settings.brightness;
  static int day = -1;
  uint32_t ms = millis();
  if (ms - last < 50) return;
  last = ms;

  // Keep the address up for a moment, unless the timer is already in use.
  if (addressUntil) {
    if ((int32_t)(ms - addressUntil) < 0 && timer.run() == READY) return;
    addressUntil = 0;
  }
  if (flipped != settings.flip) {
    flipped = settings.flip;
    lcd.setRotation(flipped ? 3 : 1);
    viewsClear();
  }
  if (brightness != settings.brightness) {
    brightness = settings.brightness;
    viewsBrightness(brightness);
    viewsClear();
  }

  Frame f;
  timeval tv;
  gettimeofday(&tv, nullptr);
  time_t now = tv.tv_sec;
  f.timeKnown = timeKnown(now);
  f.now = *localtime(&now);
  f.ms = tv.tv_usec / 1000;
  f.face = (Face)settings.face;
  if (f.timeKnown && f.now.tm_yday != day) {
    if (day >= 0) timer.newDay();
    day = f.now.tm_yday;
    historyRollover(now);
  }
  f.phase = timer.phase();
  f.run = timer.run();
  f.left = timer.left(ms);
  f.total = timer.total();
  f.since = ms - timer.started();
  f.done = timer.done();
  f.task = settings.task.c_str();
  f.week = historyWeek();
  if (f.timeKnown) f.slotCount = scheduleAhead(schedule, weekday(f.now), f.minute(), f.slots);
  viewsDraw((View)settings.view, f);
}

void loop() {
  webLoop();
  FocusSession s;
  if (timer.tick(millis(), s)) finishSession(s);
  settingsLoop();
  drawScreen();
  delay(1);
}
#endif
