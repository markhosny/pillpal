#pragma once

#include "config.h"
#include <stdint.h>
#include <stdbool.h>

enum class LogKind : uint8_t {
  Taken = 0,
  Missed = 1,
  Snoozed = 2,
};

enum class AlarmState : uint8_t {
  Idle = 0,
  Ringing = 1,
  Snoozed = 2,
};

struct DoseSlot {
  bool enabled = false;
  uint8_t hour = 8;     // 0-23
  uint8_t minute = 0;   // 0-59
  char name[MEDICINE_NAME_LEN] = {0};
};

struct LogEntry {
  bool used = false;
  LogKind kind = LogKind::Taken;
  uint32_t unixUtc = 0;
  uint8_t hour = 0;
  uint8_t minute = 0;
  char name[MEDICINE_NAME_LEN] = {0};
};

struct AppSettings {
  char tzPosix[TZ_STRING_LEN] = DEFAULT_TZ_POSIX;
  char tzName[48] = DEFAULT_TZ_NAME;
  char language[8] = "en";  // "en" or "ar"
};
