#include <unity.h>
#include "alarm_logic.h"
#include <string.h>

void test_hhmm_to_minutes() {
  TEST_ASSERT_EQUAL_INT(0, pillpal_hhmm_to_minutes(0, 0));
  TEST_ASSERT_EQUAL_INT(8 * 60 + 30, pillpal_hhmm_to_minutes(8, 30));
  TEST_ASSERT_EQUAL_INT(-1, pillpal_hhmm_to_minutes(24, 0));
}

void test_dose_triggered_per_slot() {
  TEST_ASSERT_TRUE(pillpal_dose_triggered(8 * 60, 8 * 60, -1));
  TEST_ASSERT_FALSE(pillpal_dose_triggered(8 * 60, 8 * 60, 8 * 60));
  // Second slot at same minute still fires if its own lastFired differs.
  TEST_ASSERT_TRUE(pillpal_dose_triggered(8 * 60, 8 * 60, -1));
}

void test_miss_from_original_due() {
  const uint32_t due = 1'000'000;
  TEST_ASSERT_FALSE(pillpal_is_missed_unix(due + 29 * 60, due, 30));
  TEST_ASSERT_TRUE(pillpal_is_missed_unix(due + 30 * 60, due, 30));
  TEST_ASSERT_EQUAL_INT(0, pillpal_miss_remaining_unix(due + 30 * 60, due, 30));
}

void test_snooze_millis_deadline() {
  const uint32_t now = 1000;
  const uint32_t dl = pillpal_snooze_deadline_ms(now, 10);
  TEST_ASSERT_EQUAL_UINT32(now + 10UL * 60UL * 1000UL, dl);
  TEST_ASSERT_FALSE(pillpal_ms_reached(now + 100, dl));
  TEST_ASSERT_TRUE(pillpal_ms_reached(dl, dl));
  TEST_ASSERT_TRUE(pillpal_ms_reached(dl + 1, dl));
  // Wrap-safe: deadline near overflow
  const uint32_t near = 0xFFFFFFF0UL;
  const uint32_t dl2 = pillpal_snooze_deadline_ms(near, 0);
  TEST_ASSERT_TRUE(pillpal_ms_reached(near, dl2));
}

void test_can_snooze_cap() {
  TEST_ASSERT_TRUE(pillpal_can_snooze(0, 3));
  TEST_ASSERT_TRUE(pillpal_can_snooze(2, 3));
  TEST_ASSERT_FALSE(pillpal_can_snooze(3, 3));
}

void test_utf8_truncate_arabic() {
  // "دواء" in UTF-8 is 8 bytes + NUL; buffer of 6 should keep first complete char(s).
  const char* src = "\xD8\xAF\xD9\x88\xD8\xA7\xD8\xA1";  // دواء
  char buf[6];
  size_t n = pillpal_utf8_truncate(buf, sizeof(buf), src);
  TEST_ASSERT_TRUE(n <= 4);  // two Arabic letters max in 5 data bytes
  TEST_ASSERT_EQUAL_UINT8(0, buf[n]);
  // Must not end with a dangling lead/cont byte
  if (n > 0) {
    TEST_ASSERT_FALSE((buf[n - 1] & 0x80) && (buf[n - 1] & 0xC0) != 0x80);
  }
}

void test_tz_string_ok() {
  TEST_ASSERT_TRUE(pillpal_tz_string_ok("EET-2EEST,M4.5.5/0,M10.5.4/24"));
  TEST_ASSERT_FALSE(pillpal_tz_string_ok(""));
  TEST_ASSERT_FALSE(pillpal_tz_string_ok(NULL));
}

