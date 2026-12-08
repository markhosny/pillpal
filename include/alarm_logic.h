/**
 * Pure helpers + alarm FSM — no Arduino hardware deps.
 * Safe to unit-test under PlatformIO's `native` environment.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifndef MAX_DOSES
#define MAX_DOSES 8
#endif
#ifndef MEDICINE_NAME_LEN
#define MEDICINE_NAME_LEN 64
#endif
#ifndef MISS_TIMEOUT_MINUTES
#define MISS_TIMEOUT_MINUTES 30
#endif
#ifndef SNOOZE_MINUTES
#define SNOOZE_MINUTES 10
#endif
#ifndef MAX_SNOOZES
#define MAX_SNOOZES 3
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** Minutes since local midnight [0, 1439]. Returns -1 if invalid. */
int pillpal_hhmm_to_minutes(int hour, int minute);

/**
 * True if local clock is on doseMinutes and this slot has not yet fired
 * for that minute (lastFiredForSlot != doseMinutes).
 */
bool pillpal_dose_triggered(int nowMinutes, int doseMinutes, int lastFiredForSlot);

/**
 * Missed when elapsed since *original due* reaches timeout.
 * Prefer unix-based check so snoozes cannot extend the window.
 */
bool pillpal_is_missed_unix(uint32_t nowUnix, uint32_t dueUnix, int timeoutMinutes);

/** Remaining miss minutes (ceil); 0 → missed. */
int pillpal_miss_remaining_unix(uint32_t nowUnix, uint32_t dueUnix, int timeoutMinutes);

/** Legacy millis helper (elapsed since a start). */
int pillpal_miss_remaining_minutes(uint32_t elapsedMs, int timeoutMinutes);

/** Clock-minute snooze target (legacy); prefer millis deadline. */
int pillpal_snooze_minutes(int nowMinutes, int snoozeMinutes);

/** Millis-based snooze deadline (wrap-safe compare via pillpal_ms_reached). */
uint32_t pillpal_snooze_deadline_ms(uint32_t nowMs, int snoozeMinutes);

/** True if nowMs has reached deadlineMs (unsigned wrap-safe). */
bool pillpal_ms_reached(uint32_t nowMs, uint32_t deadlineMs);

/** True if another snooze is allowed. */
bool pillpal_can_snooze(uint8_t snoozeCount, uint8_t maxSnoozes);

/**
 * Copy src into dest (destLen includes NUL), truncating on a UTF-8 boundary.
 * Returns bytes written excluding NUL.
 */
size_t pillpal_utf8_truncate(char* dest, size_t destLen, const char* src);

/**
 * Documented contract: timezone must be applied via configTzTime(tz, ...)
 * or by calling setenv("TZ",...)/tzset() *after* configTime — never
 * configTime(0,0,...) after setenv, which resets to UTC0.
 * Returns true if posixTz looks non-empty (call-site validation helper).
 */
bool pillpal_tz_string_ok(const char* posixTz);

/* -------------------- Pure alarm FSM -------------------- */

typedef enum {
  PILLPAL_FSM_IDLE = 0,
  PILLPAL_FSM_RINGING = 1,
  PILLPAL_FSM_SNOOZED = 2
} PillpalFsmState;

typedef enum {
  PILLPAL_BTN_NONE = 0,
  PILLPAL_BTN_SHORT = 1,
  PILLPAL_BTN_LONG = 2
} PillpalBtn;

typedef enum {
  PILLPAL_EV_NONE = 0,
  PILLPAL_EV_TAKEN = 1,
  PILLPAL_EV_MISSED = 2,
  PILLPAL_EV_SNOOZED = 3,
  PILLPAL_EV_STARTED = 4
} PillpalOutEventKind;

typedef struct {
  PillpalOutEventKind kind;
  int8_t slot;
  uint8_t hour;
  uint8_t minute;
  char name[MEDICINE_NAME_LEN];
  uint32_t dueUnix;
} PillpalOutEvent;

typedef struct {
  bool used;
  int8_t slot;
  uint8_t hour;
  uint8_t minute;
  char name[MEDICINE_NAME_LEN];
  uint32_t dueUnix;        /* original due (UTC epoch seconds) */
  uint32_t snoozeUntilMs;  /* millis deadline while snoozed */
  uint8_t snoozeCount;
} PillpalPending;

typedef struct {
  bool enabled;
  uint8_t hour;
  uint8_t minute;
  char name[MEDICINE_NAME_LEN];
} PillpalDoseIn;

typedef struct {
  PillpalFsmState state;
  PillpalPending queue[MAX_DOSES];
  size_t qCount;
  int activeQi;                 /* index into queue of current item, or -1 */
  int lastFiredSlot[MAX_DOSES]; /* last local-minute each slot fired, or -1 */
  int lastSeenMinute;
} PillpalFsm;

void pillpal_fsm_init(PillpalFsm* fsm);

/**
 * Enqueue a due dose if not already queued for that slot+dueUnix.
 * Returns true if enqueued.
 */
bool pillpal_fsm_enqueue(PillpalFsm* fsm, int slot, uint8_t hour, uint8_t minute,
                         const char* name, uint32_t dueUnix);

/**
 * Scan schedule for newly due slots and enqueue them.
 * dueUnixForMinute should be an epoch near "today at dose HH:MM" (caller-provided).
 */
void pillpal_fsm_scan_schedule(PillpalFsm* fsm, const PillpalDoseIn* doses, size_t nDoses,
                               int nowMinutes, uint32_t nowUnix);

/**
 * Advance FSM. Emits up to maxOut events into out[] (taken/missed/snoozed/started).
 * Returns number of events written.
 */
int pillpal_fsm_update(PillpalFsm* fsm, uint32_t nowMs, uint32_t nowUnix, int nowMinutes,
                       PillpalBtn btn, int missTimeoutMin, int snoozeMin, uint8_t maxSnoozes,
                       PillpalOutEvent* out, int maxOut);

const PillpalPending* pillpal_fsm_active(const PillpalFsm* fsm);

#ifdef __cplusplus
}
#endif
