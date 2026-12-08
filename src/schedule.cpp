#include "schedule.h"
#include "storage.h"
#include "alarm_logic.h"
#include <cstring>

namespace Schedule {
namespace {
DoseSlot g_slots[MAX_DOSES];
}

void begin() {
  for (auto& s : g_slots) {
    s = DoseSlot{};
  }
}

void load() {
  Storage::loadSchedule(g_slots, MAX_DOSES);
}

void save() {
  Storage::saveSchedule(g_slots, MAX_DOSES);
}

DoseSlot* slots() {
  return g_slots;
}

const DoseSlot* slotsConst() {
  return g_slots;
}

bool setAll(const DoseSlot* incoming, size_t count) {
  if (count > MAX_DOSES) {
    return false;
  }
  for (size_t i = 0; i < MAX_DOSES; i++) {
    if (i < count) {
      g_slots[i].enabled = incoming[i].enabled;
      g_slots[i].hour = incoming[i].hour > 23 ? 23 : incoming[i].hour;
      g_slots[i].minute = incoming[i].minute > 59 ? 59 : incoming[i].minute;
      pillpal_utf8_truncate(g_slots[i].name, sizeof(g_slots[i].name), incoming[i].name);
    } else {
      g_slots[i] = DoseSlot{};
    }
  }
  save();
  return true;
}

int minutesOf(const DoseSlot& d) {
  return pillpal_hhmm_to_minutes(d.hour, d.minute);
}

bool nextDose(int nowMinutes, int& outIndex, int& outMinutes) {
  int bestDelta = 24 * 60 + 1;
  int bestIdx = -1;
  for (int i = 0; i < MAX_DOSES; i++) {
    if (!g_slots[i].enabled) {
      continue;
    }
    const int m = minutesOf(g_slots[i]);
    if (m < 0) {
      continue;
    }
    int delta = m - nowMinutes;
    if (delta <= 0) {
      delta += 24 * 60;
    }
    if (delta < bestDelta) {
      bestDelta = delta;
      bestIdx = i;
    }
  }
  if (bestIdx < 0) {
    return false;
  }
  outIndex = bestIdx;
  outMinutes = minutesOf(g_slots[bestIdx]);
  return true;
}

}  // namespace Schedule