void test_fsm_overlap_queue() {
  PillpalFsm fsm;
  pillpal_fsm_init(&fsm);

  PillpalDoseIn doses[2] = {};
  doses[0] = {true, 8, 0, "A"};
  doses[1] = {true, 8, 0, "B"};

  const uint32_t nowUnix = 1'700'000'000UL;
  pillpal_fsm_scan_schedule(&fsm, doses, 2, 8 * 60, nowUnix);
  TEST_ASSERT_EQUAL_UINT(2, fsm.qCount);

  PillpalOutEvent out[8];
  int n = pillpal_fsm_update(&fsm, 0, nowUnix, 8 * 60, PILLPAL_BTN_NONE, 30, 10, 3, out, 8);
  TEST_ASSERT_EQUAL_INT(PILLPAL_FSM_RINGING, fsm.state);
  TEST_ASSERT_TRUE(n >= 1);
  TEST_ASSERT_EQUAL_STRING("A", pillpal_fsm_active(&fsm)->name);

  // Take first → second should start
  n = pillpal_fsm_update(&fsm, 100, nowUnix + 5, 8 * 60, PILLPAL_BTN_LONG, 30, 10, 3, out, 8);
  bool sawTaken = false, sawStarted = false;
  for (int i = 0; i < n; i++) {
    if (out[i].kind == PILLPAL_EV_TAKEN && strcmp(out[i].name, "A") == 0) {
      sawTaken = true;
    }
    if (out[i].kind == PILLPAL_EV_STARTED && strcmp(out[i].name, "B") == 0) {
      sawStarted = true;
    }
  }
  TEST_ASSERT_TRUE(sawTaken);
  TEST_ASSERT_TRUE(sawStarted);
  TEST_ASSERT_EQUAL_STRING("B", pillpal_fsm_active(&fsm)->name);
}

void test_fsm_snooze_then_taken_and_miss_window() {
  PillpalFsm fsm;
  pillpal_fsm_init(&fsm);
  TEST_ASSERT_TRUE(pillpal_fsm_enqueue(&fsm, 0, 9, 0, "Med", 1000));

  PillpalOutEvent out[8];
  int n = pillpal_fsm_update(&fsm, 0, 1000, 9 * 60, PILLPAL_BTN_NONE, 30, 10, 3, out, 8);
  TEST_ASSERT_EQUAL_INT(PILLPAL_FSM_RINGING, fsm.state);

  // Short → snooze; miss window still based on due=1000
  n = pillpal_fsm_update(&fsm, 1000, 1060, 9 * 60, PILLPAL_BTN_SHORT, 30, 10, 3, out, 8);
  TEST_ASSERT_EQUAL_INT(PILLPAL_FSM_SNOOZED, fsm.state);
  TEST_ASSERT_EQUAL_UINT8(1, fsm.queue[0].snoozeCount);

  // Long press during snooze → taken
  n = pillpal_fsm_update(&fsm, 2000, 1100, 9 * 60, PILLPAL_BTN_LONG, 30, 10, 3, out, 8);
  TEST_ASSERT_TRUE(n >= 1);
  TEST_ASSERT_EQUAL_INT(PILLPAL_EV_TAKEN, out[0].kind);
  TEST_ASSERT_EQUAL_INT(PILLPAL_FSM_IDLE, fsm.state);
}

void test_fsm_miss_while_snoozed_uses_original_due() {
  PillpalFsm fsm;
  pillpal_fsm_init(&fsm);
  const uint32_t due = 5000;
  TEST_ASSERT_TRUE(pillpal_fsm_enqueue(&fsm, 0, 10, 0, "X", due));

  PillpalOutEvent out[8];
  pillpal_fsm_update(&fsm, 0, due, 10 * 60, PILLPAL_BTN_NONE, 30, 10, 3, out, 8);
  pillpal_fsm_update(&fsm, 10, due + 10, 10 * 60, PILLPAL_BTN_SHORT, 30, 10, 3, out, 8);
  TEST_ASSERT_EQUAL_INT(PILLPAL_FSM_SNOOZED, fsm.state);

  // 30 minutes after original due → missed even if snooze deadline not reached
  int n = pillpal_fsm_update(&fsm, 20, due + 30 * 60, 10 * 60, PILLPAL_BTN_NONE, 30, 10, 3, out, 8);
  bool missed = false;
  for (int i = 0; i < n; i++) {
    if (out[i].kind == PILLPAL_EV_MISSED) {
      missed = true;
    }
  }
  TEST_ASSERT_TRUE(missed);
}

