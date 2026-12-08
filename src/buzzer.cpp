#include "buzzer.h"
#include "config.h"

namespace Buzzer {
namespace {

void writeBuzzer(bool on) {
#if BUZZER_ACTIVE_HIGH
  digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
#else
  digitalWrite(PIN_BUZZER, on ? LOW : HIGH);
#endif
}

bool sounding = false;

}  // namespace

void begin() {
  pinMode(PIN_BUZZER, OUTPUT);
  off();
}

void off() {
  sounding = false;
  writeBuzzer(false);
}

void updateAlarmPattern(uint32_t nowMs) {
  // 400 ms on / 400 ms off square pattern
  const bool on = ((nowMs / 400) % 2) == 0;
  if (on != sounding) {
    sounding = on;
    writeBuzzer(on);
  }
}

}  // namespace Buzzer
