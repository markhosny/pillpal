#pragma once

#include <stdint.h>

namespace Button {

enum class Event : uint8_t {
  None = 0,
  ShortPress = 1,
  LongPress = 2,
};

void begin();
/** Non-blocking poll; call every loop(). */
Event update();

}  // namespace Button
