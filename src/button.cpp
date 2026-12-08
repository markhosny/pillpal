#include "button.h"
#include "config.h"

namespace Button {
namespace {

bool rawPressed() {
  const int v = digitalRead(PIN_BUTTON);
#if BUTTON_ACTIVE_LOW
  return v == LOW;
#else
  return v == HIGH;
#endif
}

bool lastRaw = false;
bool longFired = false;
uint32_t pressStart = 0;
const uint32_t DEBOUNCE_MS = 30;

}  // namespace

void begin() {
#if BUTTON_ACTIVE_LOW
  pinMode(PIN_BUTTON, INPUT_PULLUP);
#else
  pinMode(PIN_BUTTON, INPUT);
#endif
  lastRaw = rawPressed();
  longFired = false;
  pressStart = 0;
}

Event update() {
  static uint32_t lastChange = 0;
  static bool stable = false;

  const bool raw = rawPressed();
  const uint32_t now = millis();

  if (raw != lastRaw) {
    lastRaw = raw;
    lastChange = now;
    return Event::None;
  }

  if ((now - lastChange) < DEBOUNCE_MS) {
    return Event::None;
  }

  if (raw && !stable) {
    // Press started
    stable = true;
    longFired = false;
    pressStart = now;
    return Event::None;
  }

  if (raw && stable && !longFired) {
    if ((now - pressStart) >= (uint32_t)LONG_PRESS_MS) {
      longFired = true;
      return Event::LongPress;
    }
    return Event::None;
  }

  if (!raw && stable) {
    // Released
    stable = false;
    if (!longFired) {
      return Event::ShortPress;
    }
    return Event::None;
  }

  return Event::None;
}

}  // namespace Button
