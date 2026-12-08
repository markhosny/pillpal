#include "storage.h"
#include "alarm_logic.h"
#include <Preferences.h>
#include <cstring>

namespace Storage {
namespace {

Preferences prefs;

void readString(Preferences& p, const char* key, char* dest, size_t destLen, const char* fallback) {
  String v = p.getString(key, fallback);
  strncpy(dest, v.c_str(), destLen - 1);
  dest[destLen - 1] = '\0';
}

}  // namespace

bool begin() {
  // NVS namespace "pillpal"
  return prefs.begin("pillpal", false);
}

void loadSettings(AppSettings& out) {
  AppSettings defaults;
  readString(prefs, "tz", out.tzPosix, sizeof(out.tzPosix), defaults.tzPosix);
  readString(prefs, "tzName", out.tzName, sizeof(out.tzName), defaults.tzName);
  readString(prefs, "lang", out.language, sizeof(out.language), defaults.language);
}

void saveSettings(const AppSettings& in) {
  prefs.putString("tz", in.tzPosix);
  prefs.putString("tzName", in.tzName);
  prefs.putString("lang", in.language);
}

void loadSchedule(DoseSlot* slots, size_t count) {
  for (size_t i = 0; i < count; i++) {
    char key[16];
    snprintf(key, sizeof(key), "d%u_en", (unsigned)i);
    slots[i].enabled = prefs.getBool(key, false);
    snprintf(key, sizeof(key), "d%u_h", (unsigned)i);
    slots[i].hour = (uint8_t)prefs.getUChar(key, 8);
    snprintf(key, sizeof(key), "d%u_m", (unsigned)i);
    slots[i].minute = (uint8_t)prefs.getUChar(key, 0);
    snprintf(key, sizeof(key), "d%u_n", (unsigned)i);
    String name = prefs.getString(key, "");
    pillpal_utf8_truncate(slots[i].name, sizeof(slots[i].name), name.c_str());
  }
}

void saveSchedule(const DoseSlot* slots, size_t count) {
  for (size_t i = 0; i < count; i++) {
    char key[16];
    snprintf(key, sizeof(key), "d%u_en", (unsigned)i);
    prefs.putBool(key, slots[i].enabled);
    snprintf(key, sizeof(key), "d%u_h", (unsigned)i);
    prefs.putUChar(key, slots[i].hour);
    snprintf(key, sizeof(key), "d%u_m", (unsigned)i);
    prefs.putUChar(key, slots[i].minute);
    snprintf(key, sizeof(key), "d%u_n", (unsigned)i);
    prefs.putString(key, slots[i].name);
  }
}

void loadLogs(LogEntry* entries, size_t capacity, size_t& count, size_t& nextIndex) {
  count = prefs.getUInt("log_count", 0);
  nextIndex = prefs.getUInt("log_next", 0);
  if (count > capacity) {
    count = capacity;
  }
  if (nextIndex >= capacity) {
    nextIndex = 0;
  }
  for (size_t i = 0; i < capacity; i++) {
    char key[16];
    snprintf(key, sizeof(key), "l%u_u", (unsigned)i);
    entries[i].used = prefs.getBool(key, false);
    if (!entries[i].used) {
      continue;
    }
    snprintf(key, sizeof(key), "l%u_k", (unsigned)i);
    entries[i].kind = static_cast<LogKind>(prefs.getUChar(key, 0));
    snprintf(key, sizeof(key), "l%u_t", (unsigned)i);
    entries[i].unixUtc = prefs.getUInt(key, 0);
    snprintf(key, sizeof(key), "l%u_h", (unsigned)i);
    entries[i].hour = prefs.getUChar(key, 0);
    snprintf(key, sizeof(key), "l%u_m", (unsigned)i);
    entries[i].minute = prefs.getUChar(key, 0);
    snprintf(key, sizeof(key), "l%u_n", (unsigned)i);
    String name = prefs.getString(key, "");
    strncpy(entries[i].name, name.c_str(), MEDICINE_NAME_LEN - 1);
    entries[i].name[MEDICINE_NAME_LEN - 1] = '\0';
  }
}

void saveLogs(const LogEntry* entries, size_t capacity, size_t count, size_t nextIndex) {
  prefs.putUInt("log_count", (uint32_t)count);
  prefs.putUInt("log_next", (uint32_t)nextIndex);
  for (size_t i = 0; i < capacity; i++) {
    char key[16];
    snprintf(key, sizeof(key), "l%u_u", (unsigned)i);
    prefs.putBool(key, entries[i].used);
    if (!entries[i].used) {
      continue;
    }
    snprintf(key, sizeof(key), "l%u_k", (unsigned)i);
    prefs.putUChar(key, static_cast<uint8_t>(entries[i].kind));
    snprintf(key, sizeof(key), "l%u_t", (unsigned)i);
    prefs.putUInt(key, entries[i].unixUtc);
    snprintf(key, sizeof(key), "l%u_h", (unsigned)i);
    prefs.putUChar(key, entries[i].hour);
    snprintf(key, sizeof(key), "l%u_m", (unsigned)i);
    prefs.putUChar(key, entries[i].minute);
    snprintf(key, sizeof(key), "l%u_n", (unsigned)i);
    prefs.putString(key, entries[i].name);
  }
}

void saveLogEntry(size_t index, const LogEntry& entry, size_t count, size_t nextIndex) {
  prefs.putUInt("log_count", (uint32_t)count);
  prefs.putUInt("log_next", (uint32_t)nextIndex);
  char key[16];
  snprintf(key, sizeof(key), "l%u_u", (unsigned)index);
  prefs.putBool(key, entry.used);
  if (!entry.used) {
    return;
  }
  snprintf(key, sizeof(key), "l%u_k", (unsigned)index);
  prefs.putUChar(key, static_cast<uint8_t>(entry.kind));
  snprintf(key, sizeof(key), "l%u_t", (unsigned)index);
  prefs.putUInt(key, entry.unixUtc);
  snprintf(key, sizeof(key), "l%u_h", (unsigned)index);
  prefs.putUChar(key, entry.hour);
  snprintf(key, sizeof(key), "l%u_m", (unsigned)index);
  prefs.putUChar(key, entry.minute);
  snprintf(key, sizeof(key), "l%u_n", (unsigned)index);
  prefs.putString(key, entry.name);
}

}  // namespace Storage
