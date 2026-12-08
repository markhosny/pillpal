#include "oled.h"
#include "config.h"

#if PILLPAL_OLED

#include "alarm.h"
#include "schedule.h"
#include "time_sync.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <cstring>

namespace Oled {
namespace {

Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool ok = false;
uint32_t lastDraw = 0;

/** Built-in GFX font is Latin-only — never print Arabic/UTF-8 names. */
bool nameIsLatin(const char* s) {
  if (!s) {
    return false;
  }
  for (const unsigned char* p = (const unsigned char*)s; *p; ++p) {
    if (*p >= 0x80) {
      return false;
    }
  }
  return s[0] != '\0';
}

}  // namespace

void begin() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  ok = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!ok) {
    return;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("PillPal"));
  display.display();
}

void update() {
  if (!ok) {
    return;
  }
  const uint32_t now = millis();
  if (now - lastDraw < 500) {
    return;
  }
  lastDraw = now;

  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println(F("PillPal"));

  struct tm t {};
  if (TimeSync::nowLocal(t)) {
    char buf[24];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
    display.setTextSize(2);
    display.setCursor(0, 14);
    display.println(buf);
    display.setTextSize(1);
    display.setCursor(90, 0);
    display.println(TimeSync::isNtpSynced() ? F("NTP") : F("RTC"));
  } else {
    display.setTextSize(1);
    display.setCursor(0, 16);
    display.println(F("Time not synced"));
  }

  display.setTextSize(1);
  display.setCursor(0, 40);
  display.print(F("Alarm: "));
  display.println(Alarm::stateName());

  display.setCursor(0, 52);
  if (Alarm::state() == AlarmState::Ringing || Alarm::state() == AlarmState::Snoozed) {
    // Prefer slot + time; OLED font cannot render Arabic names.
    char buf[32];
    const int idx = Alarm::activeDoseIndex();
    snprintf(buf, sizeof(buf), "#%d %02u:%02u", idx >= 0 ? idx + 1 : 0,
             Alarm::activeHour(), Alarm::activeMinute());
    display.print(buf);
    if (nameIsLatin(Alarm::activeName())) {
      display.print(' ');
      display.print(Alarm::activeName());
    }
  } else {
    int idx = -1;
    int mins = -1;
    const int nowMin = TimeSync::nowMinutes();
    if (nowMin >= 0 && Schedule::nextDose(nowMin, idx, mins)) {
      char buf[32];
      snprintf(buf, sizeof(buf), "Next #%d %02d:%02d", idx + 1, mins / 60, mins % 60);
      display.print(buf);
    } else if (!TimeSync::hasUsableTime()) {
      display.print(F("Waiting for clock"));
    } else {
      display.print(F("No doses set"));
    }
  }
  display.display();
}

}  // namespace Oled

#else

namespace Oled {
void begin() {}
void update() {}
}  // namespace Oled

#endif
