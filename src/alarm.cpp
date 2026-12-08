#include "alarm.h"
#include "alarm_logic.h"
#include "schedule.h"
#include "button.h"
#include "leds.h"
#include "buzzer.h"
#include "event_log.h"
#include "time_sync.h"
#include "config.h"
#include <cstring>

namespace Alarm {
namespace {

PillpalFsm g_fsm;

void silenceOutputs() {
  Buzzer::off();
  Leds::setIdleSoft();
}

void applyEvents(const PillpalOutEvent* ev, int n) {
  for (int i = 0; i < n; i++) {
    switch (ev[i].kind) {
      case PILLPAL_EV_TAKEN:
        EventLog::append(LogKind::Taken, ev[i].hour, ev[i].minute, ev[i].name);
        break;
      case PILLPAL_EV_MISSED:
        EventLog::append(LogKind::Missed, ev[i].hour, ev[i].minute, ev[i].name);
        break;
      case PILLPAL_EV_SNOOZED:
        EventLog::append(LogKind::Snoozed, ev[i].hour, ev[i].minute, ev[i].name);
        break;
      default:
        break;
    }
  }
}

}  // namespace

void begin() {
  pillpal_fsm_init(&g_fsm);
  silenceOutputs();
}

AlarmState state() {
  switch (g_fsm.state) {
    case PILLPAL_FSM_RINGING:
      return AlarmState::Ringing;
    case PILLPAL_FSM_SNOOZED:
      return AlarmState::Snoozed;
    default:
      return AlarmState::Idle;
  }
}

const char* stateName() {
  switch (g_fsm.state) {
    case PILLPAL_FSM_RINGING:
      return "ringing";
    case PILLPAL_FSM_SNOOZED:
      return "snoozed";
    default:
      return "idle";
  }
}

int activeDoseIndex() {
  const PillpalPending* p = pillpal_fsm_active(&g_fsm);
  return p ? p->slot : -1;
}

const char* activeName() {
  const PillpalPending* p = pillpal_fsm_active(&g_fsm);
  return p ? p->name : "";
}

uint8_t activeHour() {
  const PillpalPending* p = pillpal_fsm_active(&g_fsm);
  return p ? p->hour : 0;
}

uint8_t activeMinute() {
  const PillpalPending* p = pillpal_fsm_active(&g_fsm);
  return p ? p->minute : 0;
}

size_t pendingCount() {
  return g_fsm.qCount;
}

void update() {
  const uint32_t nowMs = millis();
  const uint32_t nowUnix = TimeSync::unixUtc();
  // Usable clock (NTP or restored RTC) — not only NTP-fresh.
  const int nowMin = TimeSync::hasUsableTime() ? TimeSync::nowMinutes() : -1;

  PillpalDoseIn doses[MAX_DOSES];
  memset(doses, 0, sizeof(doses));
  for (int i = 0; i < MAX_DOSES; i++) {
    const DoseSlot& s = Schedule::slotsConst()[i];
    doses[i].enabled = s.enabled;
    doses[i].hour = s.hour;
    doses[i].minute = s.minute;
    pillpal_utf8_truncate(doses[i].name, sizeof(doses[i].name), s.name);
  }

  // Always scan while we have a usable clock — including during ring/snooze —
  // so overlapping doses are queued instead of dropped.
  if (nowMin >= 0 && nowUnix > 0) {
    pillpal_fsm_scan_schedule(&g_fsm, doses, MAX_DOSES, nowMin, nowUnix);
  }

  PillpalBtn btn = PILLPAL_BTN_NONE;
  const Button::Event ev = Button::update();
  if (ev == Button::Event::ShortPress) {
    btn = PILLPAL_BTN_SHORT;
  } else if (ev == Button::Event::LongPress) {
    btn = PILLPAL_BTN_LONG;
  }

  PillpalOutEvent outs[8];
  const int n = pillpal_fsm_update(&g_fsm, nowMs, nowUnix, nowMin, btn, MISS_TIMEOUT_MINUTES,
                                   SNOOZE_MINUTES, (uint8_t)MAX_SNOOZES, outs, 8);
  applyEvents(outs, n);

  if (g_fsm.state == PILLPAL_FSM_RINGING) {
    Leds::updateAlarmPulse(nowMs);
    Buzzer::updateAlarmPattern(nowMs);
  } else {
    // Idle or snoozed: keep outputs quiet (idempotent).
    static AlarmState lastVisual = AlarmState::Idle;
    const AlarmState st = state();
    if (st != lastVisual) {
      silenceOutputs();
      lastVisual = st;
    }
  }
}

}  // namespace Alarm
