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

### USB modes (and why the S3 uses `ARDUINO_USB_MODE=0`)

These boards have **native USB only** (no UART bridge). The S3-Zero is configured for
**USB-OTG / TinyUSB CDC** (`ARDUINO_USB_MODE=0`) — verified working: `Serial`
enumerates as a TinyUSB port (VID:PID `303A:822B`, "ESP32-S3-Zero") *while the sketch
runs*, which is a different COM port than the bootloader's USB-Serial-JTAG (`303A:1001`).

The S3's "real" default is HWCDC (`USB_MODE=1`). Early on HWCDC looked silent on the
S3, but we later found these boards only run the app after a **physical RESET** (esptool's
reset leaves them in the bootloader) — and the C3 confirms HWCDC works fine on this core
once booted. So HWCDC on the S3 is most likely *not* broken; `USB_MODE=0` is a deliberate
choice (it works and gives the genuine `303A:822B` identity) and the upload workflow is
identical either way — not a hard requirement. See [`boards/README.md`](boards/README.md).

The C3 has only USB-Serial-JTAG (no USB-OTG), so it uses HWCDC (`ARDUINO_USB_MODE=1`),
verified working with `Serial` on `303A:1001`.

## Build / upload / monitor

**Both boards use the same workflow** (neither has an auto-reset/download circuit):

1. **Enter download mode:** hold **BOOT**, tap **RESET**, release BOOT.
2. **Flash.**
3. **Press RESET** (without BOOT) to actually run the app — esptool's reset alone
   leaves the chip in the bootloader.
4. **Monitor** (auto-detects the running port; add `-p COMxx` if several serial
   devices are attached).

In a PlatformIO terminal (VS Code: *PlatformIO: New Terminal*):

```sh
pio run                                   # build both envs

# After putting the board in download mode (step 1 above):
pio run -e esp32-s3-zero      -t upload    # then press RESET, then:
pio device monitor -e esp32-s3-zero

pio run -e esp32-c3-supermini -t upload    # then press RESET, then:
pio device monitor -e esp32-c3-supermini
```

> The upload may print `Cannot configure port` at the very end — that's the USB
> re-enumerating on reset and is **cosmetic**; the flash itself verifies fine.
> Note the S3 **switches COM ports** between download mode (`303A:1001`) and the
> running TinyUSB app (`303A:822B`); the C3 stays on one port (`303A:1001`).

## Layout

```
boards/        # project-local PlatformIO board definitions (+ README)
variants/      # vendored pins_arduino.h for each board
src/           # main.cpp (Ping) + memory_stats.cpp (memory report)
platformio.ini # platform pinned to espressif32@6.12.0; both envs
```
