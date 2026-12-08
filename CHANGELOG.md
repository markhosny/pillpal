# Changelog

All notable changes to PillPal are documented here.

## [1.1.0-beta] — 2026-04-08

**Status:** compile- and simulator-ready beta. Not yet validated on physical hardware.

### Added
- Wokwi simulator support (`diagram.json`, `wokwi.toml`, `env:wokwi`, guest Wi-Fi, demo doses)
- Beginner simulator guide (`docs/wokwi.md`)
- Brand artwork and wiring graphics under `docs/images/`
- Optional CI workflow (`.github/workflows/build.yml`)
- `CONTRIBUTING.md`

### Fixed
- Timezone: use `configTzTime` so Africa/Cairo is not reset by `configTime(0,0,…)`
- Overlapping doses: pending queue; ring in turn; waiting doses can log as missed
- Snooze: long-press taken while snoozed; miss window from original due time; max snoozes; millis deadline
- Offline: no reboot on Wi-Fi failure; cached clock; background reconnect; setup AP password
- Web UI XSS hardening (`textContent`), Add-dose UX, Arabic status labels, log event timestamps
- UTF-8-safe medicine name truncation; OLED shows slot/time (Latin font)

## [1.0.0] — 2026-04-08

### Added
- Initial PlatformIO firmware (ESP32, WiFiManager, NTP, schedule, alarm FSM, REST API, EN/AR web UI)
- Optional SSD1306 OLED build
- Native unit tests for alarm helpers
- Docs: wiring, API, roadmap, MIT license, medical disclaimer
