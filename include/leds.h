#pragma once

#include <stdint.h>

namespace Leds {

void begin();
void clear();
/** Non-blocking breathing pulse while alarm is active. */
void updateAlarmPulse(uint32_t nowMs);
void setIdleSoft();

}  // namespace Leds
