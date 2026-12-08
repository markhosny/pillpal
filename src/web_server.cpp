#include "web_server.h"
#include "web_assets.h"
#include "config.h"
#include "schedule.h"
#include "event_log.h"
#include "alarm.h"
#include "time_sync.h"
#include "storage.h"
#include "alarm_logic.h"

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <cstring>

namespace WebUi {
namespace {

WebServer server(80);
AppSettings g_settings;

bool bodyTooLarge() {
  // Arduino WebServer exposes content length via header when present.
  if (server.hasHeader("Content-Length")) {
    const long n = server.header("Content-Length").toInt();
    if (n > (long)MAX_HTTP_BODY) {
      return true;
    }
  }
  if (server.arg("plain").length() > MAX_HTTP_BODY) {
    return true;
  }
  return false;
}

String jsonStatus() {
  JsonDocument doc;
  doc["version"] = PILLPAL_VERSION;
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "0.0.0.0";
  doc["wifiConnected"] = WiFi.status() == WL_CONNECTED;
  doc["rssi"] = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
  doc["timeSynced"] = TimeSync::isNtpSynced();
  doc["timeUsable"] = TimeSync::hasUsableTime();
  doc["alarmState"] = Alarm::stateName();
  doc["pendingDoses"] = Alarm::pendingCount();
  doc["language"] = g_settings.language;
  doc["uptimeMs"] = millis();

  JsonObject tz = doc["timezone"].to<JsonObject>();
  tz["name"] = g_settings.tzName;
  tz["posix"] = g_settings.tzPosix;

  struct tm t {};
  if (TimeSync::nowLocal(t)) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02d",
             t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
             t.tm_hour, t.tm_min, t.tm_sec);
    doc["localTime"] = buf;
  } else {
    doc["localTime"] = nullptr;
  }

  if (Alarm::activeDoseIndex() >= 0) {
    JsonObject a = doc["activeDose"].to<JsonObject>();
    a["index"] = Alarm::activeDoseIndex();
    a["name"] = Alarm::activeName();
    a["hour"] = Alarm::activeHour();
    a["minute"] = Alarm::activeMinute();
  }

  int idx = -1, mins = -1;
  const int nowMin = TimeSync::nowMinutes();
  if (nowMin >= 0 && Schedule::nextDose(nowMin, idx, mins)) {
    JsonObject n = doc["nextDose"].to<JsonObject>();
    n["index"] = idx;
    n["hour"] = mins / 60;
    n["minute"] = mins % 60;
    n["name"] = Schedule::slotsConst()[idx].name;
  }

  String out;
  serializeJson(doc, out);
  return out;
}

String jsonSchedule() {
  JsonDocument doc;
  JsonArray arr = doc["doses"].to<JsonArray>();
  // Return only used slots so clients can "Add" into empty capacity.
  for (int i = 0; i < MAX_DOSES; i++) {
    const DoseSlot& s = Schedule::slotsConst()[i];
    if (!s.enabled && (!s.name[0])) {
      continue;
    }
    JsonObject o = arr.add<JsonObject>();
    o["enabled"] = s.enabled;
    o["hour"] = s.hour;
    o["minute"] = s.minute;
    o["name"] = s.name;
  }
  doc["max"] = MAX_DOSES;
  String out;
  serializeJson(doc, out);
  return out;
}

bool parseScheduleBody(const String& body) {
  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    return false;
  }
  if (!doc["doses"].is<JsonArray>()) {
    return false;
  }
  JsonArray arr = doc["doses"].as<JsonArray>();
  DoseSlot tmp[MAX_DOSES];
  size_t n = 0;
  for (JsonObject o : arr) {
    if (n >= MAX_DOSES) {
      break;
    }
    tmp[n].enabled = o["enabled"] | false;
    tmp[n].hour = (uint8_t)constrain((int)(o["hour"] | 0), 0, 23);
    tmp[n].minute = (uint8_t)constrain((int)(o["minute"] | 0), 0, 59);
    const char* name = o["name"] | "";
    pillpal_utf8_truncate(tmp[n].name, sizeof(tmp[n].name), name);
    n++;
  }
  return Schedule::setAll(tmp, n);
}

