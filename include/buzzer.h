#pragma once

#include <stdint.h>

namespace Buzzer {

void begin();
void off();
/** Non-blocking alarm pattern (beep / pause). */
void updateAlarmPattern(uint32_t nowMs);

}  // namespace Buzzer
