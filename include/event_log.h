#pragma once

#include "types.h"
#include <ArduinoJson.h>

namespace EventLog {

void begin();
void load();
void save();
void append(LogKind kind, uint8_t hour, uint8_t minute, const char* name);
size_t count();
/** Newest-first into JSON array. */
void toJson(JsonArray arr);
const LogEntry* raw();

}  // namespace EventLog