void test_fsm_queued_overlap_missed_without_ring() {
  PillpalFsm fsm;
  pillpal_fsm_init(&fsm);
  const uint32_t due = 8000;
  pillpal_fsm_enqueue(&fsm, 0, 11, 0, "First", due);
  pillpal_fsm_enqueue(&fsm, 1, 11, 0, "Second", due);

  PillpalOutEvent out[8];
  pillpal_fsm_update(&fsm, 0, due, 11 * 60, PILLPAL_BTN_NONE, 30, 10, 3, out, 8);
  TEST_ASSERT_EQUAL_STRING("First", pillpal_fsm_active(&fsm)->name);
  TEST_ASSERT_EQUAL_UINT(2, fsm.qCount);

  // Expire both via original due window while first still ringing
  int n = pillpal_fsm_update(&fsm, 50, due + 30 * 60, 11 * 60, PILLPAL_BTN_NONE, 30, 10, 3, out, 8);
  int missCount = 0;
  for (int i = 0; i < n; i++) {
    if (out[i].kind == PILLPAL_EV_MISSED) {
      missCount++;
    }
  }
  TEST_ASSERT_TRUE(missCount >= 2);
  TEST_ASSERT_EQUAL_UINT(0, fsm.qCount);
}

void test_fsm_max_snoozes() {
  PillpalFsm fsm;
  pillpal_fsm_init(&fsm);
  pillpal_fsm_enqueue(&fsm, 0, 12, 0, "Z", 9000);
  PillpalOutEvent out[8];
  uint32_t ms = 0;
  pillpal_fsm_update(&fsm, ms, 9000, 12 * 60, PILLPAL_BTN_NONE, 30, 10, 2, out, 8);
  for (int i = 0; i < 2; i++) {
    ms += 100;
    pillpal_fsm_update(&fsm, ms, 9000 + (uint32_t)i * 60, 12 * 60, PILLPAL_BTN_SHORT, 30, 10, 2, out, 8);
    // Resume from snooze via millis deadline
    ms = pillpal_snooze_deadline_ms(ms, 10);
    pillpal_fsm_update(&fsm, ms, 9000 + 600, 12 * 60, PILLPAL_BTN_NONE, 30, 10, 2, out, 8);
  }
  TEST_ASSERT_EQUAL_UINT8(2, fsm.queue[0].snoozeCount);
  // Further short press should not increase snooze count
  const uint8_t before = fsm.queue[0].snoozeCount;
  pillpal_fsm_update(&fsm, ms + 1, 9000 + 700, 12 * 60, PILLPAL_BTN_SHORT, 30, 10, 2, out, 8);
  TEST_ASSERT_EQUAL_UINT8(before, fsm.queue[0].snoozeCount);
}

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
  UNITY_BEGIN();
  RUN_TEST(test_hhmm_to_minutes);
  RUN_TEST(test_dose_triggered_per_slot);
  RUN_TEST(test_miss_from_original_due);
  RUN_TEST(test_snooze_millis_deadline);
  RUN_TEST(test_can_snooze_cap);
  RUN_TEST(test_utf8_truncate_arabic);
  RUN_TEST(test_tz_string_ok);
  RUN_TEST(test_fsm_overlap_queue);
  RUN_TEST(test_fsm_snooze_then_taken_and_miss_window);
  RUN_TEST(test_fsm_miss_while_snoozed_uses_original_due);
  RUN_TEST(test_fsm_queued_overlap_missed_without_ring);
  RUN_TEST(test_fsm_max_snoozes);
  return UNITY_END();
}
