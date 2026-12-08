#pragma once

#include "types.h"
#include <time.h>

namespace TimeSync {

void begin(const AppSettings& settings);
/** Apply POSIX TZ without resetting the clock (setenv/tzset only). */
void applyTimezone(const char* posixTz);
/** True when NTP has set a modern wall clock. */
bool isNtpSynced();
/** True when we have a usable clock (NTP or restored from flash/RTC). */
bool hasUsableTime();
/** Alias kept for API status: NTP sync specifically. */
bool isSynced();
/** Local wall time after TZ applied. */
bool nowLocal(struct tm& out);
int nowMinutes();
uint32_t unixUtc();
/** Persist current unix time (call periodically when usable). */
void checkpoint();
/** Non-blocking: retry NTP if Wi-Fi is up and not yet NTP-synced. */
void loop();

}  // namespace TimeSync
