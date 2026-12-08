# Contributing to PillPal

Thanks for helping improve this open-source medicine reminder. PillPal is **not** a medical device — keep that disclaimer intact in docs and UI.

## Ways to help

- Report bugs and simulator quirks
- Improve docs (especially setup and Wokwi steps)
- Suggest hardware-tested pin maps or wiring photos
- Add tests for pure logic in `src/alarm_logic.cpp`

## Development setup

1. Install [PlatformIO](https://platformio.org/) (CLI or VS Code with PlatformIO).
2. Clone this repository and open the project root (the folder with `platformio.ini`).
3. Build and test:

```bash
pio run -e esp32dev
pio run -e esp32dev_oled
pio run -e wokwi
pio test -e native
```

4. For the simulator, follow [`docs/wokwi.md`](docs/wokwi.md).

## Pull requests

- Keep changes focused and described clearly.
- Do not commit `.pio/`, secrets, Wi-Fi passwords, or API keys.
- Prefer small commits with clear messages.
- Update `CHANGELOG.md` when you change user-visible behavior.
- Run the builds/tests above before opening a PR.

## Code style

- Prefer modular `.cpp` / `.h` files under `src/` and `include/`.
- Keep alarm timing logic in `alarm_logic` so native tests can cover it.
- Avoid introducing cloud accounts or removing the medical disclaimer.

## Conduct

Be respectful. This project is for learning and personal hobby use, not clinical advice.
