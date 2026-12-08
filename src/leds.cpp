#include "leds.h"
#include "config.h"
#include <Adafruit_NeoPixel.h>

namespace Leds {
namespace {

Adafruit_NeoPixel ring(LED_COUNT, PIN_LED_RING, NEO_GRB + NEO_KHZ800);
uint32_t lastFrame = 0;

uint8_t breathe(uint32_t nowMs) {
  // Triangle wave 0..255 over ~1.2 s
  const uint32_t period = 1200;
  const uint32_t t = nowMs % period;
  if (t < period / 2) {
    return (uint8_t)((t * 255) / (period / 2));
  }
  return (uint8_t)(255 - ((t - period / 2) * 255) / (period / 2));
}

}  // namespace

void begin() {
  ring.begin();
  ring.setBrightness(64);
  ring.clear();
  ring.show();
}

void clear() {
  ring.clear();
  ring.show();
}

void setIdleSoft() {
  ring.clear();
  // Dim green corner LED as "alive" indicator
  ring.setPixelColor(0, ring.Color(0, 12, 0));
  ring.show();
}

void updateAlarmPulse(uint32_t nowMs) {
  if (nowMs - lastFrame < 30) {
    return;
  }
  lastFrame = nowMs;
  const uint8_t b = breathe(nowMs);
  const uint32_t c = ring.Color(b, b / 6, 0);  // warm amber pulse
  for (int i = 0; i < LED_COUNT; i++) {
    ring.setPixelColor(i, c);
  }
  ring.show();
}

}  // namespace Leds
