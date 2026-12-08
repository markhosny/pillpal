#pragma once

namespace Oled {

void begin();
/** Refresh display (rate-limited internally). No-op if PILLPAL_OLED=0. */
void update();

}  // namespace Oled
