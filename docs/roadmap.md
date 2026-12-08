# PillPal roadmap

## Done (v1.0 → v1.1 beta)

- Wi-Fi captive portal (WiFiManager) + offline schedule / cached clock
- NTP + configurable POSIX timezone (default Africa/Cairo via `configTzTime`)
- Up to 8 dose slots with names in NVS; overlapping dose queue
- LED ring pulse + buzzer alarm; snooze / taken / missed (from original due)
- Mobile web UI (EN/AR + RTL) embedded in firmware
- REST API + JSON log export
- Optional SSD1306 OLED (`esp32dev_oled` / `-DPILLPAL_OLED=1`)
- Native unit tests for pure alarm helpers / FSM
- Wokwi simulator env + beginner guide
- Brand artwork under `docs/images/`

## Next

- [ ] Validate on physical ESP32 hardware and publish photos
- [ ] Mesh / second reminder device pairing
- [ ] Optional quiet hours and per-dose snooze length
- [ ] BLE companion for setup without captive portal
- [ ] OTA firmware updates via ArduinoOTA / web upload
- [ ] Richer adherence charts on the web UI
- [ ] Battery / deep-sleep friendly variant

## Non-goals

- Clinical decision support, dosing advice, or drug interaction checks
- Cloud accounts or mandatory phone app
