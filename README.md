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

## Future: migrating to pioarduino (arduino-esp32 3.x)

This project is pinned to the **official** `espressif32@6.12.0` platform, which ships
**arduino-esp32 2.0.17**. The Arduino IDE and most current board support have moved to
**arduino-esp32 3.x**, provided for PlatformIO by the community
[**pioarduino**](https://github.com/pioarduino/platform-espressif32) fork. If I migrate
in the future, these are the notes-to-self so I don't relearn this the hard way.

### Why I might migrate
- Matches the core the Arduino IDE uses, and ships a **built-in `waveshare_esp32_s3_zero`
  board** (no need for the vendored variant in this repo).
- The S3 could then run **HWCDC** (`ARDUINO_USB_MODE=1`) on one stable port (`303A:1001`)
  instead of the TinyUSB port-switch.
- **It would NOT remove the BOOT-button step.** Neither board has an auto-reset/download
  circuit, so uploads still require BOOT-mode + a physical RESET to run. Migrating is
  about a newer core, not a smoother upload flow.

### The known gotcha (this is the important part)
Pointing the **official** PlatformIO at a pioarduino `platform = …` URL **breaks
PlatformIO's Python environment** (`penv`). pioarduino runs its own dependency install
into the shared `penv` and it collides with the official core's pinned packages — on this
machine it silently removed `click`, `requests`, and `tabulate`, after which `pio` itself
wouldn't start (`ModuleNotFoundError: No module named 'click'`, then
`Failed to install Python dependencies into penv (exit code: 2)`).

**This is a documented, widespread issue — not a fault of this machine.** It is reported
across the PlatformIO forum and many ESPHome issues.

If it happens, repair the `penv` with:
```sh
# run with PlatformIO's own Python: ~/.platformio/penv/Scripts/python.exe
python -m pip install "click>=8.0.4,<8.4" "requests==2.*" "tabulate==0.*"
```

### The right way to use pioarduino (avoids the breakage)
Per PlatformIO maintainer guidance, pioarduino is meant to run in its **own dedicated
environment**, not bolted onto the official PlatformIO install:
- Install the separate **"pioarduino" VS Code extension** instead of the standard
  PlatformIO IDE extension (ideally don't share the same `~/.platformio` used for
  official-platform projects).
- Ensure `git` is installed and on PATH (pioarduino needs it to fetch dependencies).
- Then pin a pioarduino release, e.g.
  `platform = https://github.com/pioarduino/platform-espressif32/releases/download/<tag>/platform-espressif32.zip`
  (latest stable at time of writing: `55.03.39` = arduino-esp32 v3.3.9 / ESP-IDF v5.5.4),
  and switch `board = waveshare_esp32_s3_zero` with `ARDUINO_USB_MODE=1`.
- Expect to update code for any Arduino 3.x / ESP-IDF 5.x API changes.

References:
[PlatformIO Community thread](https://community.platformio.org/t/failed-to-install-python-dependencies-into-penv/53323)
· [ESPHome #15074](https://github.com/esphome/esphome/issues/15074)
