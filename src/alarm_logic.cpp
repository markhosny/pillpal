#include "alarm_logic.h"
#include <string.h>

int pillpal_hhmm_to_minutes(int hour, int minute) {
  if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
    return -1;
  }
  return hour * 60 + minute;
}

bool pillpal_dose_triggered(int nowMinutes, int doseMinutes, int lastFiredForSlot) {
  if (nowMinutes < 0 || doseMinutes < 0) {
    return false;
  }
  if (nowMinutes != doseMinutes) {
    return false;
  }
  return lastFiredForSlot != doseMinutes;
}

bool pillpal_is_missed_unix(uint32_t nowUnix, uint32_t dueUnix, int timeoutMinutes) {
  if (timeoutMinutes <= 0 || dueUnix == 0 || nowUnix == 0) {
    return timeoutMinutes <= 0;
  }
  if (nowUnix < dueUnix) {
    return false;
  }
  const uint32_t limit = (uint32_t)timeoutMinutes * 60UL;
  return (nowUnix - dueUnix) >= limit;
}

int pillpal_miss_remaining_unix(uint32_t nowUnix, uint32_t dueUnix, int timeoutMinutes) {
  if (pillpal_is_missed_unix(nowUnix, dueUnix, timeoutMinutes)) {
    return 0;
  }
  if (timeoutMinutes <= 0 || dueUnix == 0 || nowUnix == 0) {
    return 0;
  }
  const uint32_t limit = (uint32_t)timeoutMinutes * 60UL;
  const uint32_t elapsed = (nowUnix >= dueUnix) ? (nowUnix - dueUnix) : 0;
  const uint32_t left = limit - elapsed;
  return (int)((left + 59UL) / 60UL);
}

int pillpal_miss_remaining_minutes(uint32_t elapsedMs, int timeoutMinutes) {
  if (timeoutMinutes <= 0) {
    return 0;
  }
  const uint32_t limitMs = (uint32_t)timeoutMinutes * 60UL * 1000UL;
  if (elapsedMs >= limitMs) {
    return 0;
  }
  const uint32_t leftMs = limitMs - elapsedMs;
  return (int)((leftMs + 59999UL) / 60000UL);
}

int pillpal_snooze_minutes(int nowMinutes, int snoozeMinutes) {
  if (nowMinutes < 0) {
    nowMinutes = 0;
  }
  if (snoozeMinutes < 0) {
    snoozeMinutes = 0;
  }
  return (nowMinutes + snoozeMinutes) % (24 * 60);
}

uint32_t pillpal_snooze_deadline_ms(uint32_t nowMs, int snoozeMinutes) {
  if (snoozeMinutes < 0) {
    snoozeMinutes = 0;
  }
  return nowMs + (uint32_t)snoozeMinutes * 60UL * 1000UL;
}

bool pillpal_ms_reached(uint32_t nowMs, uint32_t deadlineMs) {
  return (int32_t)(nowMs - deadlineMs) >= 0;
}

bool pillpal_can_snooze(uint8_t snoozeCount, uint8_t maxSnoozes) {
  return snoozeCount < maxSnoozes;
}

size_t pillpal_utf8_truncate(char* dest, size_t destLen, const char* src) {
  if (!dest || destLen == 0) {
    return 0;
  }
  dest[0] = '\0';
  if (!src || destLen == 1) {
    return 0;
  }
  const size_t maxBytes = destLen - 1;
  size_t i = 0;
  while (src[i] && i < maxBytes) {
    unsigned char c = (unsigned char)src[i];
    size_t charLen = 1;
    if ((c & 0x80) == 0) {
      charLen = 1;
    } else if ((c & 0xE0) == 0xC0) {
      charLen = 2;
    } else if ((c & 0xF0) == 0xE0) {
      charLen = 3;
    } else if ((c & 0xF8) == 0xF0) {
      charLen = 4;
    } else {
      // Invalid lead — stop before it
      break;
    }
    if (i + charLen > maxBytes) {
      break;
    }
    // Ensure continuation bytes look sane; if not, stop
    for (size_t k = 1; k < charLen; k++) {
      if ((src[i + k] & 0xC0) != 0x80) {
        charLen = 0;
        break;
      }
    }
    if (charLen == 0) {
      break;
    }
    for (size_t k = 0; k < charLen; k++) {
      dest[i + k] = src[i + k];
    }
    i += charLen;
  }
  dest[i] = '\0';
  return i;
}

bool pillpal_tz_string_ok(const char* posixTz) {
  return posixTz != NULL && posixTz[0] != '\0';
}

