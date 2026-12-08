#pragma once

#include "types.h"

namespace Alarm {

void begin();
/** Non-blocking state machine; call every loop(). */
void update();

AlarmState state();
const char* stateName();
int activeDoseIndex();
const char* activeName();
uint8_t activeHour();
uint8_t activeMinute();
size_t pendingCount();

}  // namespace Alarm
