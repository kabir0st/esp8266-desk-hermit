#ifndef SCREENS
#include "web.h"
#include "config.h"
#include "history.h"
#include "page.h"
#include "settings.h"
#include "util.h"
#include "views.h"
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <sys/time.h>

static ESP8266WebServer server(80);
static Pomodoro* timer;
bool saveFailed = false;

static const char* const PHASES[] = {"focus", "break", "long"};
static const char* const RUNS[] = {"ready", "running", "paused"};
static const char* const VIEWS[] = {"dashboard", "focus", "stats", "idle", "analog"};
static const char* const FACES[] = {"classic", "numbers", "minimal", "full"};

// Each browser makes up an ID for itself. The one that keeps the history is the owner.
static bool isOwner() { return settings.owner.length() && server.arg("me") == settings.owner; }

static void sendState() {
  uint32_t now = millis();
  const Week& w = historyWeek();
  char s[512];
  snprintf(s, sizeof s,
    "{\"phase\":\"%s\",\"run\":\"%s\",\"left\":%u,\"total\":%u,\"done\":%u,\"view\":\"%s\",\"face\":\"%s\",\"flip\":%s,\"brightness\":%u,"
    "\"minutes\":[%u,%u,%u],\"pending\":%u,\"saveFailed\":%s,\"owned\":%s,\"mine\":%s,\"time\":%lu,\"schedule\":%u,",
    PHASES[timer->phase()], RUNS[timer->run()], (unsigned)timer->left(now), (unsigned)timer->total(),
    timer->done(), VIEWS[settings.view], FACES[settings.face], settings.flip ? "true" : "false", settings.brightness,
    settings.minutes[0], settings.minutes[1], settings.minutes[2], historyPending(), saveFailed ? "true" : "false",
    settings.owner.length() ? "true" : "false", isOwner() ? "true" : "false", (unsigned long)time(nullptr),
    (unsigned)scheduleVersion);
  String json = s;
  json += "\"task\":\"" + jsonEscape(settings.task.c_str()) + "\",\"ownerHost\":\"" +
    jsonEscape(settings.ownerHost.c_str()) + "\",\"week\":{\"monday\":\"" + w.monday + "\",\"minutes\":[";
  for (int i = 0; i < 7; i++) json += String(i ? "," : "") + w.minutes[i];
  json += "],\"sessions\":[";
  for (int i = 0; i < 7; i++) json += String(i ? "," : "") + w.sessions[i];
  json += "]}}";
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(200, "application/json", json);
}

static int indexOf(const char* const* names, int n, const String& s) {
  for (int i = 0; i < n; i++)
    if (s == names[i]) return i;
  return -1;
}

static void bad(const char* why) { server.send(400, "text/plain", why); }

static void postTimer() {
  // If the internet time server cannot be reached, take the time from the browser.
  time_t theirs = strtoul(server.arg("now").c_str(), nullptr, 10);
  if (!timeKnown(time(nullptr)) && timeKnown(theirs)) {
    timeval tv = {theirs, 0};
    settimeofday(&tv, nullptr);
  }
  const String& action = server.arg("action");
  if (action == "start") {
    if (!timeKnown(time(nullptr))) return bad("The time is not known yet");
    timer->start(millis());
  } else if (action == "pause") timer->pause(millis());
  else if (action == "reset") timer->reset();
  else if (action == "skip") timer->skip(millis());
  else return bad("Unknown action");
  sendState();
}

static void postView() {
  int v = indexOf(VIEWS, 5, server.arg("view"));
  if (v < 0) return bad("Unknown view");
  settings.view = v;
  settingsChanged();
  sendState();
}

static void postSettings() {
  static const char* const LENGTHS[] = {"focus", "break", "long"};
  for (int i = 0; i < 3; i++) {
    if (!server.hasArg(LENGTHS[i])) continue;
    int m = server.arg(LENGTHS[i]).toInt();
    if (m < 1 || m > 90) return bad("Lengths must be 1 to 90 minutes");
    settings.minutes[i] = timer->minutes[i] = m;
  }
  if (server.hasArg("brightness")) {
    int b = server.arg("brightness").toInt();
    if (b < 20 || b > 100) return bad("Brightness must be 20 to 100");
    settings.brightness = b;
  }
  if (server.hasArg("face")) {
    int i = indexOf(FACES, 4, server.arg("face"));
    if (i < 0) return bad("Unknown clock face");
    settings.face = i;
  }
  if (server.hasArg("task")) settings.task = cleanText(server.arg("task"), 80);
  if (server.hasArg("flip")) settings.flip = server.arg("flip") == "1";
  settingsChanged();
  sendState();
}

static void getSchedule() {
  String json = "[";
  for (int i = 0; i < schedule.count; i++) {
    const Activity& a = schedule.list[i];
    json += String(i ? ",[" : "[") + a.start + "," + a.end + "," + a.days + "," + a.color + ",\"" + jsonEscape(a.name) + "\"]";
  }
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(200, "application/json", json + "]");
}

static void postSchedule() {
  if (!server.hasArg("list")) return bad("Missing list");
  // The page sends the whole schedule, so it must have seen the latest one.
  if (strtoul(server.arg("version").c_str(), nullptr, 10) != scheduleVersion)
    return bad("The schedule was changed on another device. Try again");
  const char* problem = scheduleSave(server.arg("list"));
  if (problem) return bad(problem);
  sendState();
}

static void postOwner() {
  if (server.hasArg("release")) {
    if (!isOwner()) return bad("Not the history browser");
    settings.owner = settings.ownerHost = "";
  } else {
    String id = cleanText(server.arg("me"), 32);
    if (id.length() < 8) return bad("Missing ID");
    settings.owner = id;
    settings.ownerHost = cleanText(server.arg("host"), 64);
  }
  settingsChanged();
  sendState();
}

static void getSessions() {
  if (!isOwner()) return bad("Not the history browser");
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  historySend([](const char* s) { server.sendContent(s); });
  server.sendContent("");
}

static void postAck() {
  if (!isOwner()) return bad("Not the history browser");
  historyAck(server.arg("starts"));
  saveFailed = false;
  sendState();
}

static void postWeek() {
  if (!isOwner()) return bad("Not the history browser");
  historySetWeek(server.arg("monday"), server.arg("minutes"), server.arg("sessions"));
  sendState();
}

void webBegin(Pomodoro& t) {
  timer = &t;
  server.on("/", HTTP_GET, [] {
    server.sendHeader(F("Content-Encoding"), F("gzip"));
    server.sendHeader(F("Cache-Control"), F("no-cache"));
    server.send_P(200, "text/html; charset=utf-8", (PGM_P)PAGE, sizeof PAGE);
  });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/timer", HTTP_POST, postTimer);
  server.on("/api/view", HTTP_POST, postView);
  server.on("/api/settings", HTTP_POST, postSettings);
  server.on("/api/schedule", HTTP_GET, getSchedule);
  server.on("/api/schedule", HTTP_POST, postSchedule);
  server.on("/api/owner", HTTP_POST, postOwner);
  server.on("/api/sessions", HTTP_GET, getSessions);
  server.on("/api/ack", HTTP_POST, postAck);
  server.on("/api/week", HTTP_POST, postWeek);
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  server.begin();
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
}

void webLoop() {
  server.handleClient();
  MDNS.update();
}
#endif
