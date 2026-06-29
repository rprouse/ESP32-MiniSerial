# Custom PlatformIO board definitions

These are project-local board definitions so builds are **exact and reproducible
on any machine**, without relying on a "close enough" stock board or on whatever
core a given computer happens to have installed.

PlatformIO auto-discovers any `boards/*.json` here; select one with `board = <id>`
in `platformio.ini`. The matching `variant` (pin map) is vendored under
`../variants/<variant>/pins_arduino.h` and made visible via
`board_build.variants_dir = variants`, because the pinned core
(arduino-esp32 2.0.17 / `espressif32@6.12.0`) does not ship these variants.

| Board id | Chip | Notes |
|----------|------|-------|
| `waveshare_esp32_s3_zero` | ESP32-S3FH4R2 (4MB flash, 2MB QSPI PSRAM) | Native USB only, no auto-reset download circuit |
| `nologo_esp32c3_super_mini` | ESP32-C3 (4MB flash) | Native USB-Serial-JTAG only |

## Why the S3-Zero uses `ARDUINO_USB_MODE=0`

The real board (and the upstream Arduino/pioarduino definition) defaults to
**HWCDC** (`ARDUINO_USB_MODE=1`). But arduino-esp32 **2.0.17** — the core shipped
by `espressif32@6.12.0` — has a HWCDC/USB-Serial-JTAG bug where `Serial` produces
**no output** on the S3. So this board JSON sets `ARDUINO_USB_MODE=0`
(USB-OTG / TinyUSB CDC), which works on 2.0.17. Consequences:

- `Serial` enumerates as a **TinyUSB CDC** port (VID:PID `303A:822B`) once the
  sketch is running — a *different* COM port than the USB-Serial-JTAG bootloader port.
- **Uploading needs the BOOT button** (hold BOOT, tap RESET to enter download mode),
  because there is no auto-reset download circuit and esptool cannot drive the
  bootloader through the running TinyUSB port.

If you later move to arduino-esp32 3.x (e.g. the pioarduino platform), switch this
back to `ARDUINO_USB_MODE=1` to get HWCDC serial **and** automatic single-port uploads.

The C3 has only USB-Serial-JTAG (no USB-OTG), so it correctly uses
`ARDUINO_USB_MODE=1`.

## Sources

Ported from the upstream PlatformIO board manifests and arduino-esp32 variants:
- `waveshare_esp32_s3_zero`: arduino-esp32 `variants/waveshare_esp32_s3_zero`
- `nologo_esp32c3_super_mini`: pioarduino `boards/nologo_esp32c3_super_mini.json`
  + arduino-esp32 `variants/nologo_esp32c3_super_mini`
