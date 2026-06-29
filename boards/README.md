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
**HWCDC** (`ARDUINO_USB_MODE=1`). This board JSON instead sets `ARDUINO_USB_MODE=0`
(USB-OTG / TinyUSB CDC). It is **verified working**: `Serial` enumerates as a TinyUSB
port (VID:PID `303A:822B`) once the sketch runs — a *different* COM port than the
USB-Serial-JTAG bootloader port (`303A:1001`).

Why not HWCDC on the S3? Early testing showed HWCDC silent on the S3 — **but** we later
found these boards only run the app after a **physical RESET** (esptool's reset leaves
them in the bootloader), and the C3 confirms HWCDC works fine on 2.0.17 once booted. So
the S3's HWCDC "silence" was most likely the app simply not running, **not** a core bug.
`USB_MODE=0` is therefore a deliberate choice, not a hard requirement: it works, it
gives the genuine `303A:822B` identity, and — crucially — the upload workflow is the
**same in either mode** (see below), so HWCDC offers no advantage here. If you ever want
to switch the S3 to HWCDC (one stable port, generic `303A:1001` identity), it should
just work; re-verify with a physical reset.

The C3 has only USB-Serial-JTAG (no USB-OTG), so it uses `ARDUINO_USB_MODE=1` (HWCDC) —
verified working, `Serial` on `303A:1001`.

## Upload / run workflow (both boards)

Neither board has an auto-reset/download circuit, so **both** require:

1. **Download mode:** hold **BOOT**, tap **RESET**, release BOOT.
2. Flash.
3. **Press RESET** to run the app — esptool's own reset leaves the chip in the bootloader.

The S3 switches COM ports between download (`303A:1001`) and the running TinyUSB app
(`303A:822B`); the C3 stays on one port.

## Sources

Ported from the upstream PlatformIO board manifests and arduino-esp32 variants:
- `waveshare_esp32_s3_zero`: arduino-esp32 `variants/waveshare_esp32_s3_zero`
- `nologo_esp32c3_super_mini`: pioarduino `boards/nologo_esp32c3_super_mini.json`
  + arduino-esp32 `variants/nologo_esp32c3_super_mini`
