/**
 * PillPal — pin map and compile-time configuration.
 *
 * Default wiring targets a common ESP32 DevKit V1 / DOIT board.
 * Change pins here if your board or breadboard layout differs.
 *
 * Pin rationale:
 *  - GPIO 4  : push button (INPUT_PULLUP; prefer non-strapping pins for the switch)
 *  - GPIO 5  : WS2812 data — NOTE: GPIO5 IS a strapping pin (SDIO/boot timing).
 *              It usually works as NeoPixel DIN after boot, but hold it stable
 *              during reset; move to GPIO 13/16/17/18/19/23 if boot is flaky.
 *  - GPIO 18 : active buzzer (simple digital drive)
 *  - GPIO 21/22 : I2C SDA/SCL for optional SSD1306 (ESP32 Arduino defaults)
 *
 * Power notes:
 *  - Power the WS2812 ring from 5 V (VIN/USB 5 V rail) with a shared GND.
 *  - Level shifting data (3.3 V → 5 V) is recommended for long wires; many
 *    rings tolerate 3.3 V data when VDD is 5 V on short jumper lengths.
 *  - Active buzzers draw current — prefer a transistor driver for loud units.
 */

#pragma once

#ifndef UNIT_TEST
#include <Arduino.h>
#endif

// ---------------------------------------------------------------------------
// Hardware pins
// ---------------------------------------------------------------------------
#ifndef PIN_BUTTON
#define PIN_BUTTON 4
#endif

#ifndef PIN_LED_RING
#define PIN_LED_RING 5
#endif

#ifndef PIN_BUZZER
#define PIN_BUZZER 18
#endif

#ifndef PIN_OLED_SDA
#define PIN_OLED_SDA 21
#endif

#ifndef PIN_OLED_SCL
#define PIN_OLED_SCL 22
#endif

// ---------------------------------------------------------------------------
// Peripherals
// ---------------------------------------------------------------------------
#ifndef LED_COUNT
#define LED_COUNT 8
#endif

/** Active-high buzzer: HIGH = sounding. Set to 0 for active-low modules. */
#ifndef BUZZER_ACTIVE_HIGH
#define BUZZER_ACTIVE_HIGH 1
#endif

/** Button wired to GND with internal pull-up (pressed = LOW). */
#ifndef BUTTON_ACTIVE_LOW
#define BUTTON_ACTIVE_LOW 1
#endif

// ---------------------------------------------------------------------------
// Behaviour
// ---------------------------------------------------------------------------
#ifndef MAX_DOSES
#define MAX_DOSES 8
#endif

#ifndef SNOOZE_MINUTES
#define SNOOZE_MINUTES 10
#endif

/**
 * Mark dose missed if never taken within this window from the *original*
 * due time (snoozes do not extend the window).
 */
#ifndef MISS_TIMEOUT_MINUTES
#define MISS_TIMEOUT_MINUTES 30
#endif

/** Cap repeated snoozes so a dose cannot be deferred forever. */
#ifndef MAX_SNOOZES
#define MAX_SNOOZES 3
#endif

/** Short press vs long press threshold (ms). */
#ifndef LONG_PRESS_MS
#define LONG_PRESS_MS 800
#endif

#ifndef LOG_CAPACITY
#define LOG_CAPACITY 64
#endif

/** Medicine name buffer (bytes, incl. NUL). Sized for short Arabic strings. */
#ifndef MEDICINE_NAME_LEN
#define MEDICINE_NAME_LEN 64
#endif

#ifndef TZ_STRING_LEN
#define TZ_STRING_LEN 64
#endif

/**
 * Default POSIX TZ for Africa/Cairo.
 * Egypt uses EET (UTC+2) with DST (EEST, UTC+3): last Friday of April →
 * last Thursday of October (rules used since the 2023 reinstatement).
 * Users can override via the web UI / API; value is stored in NVS.
 */
#ifndef DEFAULT_TZ_POSIX
#define DEFAULT_TZ_POSIX "EET-2EEST,M4.5.5/0,M10.5.4/24"
#endif

#ifndef DEFAULT_TZ_NAME
#define DEFAULT_TZ_NAME "Africa/Cairo"
#endif

#ifndef WIFI_AP_NAME
#define WIFI_AP_NAME "PillPal-Setup"
#endif

/** Captive-portal AP password (WPA2). Documented in README. */
#ifndef WIFI_AP_PASSWORD
#define WIFI_AP_PASSWORD "pillpal-setup"
#endif

#ifndef NTP_SERVER_1
#define NTP_SERVER_1 "pool.ntp.org"
#endif

#ifndef NTP_SERVER_2
#define NTP_SERVER_2 "time.google.com"
#endif

/** Max JSON body accepted by PUT/POST handlers (bytes). */
#ifndef MAX_HTTP_BODY
#define MAX_HTTP_BODY 4096
#endif

/** Compile-time OLED: build with -DPILLPAL_OLED=1 or env esp32dev_oled. */
#ifndef PILLPAL_OLED
#define PILLPAL_OLED 0
#endif

/**
 * Wokwi simulator build (env:wokwi): skip WiFiManager portal, join
 * Wokwi-GUEST, seed demo doses, OLED on. Keep 0 for real hardware.
 */
#ifndef PILLPAL_WOKWI
#define PILLPAL_WOKWI 0
#endif

/** Open Wi-Fi used only by the Wokwi simulator build. */
#ifndef WOKWI_WIFI_SSID
#define WOKWI_WIFI_SSID "Wokwi-GUEST"
#endif

#ifndef WOKWI_WIFI_CHANNEL
#define WOKWI_WIFI_CHANNEL 6
#endif

#define PILLPAL_VERSION "1.1.0-beta"
