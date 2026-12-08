![PillPal banner](docs/images/github-banner.png)

# PillPal

**Open-source ESP32 smart medicine reminder** — local Wi-Fi, LED ring + buzzer alarm, mobile web UI (English & Arabic), and a small REST API. No phone app required.

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-espressif32-orange.svg)](platformio.ini)
[![ESP32](https://img.shields.io/badge/MCU-ESP32-blue.svg)](include/config.h)
[![Build](https://img.shields.io/badge/build-pio%20run%20%7C%20pio%20test-brightgreen.svg)](.github/workflows/build.yml)

> **v1.1 beta** — Firmware builds cleanly and runs in the Wokwi simulator, but it has **not** been validated on physical hardware yet. Feedback and issues are welcome.

> **Medical disclaimer:** PillPal is **not** a medical device, is **not** certified for clinical use, and must **not** be relied on as the sole reminder for critical medication. Always follow your clinician’s instructions. The author accepts no liability for missed doses or health outcomes.

![PillPal device hero](docs/images/device-hero.png)

## Features

- First-boot **WiFiManager** captive portal (`PillPal-Setup` / password `pillpal-setup`)
- Continues the schedule **offline** using a cached clock; retries Wi-Fi/NTP in the background
- **NTP** via `configTzTime`; default timezone **Africa/Cairo** (`EET-2EEST,M4.5.5/0,M10.5.4/24`)
- Up to **8 dose times** with medicine names (NVS / Preferences; UTF-8, ~63 bytes)
- Overlapping doses are **queued** (ring in turn; timed-out waiting doses log as missed)
- At dose time: **WS2812 ring pulses** and **buzzer** until the button is used  
  - **Short press** → snooze 10 minutes (millis deadline; max 3 snoozes)  
  - **Long press** → mark taken (works while ringing **or** snoozed)  
  - **Missed** if not taken within **30 minutes of the original due time**
- Non-blocking **millis** state machine
- Bounded flash **log** on the web page + `GET /api/logs`
- Optional **SSD1306** OLED (compile flag) — Latin font only; shows slot `#` + time
- Embedded mobile web UI with **RTL Arabic** toggle
- **Wokwi** simulator build for testing without hardware — see [`docs/wokwi.md`](docs/wokwi.md)

## Parts list (approx. USD)

| Part | Qty | Approx. USD |
|------|-----|-------------|
| ESP32 DevKit (ESP-WROOM-32) | 1 | $4–8 |
| WS2812 / NeoPixel ring (8 LEDs) | 1 | $3–6 |
| Active buzzer (5 V or 3.3 V) | 1 | $1–2 |
| Momentary push button | 1 | $0.50 |
| Breadboard + jumper wires | 1 | $3–5 |
| USB cable (data-capable) | 1 | $2–4 |
| SSD1306 0.96" OLED I2C (**optional**) | 1 | $3–5 |
| **Total (without OLED)** | | **~$14–25** |
| **Total (with OLED)** | | **~$17–30** |

Prices vary by vendor and region.

## Pin table

Defined in [`include/config.h`](include/config.h):

| Function | ESP32 GPIO | Notes |
|----------|------------|--------|
| Push button | **4** | To GND; internal pull-up; pressed = LOW |
| WS2812 data (DIN) | **5** | **Strapping pin** — usually OK after boot; move if reset is flaky |
| Active buzzer | **18** | Active-high by default |
| OLED SDA (optional) | **21** | I2C |
| OLED SCL (optional) | **22** | I2C |
| OLED VCC | **3V3** | |
| LED ring VDD | **VIN / 5V** | Do not power a full ring from 3V3 |
| Common ground | **GND** | Required for every module |

## Wiring

![PillPal wiring diagram](docs/images/wiring.png)

Vector version: [`docs/images/wiring.svg`](docs/images/wiring.svg) (also [`docs/wiring.svg`](docs/wiring.svg)).

<details>
<summary>ASCII and Mermaid wiring (click to expand)</summary>

### ASCII

```
                    +----------------+
     5V (VIN) ------| VDD            |
     GPIO5    ------| DIN   WS2812x8 |
     GND      ------| GND            |
                    +----------------+

                    +----------------+
     GPIO18   ------| SIG   Buzzer   |
     GND      ------| GND            |
     (5V/3V3) ------| VCC            |
                    +----------------+

     GPIO4 ----+---- Push button ---- GND
               |
          (INPUT_PULLUP)

                    +----------------+
     3V3      ------| VCC            |
     GND      ------| GND   SSD1306  |  (optional)
     GPIO21   ------| SDA            |
     GPIO22   ------| SCL            |
                    +----------------+
```

### Mermaid

```mermaid
flowchart LR
  ESP32[ESP32 DevKit]
  LED[WS2812 ring x8]
  BUZ[Active buzzer]
  BTN[Push button]
  OLED[SSD1306 OLED optional]

  ESP32 -->|GPIO5 DIN| LED
  ESP32 -->|VIN 5V| LED
  ESP32 -->|GND| LED
  ESP32 -->|GPIO18| BUZ
  ESP32 -->|GPIO4| BTN
  BTN --> GND((GND))
  ESP32 -->|GPIO21 SDA| OLED
  ESP32 -->|GPIO22 SCL| OLED
  ESP32 -->|3V3| OLED
```

</details>

## Try it without hardware (Wokwi)

No ESP32 board yet? Run PillPal in the free **Wokwi** simulator from VS Code.

→ Beginner guide (Mac): **[`docs/wokwi.md`](docs/wokwi.md)**

```bash
pio run -e wokwi   # then start the Wokwi extension on diagram.json
```

## Setup & flash

### Requirements

- [PlatformIO](https://platformio.org/) Core or **VS Code with PlatformIO**
- USB drivers for your ESP32 board (not needed for the Wokwi simulator)

### Build

```bash
cd pillpal
pio run
```

OLED-enabled firmware:

```bash
pio run -e esp32dev_oled
```

Simulator firmware (OLED + `Wokwi-GUEST` Wi-Fi + demo doses):

```bash
pio run -e wokwi
```

Host unit tests (pure logic, no hardware):

```bash
pio test -e native
```

A GitHub Actions workflow is included at [`.github/workflows/build.yml`](.github/workflows/build.yml) (`pio run` + `pio test`) for when this repo is mirrored to GitHub.

### Upload

```bash
pio run -t upload
pio device monitor
```

### Wi-Fi setup

On first boot (no saved credentials) the device opens AP **`PillPal-Setup`** with password **`pillpal-setup`**. Join it, open the captive portal, and enter your home Wi-Fi.

If the portal times out or Wi-Fi later fails, the device **keeps running** the dose schedule using the last known clock (saved to flash). Status shows **time not synced** until NTP succeeds again.

## Usage

1. Open the web UI → **Add dose** (up to 8) → **Save schedule**.
2. Optionally switch **العربية** for Arabic RTL UI; set timezone if you are not in Africa/Cairo.
3. At dose time the ring pulses and the buzzer sounds:
   - **Short press** = snooze 10 min (max 3 snoozes)  
   - **Long press** = taken (also while snoozed)  
   - **Missed** = not taken within 30 minutes of the original due time
4. Review history on the page (event date/time + scheduled time) or export `GET /api/logs`.

## API

See **[`docs/api.md`](docs/api.md)** for full request/response examples.

```bash
curl http://<ip>/api/status
curl http://<ip>/api/logs
```

## Security note

PillPal is a **LAN appliance**: the HTTP API has **no authentication**, and responses send **`Access-Control-Allow-Origin: *`** for local tooling. Do not expose the device to the public internet.

## Project layout

```
include/config.h          Pin map & behaviour constants
include/web_assets.h      Embedded HTML/CSS/JS (PROGMEM)
include/alarm_logic.h     Pure FSM + helpers (native-tested)
src/main.cpp              Boot, WiFiManager / Wokwi-GUEST, loop
diagram.json              Wokwi circuit
wokwi.toml                Simulator firmware paths + localhost:8180 → :80
docs/images/              Banner, hero, wiring, poster, logo
docs/wokwi.md             Simulator beginner guide
test/test_alarm_logic/    Native Unity tests
CHANGELOG.md              Release notes
CONTRIBUTING.md           How to contribute
```

## Gallery

![PillPal poster](docs/images/poster.png)

## Roadmap

See [`docs/roadmap.md`](docs/roadmap.md). Changelog: [`CHANGELOG.md`](CHANGELOG.md).

## License

[MIT](LICENSE) — Copyright (c) 2026 Mark Hosny.

## Known limitations / hardware assumptions

- **v1.1 beta:** compile- and simulator-ready; **physical peripherals are not yet tested**.
- Many WS2812 rings need **5 V power**; 3.3 V data often works on short wires but a level shifter is safer.
- Loud active buzzers may need a transistor + diode; GPIO18 is driven directly in software.
- GPIO5 is a **strapping pin** — if boot is unreliable, move the LED data line.
- Built-in OLED font cannot render Arabic; the display shows slot number and time instead.
- Medicine names are truncated on UTF-8 boundaries (~63 bytes).

---

Made by: Mark Hosny
