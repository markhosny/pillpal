#pragma once

#include "types.h"

namespace Schedule {

void begin();
void load();
void save();

DoseSlot* slots();
const DoseSlot* slotsConst();

/** Replace entire schedule (up to MAX_DOSES). Clears unused slots. */
bool setAll(const DoseSlot* incoming, size_t count);

/** Find next enabled dose after nowMinutes. Returns false if none enabled. */
bool nextDose(int nowMinutes, int& outIndex, int& outMinutes);

int minutesOf(const DoseSlot& d);

}  // namespace Schedule