void pillpal_fsm_init(PillpalFsm* fsm) {
  memset(fsm, 0, sizeof(*fsm));
  fsm->state = PILLPAL_FSM_IDLE;
  fsm->activeQi = -1;
  fsm->lastSeenMinute = -1;
  for (int i = 0; i < MAX_DOSES; i++) {
    fsm->lastFiredSlot[i] = -1;
  }
}

static int find_pending_slot(const PillpalFsm* fsm, int slot, uint32_t dueUnix) {
  for (size_t i = 0; i < fsm->qCount; i++) {
    if (fsm->queue[i].used && fsm->queue[i].slot == slot && fsm->queue[i].dueUnix == dueUnix) {
      return (int)i;
    }
  }
  return -1;
}

bool pillpal_fsm_enqueue(PillpalFsm* fsm, int slot, uint8_t hour, uint8_t minute,
                         const char* name, uint32_t dueUnix) {
  if (!fsm || slot < 0 || slot >= MAX_DOSES) {
    return false;
  }
  if (find_pending_slot(fsm, slot, dueUnix) >= 0) {
    return false;
  }
  if (fsm->qCount >= MAX_DOSES) {
    return false;
  }
  PillpalPending* p = &fsm->queue[fsm->qCount++];
  memset(p, 0, sizeof(*p));
  p->used = true;
  p->slot = (int8_t)slot;
  p->hour = hour;
  p->minute = minute;
  pillpal_utf8_truncate(p->name, sizeof(p->name), name ? name : "");
  p->dueUnix = dueUnix;
  p->snoozeUntilMs = 0;
  p->snoozeCount = 0;
  return true;
}

void pillpal_fsm_scan_schedule(PillpalFsm* fsm, const PillpalDoseIn* doses, size_t nDoses,
                               int nowMinutes, uint32_t nowUnix) {
  if (!fsm || !doses || nowMinutes < 0) {
    return;
  }
  if (nowMinutes != fsm->lastSeenMinute) {
    // Leaving a minute: clear per-slot fire locks for other minutes
    if (fsm->lastSeenMinute >= 0) {
      for (int i = 0; i < MAX_DOSES; i++) {
        if (fsm->lastFiredSlot[i] >= 0 && fsm->lastFiredSlot[i] != nowMinutes) {
          fsm->lastFiredSlot[i] = -1;
        }
      }
    }
    fsm->lastSeenMinute = nowMinutes;
  }

  const size_t n = nDoses < MAX_DOSES ? nDoses : MAX_DOSES;
  for (size_t i = 0; i < n; i++) {
    if (!doses[i].enabled) {
      continue;
    }
    const int doseMin = pillpal_hhmm_to_minutes(doses[i].hour, doses[i].minute);
    if (!pillpal_dose_triggered(nowMinutes, doseMin, fsm->lastFiredSlot[i])) {
      continue;
    }
    fsm->lastFiredSlot[i] = nowMinutes;
    // Approximate due unix as "now" truncated to the minute (good enough for miss window).
    const uint32_t dueUnix = (nowUnix > 0) ? (nowUnix - (nowUnix % 60UL)) : 1;
    pillpal_fsm_enqueue(fsm, (int)i, doses[i].hour, doses[i].minute, doses[i].name, dueUnix);
  }
}

static void emit(PillpalOutEvent* out, int* nOut, int maxOut, PillpalOutEventKind kind,
                 const PillpalPending* p) {
  if (!out || *nOut >= maxOut || !p) {
    return;
  }
  PillpalOutEvent* e = &out[(*nOut)++];
  memset(e, 0, sizeof(*e));
  e->kind = kind;
  e->slot = p->slot;
  e->hour = p->hour;
  e->minute = p->minute;
  pillpal_utf8_truncate(e->name, sizeof(e->name), p->name);
  e->dueUnix = p->dueUnix;
}

static void remove_at(PillpalFsm* fsm, size_t idx) {
  if (idx >= fsm->qCount) {
    return;
  }
  for (size_t i = idx + 1; i < fsm->qCount; i++) {
    fsm->queue[i - 1] = fsm->queue[i];
  }
  fsm->qCount--;
  if (fsm->activeQi == (int)idx) {
    fsm->activeQi = -1;
  } else if (fsm->activeQi > (int)idx) {
    fsm->activeQi--;
  }
}

static bool start_next(PillpalFsm* fsm, PillpalOutEvent* out, int* nOut, int maxOut) {
  if (fsm->qCount == 0) {
    fsm->state = PILLPAL_FSM_IDLE;
    fsm->activeQi = -1;
    return false;
  }
  fsm->activeQi = 0;
  fsm->state = PILLPAL_FSM_RINGING;
  fsm->queue[0].snoozeUntilMs = 0;
  emit(out, nOut, maxOut, PILLPAL_EV_STARTED, &fsm->queue[0]);
  return true;
}

