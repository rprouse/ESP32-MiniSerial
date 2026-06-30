# ESP32 Mini Serial Tests

Testing USB serial monitoring for the **Waveshare ESP32-S3-Zero** (a.k.a. S3 Mini)
and the **Nologo ESP32-C3 SuperMini**. The sketch (`src/`) just prints `Ping` once a
second and can dump a memory report (`printMemoryReport()` in `memory_stats.cpp`);
the real work here was getting reliable USB-CDC serial on these native-USB boards.

This project has been **migrated to the community
[pioarduino](https://github.com/pioarduino/platform-espressif32) platform**
(arduino-esp32 **3.x**) — see [Platform: pioarduino](#platform-pioarduino) below.

## Boards

Both boards use **pioarduino's built-in board definitions** — pioarduino ships
`waveshare_esp32_s3_zero` and `nologo_esp32c3_super_mini`, so this repo no longer
vendors board JSONs or pin maps. (Under the old official `espressif32@6.12.0` platform
these boards didn't exist, so they were defined locally in `boards/` + `variants/`;
that's now removed.)

| Env | Board id | Chip | Serial path |
|-----|----------|------|-------------|
| `esp32-s3-zero` | `waveshare_esp32_s3_zero` | ESP32-S3FH4R2 (4 MB flash, 2 MB QSPI PSRAM) | HWCDC (USB-Serial-JTAG) |
| `esp32-c3-supermini` | `nologo_esp32c3_super_mini` | ESP32-C3 (4 MB flash) | HWCDC (USB-Serial-JTAG) |

### USB modes

Both boards have **native USB only** (no UART bridge) and now use **HWCDC**
(`ARDUINO_USB_MODE=1`), the pioarduino built-in default for each.

- **S3-Zero:** HWCDC keeps `Serial` on **one stable port** (`303A:1001`) for both
  flashing and running — no more switching to a separate TinyUSB port (`303A:822B`) the
  way the old `USB_MODE=0` (TinyUSB CDC) setup did. Getting HWCDC working on the S3 was
  the main reason to migrate. **Gotcha:** pioarduino's built-in `waveshare_esp32_s3_zero`
  sets `USB_MODE=1` but **not** `ARDUINO_USB_CDC_ON_BOOT` (the C3 board does set it), so
  without it the core routes `Serial` to UART0 and the USB monitor stays blank (the LED
  still blinks) — so this env adds `build_flags = -DARDUINO_USB_CDC_ON_BOOT=1`. To go
  back to TinyUSB CDC instead, use `-DARDUINO_USB_MODE=0 -DARDUINO_USB_CDC_ON_BOOT=1`.
- **C3 SuperMini:** has only USB-Serial-JTAG (no USB-OTG), so HWCDC is the only option;
  `Serial` on `303A:1001`. (Unchanged by the migration.)

## Build / upload / monitor

**Both boards use the same workflow** (neither has an auto-reset/download circuit):

1. **Enter download mode:** hold **BOOT**, tap **RESET**, release BOOT.
2. **Flash.**
3. **Press RESET** (without BOOT) to actually run the app — esptool's reset alone
   leaves the chip in the bootloader.
4. **Monitor** (auto-detects the running port; add `-p COMxx` if several serial
   devices are attached).

In a pioarduino terminal (VS Code: *pioarduino: New Terminal*):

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
> With HWCDC both boards now stay on **one port** (`303A:1001`) across flashing and
> running.

## Layout

```
src/           # main.cpp (Ping) + memory_stats.cpp (memory report)
platformio.ini # pioarduino platform (latest release); both envs
```

## Platform: pioarduino

Migrated from the **official** `espressif32@6.12.0` platform (arduino-esp32 **2.0.17**)
to the community [**pioarduino**](https://github.com/pioarduino/platform-espressif32)
fork (arduino-esp32 **3.x** / ESP-IDF 5.x), which is the core the Arduino IDE uses and
which ships built-in definitions for both of these boards.

### How it's referenced (URL, not a version)
pioarduino is **not** in the PlatformIO registry, so a bare `platform = espressif32`
would pull the *official* platform, not the fork — you must reference it by URL. This
repo uses pioarduino's `stable` release tag:

```ini
platform = https://github.com/pioarduino/platform-espressif32/releases/download/stable/platform-espressif32.zip
```

`stable` is a **moving tag** pioarduino keeps pointed at the current recommended release.
A URL platform is fetched **once and cached**, so you get whatever `stable` pointed at
*at install time*, not per build — builds aren't reproducible across time/machines. To
pick up a newer release, clear `~/.platformio/platforms/espressif32` and rebuild. To
**lock** a build, replace `stable` with the resolved version tag (read it from
`~/.platformio/platforms/espressif32/.piopm` after the first build):

```ini
platform = https://github.com/pioarduino/platform-espressif32/releases/download/<tag>/platform-espressif32.zip
```

### Setup notes
- Use the **pioarduino VS Code extension** (not the standard PlatformIO IDE extension);
  it manages its own `~/.platformio` core dir.
- **`git` must be on PATH** — pioarduino uses it to fetch dependencies.
- This does **not** remove the BOOT-button step: neither board has an auto-reset/download
  circuit, so uploads still require BOOT-mode + a physical RESET to run. The migration is
  about a newer core (and HWCDC on the S3), not a smoother upload flow.

### The penv gotcha (historical — now avoided)
Pointing the **official** PlatformIO extension at a pioarduino URL is known to **break
PlatformIO's Python environment** (`penv`): pioarduino's dependency install collides with
the official core's pinned packages (on this machine it removed `click`, `requests`, and
`tabulate`, after which `pio` wouldn't start). This is a documented, widespread issue.
The clean fix is what this project now does — use the **pioarduino extension** with its
own fresh `~/.platformio`, so pioarduino's Core fork installs the platform into a `penv`
it created. If you ever hit the breakage, repair with PlatformIO's own Python
(`~/.platformio/penv/Scripts/python.exe`):

```sh
python -m pip install "click>=8.0.4,<8.4" "requests==2.*" "tabulate==0.*"
```

References:
[PlatformIO Community thread](https://community.platformio.org/t/failed-to-install-python-dependencies-into-penv/53323)
· [ESPHome #15074](https://github.com/esphome/esphome/issues/15074)
