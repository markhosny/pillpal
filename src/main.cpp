/**
 * PillPal — ESP32 smart medicine reminder
 *
 * Boot flow:
 *  1) Init NVS storage, peripherals, schedule/log
 *  2) Wi-Fi: WiFiManager portal (hardware) or Wokwi-GUEST (simulator)
 *  3) NTP via configTzTime (default Africa/Cairo); restore last clock from flash
 *  4) Serve mobile web UI + REST API; run non-blocking alarm state machine
 */

#include <Arduino.h>
#include <WiFi.h>
#if !PILLPAL_WOKWI
#include <WiFiManager.h>
#endif
#include <sys/time.h>

#include "config.h"
#include "storage.h"
#include "schedule.h"
#include "event_log.h"
#include "time_sync.h"
#include "button.h"
#include "leds.h"
#include "buzzer.h"
#include "alarm.h"
#include "oled.h"
#include "web_server.h"
#include "alarm_logic.h"

namespace {

uint32_t lastWifiRetryMs = 0;

#if PILLPAL_WOKWI

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  // Channel 6 skips scanning and connects faster in Wokwi.
  Serial.printf("[wifi] joining %s (Wokwi simulator)\n", WOKWI_WIFI_SSID);
  WiFi.begin(WOKWI_WIFI_SSID, "", WOKWI_WIFI_CHANNEL);
  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < 15000UL) {
    delay(100);
    Serial.print('.');
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[wifi] connected %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println(F("[wifi] Wokwi-GUEST not connected yet — will keep trying"));
  }
}

void wifiBackground() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }
  const uint32_t now = millis();
  if (now - lastWifiRetryMs < 10000UL) {
    return;
  }
  lastWifiRetryMs = now;
  Serial.println(F("[wifi] retry Wokwi-GUEST"));
  WiFi.begin(WOKWI_WIFI_SSID, "", WOKWI_WIFI_CHANNEL);
}

/** Wait briefly for NTP; if still unset, plant a clock so demo doses can fire. */
void ensureSimulatorClock() {
  const uint32_t start = millis();
  while (!TimeSync::hasUsableTime() && (millis() - start) < 8000UL) {
    delay(200);
    TimeSync::loop();
  }
  if (!TimeSync::hasUsableTime()) {
    // Fixed modern UTC timestamp so localtime + TZ work offline in the sim.
    timeval tv{};
    tv.tv_sec = 1735689600;  // 2025-01-01 00:00:00 UTC
    tv.tv_usec = 0;
    settimeofday(&tv, nullptr);
    Serial.println(F("[time] Wokwi fallback clock set (NTP not ready)"));
  }
}

/** Two demo doses ~1 and ~2 minutes after boot so the alarm fires quickly. */
void seedDemoDoses() {
  ensureSimulatorClock();
  int nowMin = TimeSync::nowMinutes();
  if (nowMin < 0) {
    nowMin = 0;
  }
  const int m1 = (nowMin + 1) % (24 * 60);
  const int m2 = (nowMin + 2) % (24 * 60);

  DoseSlot demo[2];
  demo[0].enabled = true;
  demo[0].hour = (uint8_t)(m1 / 60);
  demo[0].minute = (uint8_t)(m1 % 60);
  pillpal_utf8_truncate(demo[0].name, sizeof(demo[0].name), "Demo A");

  demo[1].enabled = true;
  demo[1].hour = (uint8_t)(m2 / 60);
  demo[1].minute = (uint8_t)(m2 % 60);
  pillpal_utf8_truncate(demo[1].name, sizeof(demo[1].name), "Demo B");

  Schedule::setAll(demo, 2);
  Serial.printf("[wokwi] demo doses at %02d:%02d and %02d:%02d (local)\n",
                demo[0].hour, demo[0].minute, demo[1].hour, demo[1].minute);
}

#else  // !PILLPAL_WOKWI

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFiManager wm;
  wm.setConfigPortalTimeout(180);  // first-boot portal; then continue offline
  wm.setHostname("pillpal");
  wm.setConnectTimeout(20);

  // If credentials already exist, do not open a blocking portal on failure —
  // keep the schedule running offline and retry in the background.
  if (wm.getWiFiIsSaved()) {
    wm.setEnableConfigPortal(false);
  }

  // AP uses a default WPA2 password (see WIFI_AP_PASSWORD / README).
  const bool ok = wm.autoConnect(WIFI_AP_NAME, WIFI_AP_PASSWORD);
  if (!ok) {
    Serial.println(F("[wifi] portal failed/timeout — continuing offline"));
    Serial.println(F("[wifi] schedule still runs if a clock is available (cached RTC)"));
    WiFi.mode(WIFI_STA);
    return;
  }
  Serial.printf("[wifi] connected %s\n", WiFi.localIP().toString().c_str());
}

void wifiBackground() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }
  const uint32_t now = millis();
  if (now - lastWifiRetryMs < 30000UL) {
    return;
  }
  lastWifiRetryMs = now;
  Serial.println(F("[wifi] reconnect attempt"));
  WiFi.reconnect();
}

#endif

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("PillPal " PILLPAL_VERSION));
  Serial.println(F("Not a medical device — see README disclaimer."));
#if PILLPAL_WOKWI
  Serial.println(F("[boot] Wokwi simulator build"));
#endif

  Storage::begin();
  Schedule::begin();
  Schedule::load();
  EventLog::begin();
  EventLog::load();

  Button::begin();
  Leds::begin();
  Buzzer::begin();
  Alarm::begin();
  Oled::begin();

  // Settings (incl. TZ) load inside WebUi::begin via Storage — start time first
  // so offline mode still has TZ + cached clock before Wi-Fi finishes.
  WebUi::begin();
  TimeSync::begin(WebUi::settings());

  connectWifi();

#if PILLPAL_WOKWI
  seedDemoDoses();
#endif

  Leds::setIdleSoft();
  if (WiFi.status() == WL_CONNECTED) {
#if PILLPAL_WOKWI
    Serial.println(F("[boot] ready — try http://localhost:8180/ (needs IoT Gateway)"));
#else
    Serial.println(F("[boot] ready — open http://<device-ip>/"));
#endif
  } else {
    Serial.println(F("[boot] ready offline — time may show as not synced"));
  }
}

void loop() {
  wifiBackground();
  TimeSync::loop();
  WebUi::loop();
  Alarm::update();
  Oled::update();
  delay(1);
}