static void finish_active(PillpalFsm* fsm, PillpalOutEventKind kind, PillpalOutEvent* out,
                          int* nOut, int maxOut) {
  if (fsm->activeQi < 0 || (size_t)fsm->activeQi >= fsm->qCount) {
    fsm->state = PILLPAL_FSM_IDLE;
    fsm->activeQi = -1;
    start_next(fsm, out, nOut, maxOut);
    return;
  }
  emit(out, nOut, maxOut, kind, &fsm->queue[fsm->activeQi]);
  remove_at(fsm, (size_t)fsm->activeQi);
  fsm->state = PILLPAL_FSM_IDLE;
  fsm->activeQi = -1;
  start_next(fsm, out, nOut, maxOut);
}

int pillpal_fsm_update(PillpalFsm* fsm, uint32_t nowMs, uint32_t nowUnix, int nowMinutes,
                       PillpalBtn btn, int missTimeoutMin, int snoozeMin, uint8_t maxSnoozes,
                       PillpalOutEvent* out, int maxOut) {
  (void)nowMinutes;
  int nOut = 0;
  if (!fsm) {
    return 0;
  }

  // Expire any queued (including active) items past the original-due miss window.
  size_t i = 0;
  while (i < fsm->qCount) {
    PillpalPending* p = &fsm->queue[i];
    if (p->used && pillpal_is_missed_unix(nowUnix, p->dueUnix, missTimeoutMin)) {
      const bool wasActive = (fsm->activeQi == (int)i);
      emit(out, &nOut, maxOut, PILLPAL_EV_MISSED, p);
      remove_at(fsm, i);
      if (wasActive) {
        fsm->state = PILLPAL_FSM_IDLE;
        fsm->activeQi = -1;
        start_next(fsm, out, &nOut, maxOut);
      }
      continue;
    }
    i++;
  }

  if (fsm->state == PILLPAL_FSM_IDLE) {
    start_next(fsm, out, &nOut, maxOut);
  }

  if (fsm->activeQi < 0 || (size_t)fsm->activeQi >= fsm->qCount) {
    return nOut;
  }
  PillpalPending* active = &fsm->queue[fsm->activeQi];

  if (fsm->state == PILLPAL_FSM_RINGING) {
    if (btn == PILLPAL_BTN_LONG) {
      finish_active(fsm, PILLPAL_EV_TAKEN, out, &nOut, maxOut);
      return nOut;
    }
    if (btn == PILLPAL_BTN_SHORT) {
      if (pillpal_can_snooze(active->snoozeCount, maxSnoozes) &&
          !pillpal_is_missed_unix(nowUnix, active->dueUnix, missTimeoutMin)) {
        active->snoozeCount++;
        active->snoozeUntilMs = pillpal_snooze_deadline_ms(nowMs, snoozeMin);
        fsm->state = PILLPAL_FSM_SNOOZED;
        emit(out, &nOut, maxOut, PILLPAL_EV_SNOOZED, active);
      }
      // else: snooze denied — keep ringing until taken/missed
      return nOut;
    }
    return nOut;
  }

  if (fsm->state == PILLPAL_FSM_SNOOZED) {
    if (btn == PILLPAL_BTN_LONG) {
      finish_active(fsm, PILLPAL_EV_TAKEN, out, &nOut, maxOut);
      return nOut;
    }
    if (btn == PILLPAL_BTN_SHORT) {
      // Re-snooze if allowed; otherwise ignore (stay snoozed until deadline).
      if (pillpal_can_snooze(active->snoozeCount, maxSnoozes) &&
          !pillpal_is_missed_unix(nowUnix, active->dueUnix, missTimeoutMin)) {
        active->snoozeCount++;
        active->snoozeUntilMs = pillpal_snooze_deadline_ms(nowMs, snoozeMin);
        emit(out, &nOut, maxOut, PILLPAL_EV_SNOOZED, active);
      }
      return nOut;
    }
    if (pillpal_ms_reached(nowMs, active->snoozeUntilMs)) {
      // Resume ringing — do NOT reset dueUnix / miss window.
      active->snoozeUntilMs = 0;
      fsm->state = PILLPAL_FSM_RINGING;
      emit(out, &nOut, maxOut, PILLPAL_EV_STARTED, active);
    }
  }

  return nOut;
}

const PillpalPending* pillpal_fsm_active(const PillpalFsm* fsm) {
  if (!fsm || fsm->activeQi < 0 || (size_t)fsm->activeQi >= fsm->qCount) {
    return NULL;
  }
  return &fsm->queue[fsm->activeQi];
}
