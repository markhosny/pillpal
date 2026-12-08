#pragma once

#include "types.h"

namespace Storage {

bool begin();
void loadSettings(AppSettings& out);
void saveSettings(const AppSettings& in);
void loadSchedule(DoseSlot* slots, size_t count);
void saveSchedule(const DoseSlot* slots, size_t count);
void loadLogs(LogEntry* entries, size_t capacity, size_t& count, size_t& nextIndex);
/** Full rewrite (used on load migration / rare repair). */
void saveLogs(const LogEntry* entries, size_t capacity, size_t count, size_t nextIndex);
/** Persist a single ring-buffer slot + meta (avoids rewriting the whole blob). */
void saveLogEntry(size_t index, const LogEntry& entry, size_t count, size_t nextIndex);

}  // namespace Storage
