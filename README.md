# ESP32 Mini Serial Tests

Testing USB serial monitoring for the **Waveshare ESP32-S3-Zero** (a.k.a. S3 Mini)
and the **Nologo ESP32-C3 SuperMini**. The sketch (`src/`) just prints `Ping` once a
second and can dump a memory report (`printMemoryReport()` in `memory_stats.cpp`);
the real work here was getting reliable USB-CDC serial on these native-USB boards.

## Boards

Both boards are defined **locally** in [`boards/`](boards/README.md) with pin maps
vendored under `variants/`, and the platform is **version-pinned**, so the project
builds identically on any machine — no reliance on a "close enough" stock board or
on whichever core a given computer happens to have. See
[`boards/README.md`](boards/README.md) for the full rationale.

| Env | Board id | Chip | Serial path |
|-----|----------|------|-------------|
| `esp32-s3-zero` | `waveshare_esp32_s3_zero` | ESP32-S3FH4R2 (4 MB flash, 2 MB QSPI PSRAM) | USB-OTG / TinyUSB CDC |
| `esp32-c3-supermini` | `nologo_esp32c3_super_mini` | ESP32-C3 (4 MB flash) | USB-Serial-JTAG (HWCDC) |

### Why the S3-Zero uses `ARDUINO_USB_MODE=0`

These boards have **native USB only** (no UART bridge). The S3-Zero's real default is
HWCDC, but the pinned core (arduino-esp32 **2.0.17**, via `espressif32@6.12.0`) has a
bug where HWCDC `Serial` is **completely silent** on the S3. So its board JSON uses
`ARDUINO_USB_MODE=0` (USB-OTG / TinyUSB CDC), which works. Consequences:

- `Serial` enumerates as a **TinyUSB CDC** port (VID:PID `303A:822B`, "ESP32-S3-Zero")
  *while the sketch runs* — a different COM port than the bootloader's USB-Serial-JTAG
  port (`303A:1001`).
- **Uploading requires the BOOT button** (there's no auto-reset download circuit).

The C3 has only USB-Serial-JTAG (no USB-OTG), so it correctly uses HWCDC
(`ARDUINO_USB_MODE=1`) and uploads automatically.

## Build / upload / monitor

In a PlatformIO terminal (VS Code: *PlatformIO: New Terminal*):

```sh
# Build (both envs)
pio run

# --- ESP32-S3-Zero ---
# 1. Enter download mode: hold BOOT, tap RESET, release BOOT
# 2. Flash:
pio run -e esp32-s3-zero -t upload
# 3. Tap RESET (without BOOT) to run the app, then monitor (auto-detects the
#    running TinyUSB port; add -p COMxx if you have several serial devices):
pio device monitor -e esp32-s3-zero

# --- ESP32-C3 SuperMini ---  (auto-upload, single port)
pio run -e esp32-c3-supermini -t upload
pio device monitor -e esp32-c3-supermini
```

> The S3 upload may print `Cannot configure port` at the very end — that's the USB
> re-enumerating on reset and is **cosmetic**; the flash itself verifies fine.

## Layout

```
boards/        # project-local PlatformIO board definitions (+ README)
variants/      # vendored pins_arduino.h for each board
src/           # main.cpp (Ping) + memory_stats.cpp (memory report)
platformio.ini # platform pinned to espressif32@6.12.0; both envs
```
