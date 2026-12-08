#include "time_sync.h"
#include "alarm_logic.h"
#include "config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <sys/time.h>
#include <cstring>

namespace TimeSync {
namespace {

bool started = false;
bool ntpSynced = false;
uint32_t lastCheckpointMs = 0;
uint32_t lastNtpAttemptMs = 0;
char currentTz[TZ_STRING_LEN] = DEFAULT_TZ_POSIX;
Preferences timePrefs;

void restoreCachedTime() {
  if (!timePrefs.begin("pillpal_t", true)) {
    return;
  }
  const uint32_t cached = timePrefs.getUInt("unix", 0);
  timePrefs.end();
  if (cached < 1600000000UL) {
    return;
  }
  timeval tv{};
  tv.tv_sec = (time_t)cached;
  tv.tv_usec = 0;
  settimeofday(&tv, nullptr);
  Serial.printf("[time] restored cached unix=%u\n", cached);
}

}  // namespace

void applyTimezone(const char* posixTz) {
  if (!pillpal_tz_string_ok(posixTz)) {
    posixTz = DEFAULT_TZ_POSIX;
  }
  strncpy(currentTz, posixTz, sizeof(currentTz) - 1);
  currentTz[sizeof(currentTz) - 1] = '\0';
  // Important: do NOT call configTime(0,0,...) here — that resets TZ to UTC0.
  setenv("TZ", currentTz, 1);
  tzset();
}

void begin(const AppSettings& settings) {
  const char* tz =
      pillpal_tz_string_ok(settings.tzPosix) ? settings.tzPosix : DEFAULT_TZ_POSIX;
  strncpy(currentTz, tz, sizeof(currentTz) - 1);
  currentTz[sizeof(currentTz) - 1] = '\0';

  restoreCachedTime();

  // configTzTime applies the POSIX TZ correctly (unlike configTime(0,0,...) after setenv).
  configTzTime(currentTz, NTP_SERVER_1, NTP_SERVER_2);
  started = true;
  lastNtpAttemptMs = millis();
}

bool isNtpSynced() {
  return ntpSynced;
}

bool isSynced() {
  return isNtpSynced();
}

bool hasUsableTime() {
  time_t now = time(nullptr);
  return now > 1600000000;
}

bool nowLocal(struct tm& out) {
  time_t now = time(nullptr);
  if (now < 1600000000) {
    return false;
  }
  localtime_r(&now, &out);
  return true;
}

int nowMinutes() {
  struct tm t {};
  if (!nowLocal(t)) {
    return -1;
  }
  return t.tm_hour * 60 + t.tm_min;
}

uint32_t unixUtc() {
  time_t now = time(nullptr);
  if (now < 0) {
    return 0;
  }
  return (uint32_t)now;
}

void checkpoint() {
  if (!hasUsableTime()) {
    return;
  }
  const uint32_t nowMs = millis();
  if (lastCheckpointMs != 0 && (nowMs - lastCheckpointMs) < 60000UL) {
    return;
  }
  lastCheckpointMs = nowMs;
  if (!timePrefs.begin("pillpal_t", false)) {
    return;
  }
  timePrefs.putUInt("unix", unixUtc());
  timePrefs.end();
}

void loop() {
  if (!started) {
    return;
  }

  if (!ntpSynced && hasUsableTime() && WiFi.status() == WL_CONNECTED) {
    if (millis() - lastNtpAttemptMs > 2000UL) {
      ntpSynced = true;
      checkpoint();
    }
  }

  if (!ntpSynced && WiFi.status() == WL_CONNECTED) {
    const uint32_t nowMs = millis();
    if (nowMs - lastNtpAttemptMs > 60000UL) {
      lastNtpAttemptMs = nowMs;
      configTzTime(currentTz, NTP_SERVER_1, NTP_SERVER_2);
      Serial.println(F("[time] retrying NTP via configTzTime"));
    }
  }

  checkpoint();
}

}  // namespace TimeSync