bool parseSettingsBody(const String& body) {
  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    return false;
  }
  bool changed = false;
  if (doc["language"].is<const char*>()) {
    const char* lang = doc["language"];
    if (strcmp(lang, "ar") == 0 || strcmp(lang, "en") == 0) {
      strncpy(g_settings.language, lang, sizeof(g_settings.language) - 1);
      changed = true;
    }
  }
  if (doc["timezone"].is<JsonObject>()) {
    JsonObject tz = doc["timezone"].as<JsonObject>();
    if (tz["posix"].is<const char*>()) {
      strncpy(g_settings.tzPosix, tz["posix"] | DEFAULT_TZ_POSIX, TZ_STRING_LEN - 1);
      g_settings.tzPosix[TZ_STRING_LEN - 1] = '\0';
      changed = true;
    }
    if (tz["name"].is<const char*>()) {
      strncpy(g_settings.tzName, tz["name"] | DEFAULT_TZ_NAME, sizeof(g_settings.tzName) - 1);
      g_settings.tzName[sizeof(g_settings.tzName) - 1] = '\0';
      changed = true;
    }
    TimeSync::applyTimezone(g_settings.tzPosix);
  }
  if (doc["tzPosix"].is<const char*>()) {
    strncpy(g_settings.tzPosix, doc["tzPosix"] | DEFAULT_TZ_POSIX, TZ_STRING_LEN - 1);
    g_settings.tzPosix[TZ_STRING_LEN - 1] = '\0';
    TimeSync::applyTimezone(g_settings.tzPosix);
    changed = true;
  }
  if (changed) {
    Storage::saveSettings(g_settings);
  }
  return true;
}

void sendCors() {
  // LAN-only device UI: open CORS for local tools. There is no auth — see README.
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,PUT,POST,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void handleOptions() {
  sendCors();
  server.send(204);
}

void handleRoot() {
  sendCors();
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleStatus() {
  sendCors();
  server.send(200, "application/json", jsonStatus());
}

void handleGetSchedule() {
  sendCors();
  server.send(200, "application/json", jsonSchedule());
}

void handlePutSchedule() {
  sendCors();
  if (bodyTooLarge()) {
    server.send(413, "application/json", "{\"error\":\"body too large\"}");
    return;
  }
  if (!parseScheduleBody(server.arg("plain"))) {
    server.send(400, "application/json", "{\"error\":\"invalid schedule\"}");
    return;
  }
  server.send(200, "application/json", jsonSchedule());
}

void handleGetLogs() {
  sendCors();
  JsonDocument doc;
  doc["count"] = EventLog::count();
  JsonArray arr = doc["logs"].to<JsonArray>();
  EventLog::toJson(arr);
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleGetSettings() {
  sendCors();
  JsonDocument doc;
  doc["language"] = g_settings.language;
  JsonObject tz = doc["timezone"].to<JsonObject>();
  tz["name"] = g_settings.tzName;
  tz["posix"] = g_settings.tzPosix;
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handlePutSettings() {
  sendCors();
  if (bodyTooLarge()) {
    server.send(413, "application/json", "{\"error\":\"body too large\"}");
    return;
  }
  if (!parseSettingsBody(server.arg("plain"))) {
    server.send(400, "application/json", "{\"error\":\"invalid settings\"}");
    return;
  }
  handleGetSettings();
}

}  // namespace

AppSettings& settings() {
  return g_settings;
}

void begin() {
  Storage::loadSettings(g_settings);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/schedule", HTTP_GET, handleGetSchedule);
  server.on("/api/schedule", HTTP_PUT, handlePutSchedule);
  server.on("/api/schedule", HTTP_POST, handlePutSchedule);
  server.on("/api/logs", HTTP_GET, handleGetLogs);
  server.on("/api/settings", HTTP_GET, handleGetSettings);
  server.on("/api/settings", HTTP_PUT, handlePutSettings);
  server.on("/api/settings", HTTP_POST, handlePutSettings);
  server.on("/api/timezone", HTTP_GET, handleGetSettings);
  server.on("/api/timezone", HTTP_PUT, handlePutSettings);
  server.on("/api/timezone", HTTP_POST, handlePutSettings);

  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) {
      handleOptions();
      return;
    }
    sendCors();
    server.send(404, "application/json", "{\"error\":\"not found\"}");
  });

  server.begin();
}

void loop() {
  server.handleClient();
}

}  // namespace WebUi
