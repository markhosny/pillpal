# Try PillPal in the Wokwi simulator (no hardware)

This guide is for a **Mac** and assumes you are new to embedded tools. You will build the firmware on your computer and run it in the free **Wokwi** ESP32 simulator.

**Supported path:** Visual Studio Code + PlatformIO + Wokwi extension.  
**Not supported:** pasting this project into the wokwi.com web editor as a single Arduino sketch (PillPal is a multi-file PlatformIO project). See [Web editor](#web-editor-wokwicom) below.

---

## What you will see

After the sim starts and about **1–2 minutes** pass:

1. The **LED ring** pulses amber and the **buzzer** beeps (dose alarm).
2. **Short click** the green button → snooze (quiet for ~10 minutes, then rings again).
3. **Long press** the green button (~1 second) → mark the dose as **taken**.
4. The small **OLED** shows the time and alarm state (Latin text only).
5. If port forwarding works (see below), open **http://localhost:8180/** for the English/Arabic web page and logs.

Two demo medicines (**Demo A**, **Demo B**) are created automatically for the simulator build.

---

## Step 1 — Install Visual Studio Code

1. Open [https://code.visualstudio.com/](https://code.visualstudio.com/) and download VS Code for Mac.
2. Open the downloaded file and drag **Visual Studio Code** into **Applications**.
3. Launch VS Code from Applications.

---

## Step 2 — Install the PlatformIO extension

1. In VS Code, open the **Extensions** view (square icon on the left, or `Cmd+Shift+X`).
2. Search for **PlatformIO IDE**.
3. Click **Install** on the extension by PlatformIO.
4. Wait until it finishes (it may install Python tools the first time).

---

## Step 3 — Install the Wokwi extension and free license

1. Still in Extensions, search for **Wokwi Simulator**.
2. Install the official **Wokwi** extension.
3. When VS Code asks you to activate a license, follow the prompts to create a free Wokwi account and paste the license key.
4. You need a working license before the simulator will run.

---

## Step 4 — Open the PillPal project

1. Get a copy of this PillPal folder on your Mac (clone or download).
2. In VS Code: **File → Open Folder…** and select the `pillpal` folder (the one that contains `platformio.ini`, `diagram.json`, and `wokwi.toml`).
3. Trust the folder if VS Code asks.

---

## Step 5 — Build the simulator firmware

1. Open the VS Code terminal (**Terminal → New Terminal**), or use the PlatformIO toolbar.
2. Run:

```bash
pio run -e wokwi
```

3. Wait until you see **SUCCESS**.  
   This creates:

- `.pio/build/wokwi/firmware.bin`
- `.pio/build/wokwi/firmware.elf`

Those paths are already listed in `wokwi.toml` — do not rename them unless you also edit `wokwi.toml`.

---

## Step 6 — Start the simulator

1. Open `diagram.json` from the project root (click it in the file tree).
2. The Wokwi circuit view should appear (ESP32, LED ring, buzzer, button, OLED).
3. Press the **Play** / start simulation button in the Wokwi panel.
4. Watch the **Serial Monitor** text: you should see Wi-Fi join `Wokwi-GUEST` and lines about demo doses.

If Play does nothing, check that your Wokwi license is activated and that `pio run -e wokwi` succeeded.

---

## Step 7 — Try the alarm and the web page

### Button

| Action | Meaning |
|--------|---------|
| Short press | Snooze 10 minutes |
| Long press (~1 s) | Mark taken |

### Web page (optional)

`wokwi.toml` forwards **http://localhost:8180/** to the device’s port 80.

- **Outbound** Wi-Fi (NTP, etc.) works with Wokwi’s free public gateway.
- **Opening the web UI from your browser** usually needs Wokwi’s **Private IoT Gateway** (paid Wokwi plan / gateway app). If localhost:8180 does not load, you can still use the Serial Monitor, OLED, LED ring, and button.

When the page loads: toggle **العربية**, check status, and open the log after you take or snooze a dose.

---

## Wiring in the simulator (matches the firmware)

| Part | ESP32 pin (see `include/config.h`) |
|------|-------------------------------------|
| LED ring DIN (8 pixels) | GPIO **5** |
| Buzzer signal | GPIO **18** |
| Push button (to GND, pull-up in software) | GPIO **4** |
| OLED SDA / SCL | GPIO **21** / **22** |

---

## Useful commands

```bash
pio run -e wokwi          # simulator firmware (OLED + guest Wi-Fi + demo doses)
pio run -e esp32dev       # real board, no OLED flag
pio run -e esp32dev_oled  # real board with OLED
pio test -e native        # logic unit tests on your Mac (no hardware)
```

Normal hardware environments are unchanged: only **`env:wokwi`** uses guest Wi-Fi and demo doses.

---

## Web editor (wokwi.com)

The free [wokwi.com](https://wokwi.com) browser editor is great for tiny single-`.ino` sketches. PillPal is a **PlatformIO** project with many `.cpp` files, libraries from `platformio.ini`, and a custom `wokwi` build flag.

**We recommend the VS Code + Wokwi extension route above.**  
There is no maintained one-click “Upload to wokwi.com” sketch for this repo. You can still open `diagram.json` on wokwi.com to *view* the circuit, but running the full firmware there is not supported.

---

## Troubleshooting

| Problem | What to try |
|---------|-------------|
| `pio: command not found` | Open a new terminal after installing PlatformIO, or use the PlatformIO IDE terminal. |
| Build fails | Run `pio run -e wokwi` again and read the first error line; ensure you opened the folder that contains `platformio.ini`. |
| Simulator won’t start | Activate the free Wokwi license; rebuild with `pio run -e wokwi`. |
| No Wi-Fi / no time | Confirm Serial shows `Wokwi-GUEST`. The sim sets a fallback clock if NTP is slow so demo doses still fire. |
| localhost:8180 blank | Needs Private IoT Gateway for inbound HTTP; alarm/LED/button still work without it. |
| No sound | Check Mac volume; Wokwi buzzer volume is set in `diagram.json`. |

---

## Medical reminder

PillPal is **not** a medical device. The simulator is for learning and testing only.
