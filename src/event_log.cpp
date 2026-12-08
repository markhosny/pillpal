#include "event_log.h"
#include "storage.h"
#include "time_sync.h"
#include "alarm_logic.h"
#include <cstring>
#include <time.h>

namespace EventLog {
namespace {
LogEntry g_logs[LOG_CAPACITY];
size_t g_count = 0;
size_t g_next = 0;
}

void begin() {
  for (auto& e : g_logs) {
    e = LogEntry{};
  }
  g_count = 0;
  g_next = 0;
}

void load() {
  Storage::loadLogs(g_logs, LOG_CAPACITY, g_count, g_next);
}

void save() {
  Storage::saveLogs(g_logs, LOG_CAPACITY, g_count, g_next);
}

void append(LogKind kind, uint8_t hour, uint8_t minute, const char* name) {
  const size_t idx = g_next;
  LogEntry& e = g_logs[idx];
  e.used = true;
  e.kind = kind;
  e.unixUtc = TimeSync::unixUtc();
  e.hour = hour;
  e.minute = minute;
  pillpal_utf8_truncate(e.name, sizeof(e.name), name ? name : "");

  g_next = (g_next + 1) % LOG_CAPACITY;
  if (g_count < LOG_CAPACITY) {
    g_count++;
  }
  // Only rewrite the touched slot + meta indices.
  Storage::saveLogEntry(idx, e, g_count, g_next);
}

size_t count() {
  return g_count;
}

void toJson(JsonArray arr) {
  if (g_count == 0) {
    return;
  }
  size_t idx = (g_next + LOG_CAPACITY - 1) % LOG_CAPACITY;
  for (size_t n = 0; n < g_count; n++) {
    const LogEntry& e = g_logs[idx];
    if (e.used) {
      JsonObject o = arr.add<JsonObject>();
      const char* kind = "taken";
      if (e.kind == LogKind::Missed) {
        kind = "missed";
      } else if (e.kind == LogKind::Snoozed) {
        kind = "snoozed";
      }
      o["kind"] = kind;
      o["unix"] = e.unixUtc;
      o["hour"] = e.hour;
      o["minute"] = e.minute;
      o["name"] = e.name;
      char sched[8];
      snprintf(sched, sizeof(sched), "%02u:%02u", e.hour, e.minute);
      o["scheduled"] = sched;

      // Actual event timestamp (local), not just scheduled HH:MM.
      char when[24] = "";
      if (e.unixUtc > 0) {
        time_t ts = (time_t)e.unixUtc;
        struct tm t {};
        localtime_r(&ts, &t);
        snprintf(when, sizeof(when), "%04d-%02d-%02d %02d:%02d",
                 t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min);
      }
      o["time"] = when;
      o["eventTime"] = when;
    }
    idx = (idx + LOG_CAPACITY - 1) % LOG_CAPACITY;
  }
}

const LogEntry* raw() {
  return g_logs;
}

}  // namespace EventLog
