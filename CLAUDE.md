# CLAUDE.md — ESP32-MiniSerial

PlatformIO project testing USB-CDC serial on two native-USB ESP32 boards, now on the
community **pioarduino** platform (arduino-esp32 3.x). See `README.md` first (overview +
the pioarduino migration notes). This file captures the operational details and pitfalls
that aren't obvious from the config.

## Toolchain access (Windows)

`pio` is **not on PATH**. Use full paths, or prepend in PowerShell:

```powershell
$env:PATH += ";$env:USERPROFILE\.platformio\penv\Scripts"   # then `pio ...`
```

- PlatformIO CLI: `~/.platformio/penv/Scripts/pio.exe`
- PlatformIO's Python (has pyserial): `~/.platformio/penv/Scripts/python.exe`
- esptool: `~/.platformio/packages/tool-esptoolpy/esptool.py`
  (run as `<penv python> <esptool.py> ...`; the system `python` has no esptool)

The **pioarduino VS Code extension** manages this same `~/.platformio` (it created it
fresh — which is why the penv gotcha below no longer bites). `git` must be on PATH for
pioarduino to fetch dependencies.

## Build / upload / monitor

```powershell
pio run                                  # build both envs
pio run -e esp32-s3-zero -t upload       # board must be in BOOT mode first (see below)
pio device monitor -e esp32-s3-zero      # auto-detects the running port
```

## Platform & boards — this is the crux, don't relitigate it

- **Platform is pioarduino**, referenced by its `stable` release-tag **URL**
  (`.../releases/download/stable/platform-espressif32.zip`), NOT a registry version. A
  bare `espressif32@x.y.z` resolves to the *official* platform (arduino 2.x), never
  pioarduino — the fork is URL-only. `stable` is a moving tag, and a URL platform is
  fetched once and cached; clear `~/.platformio/platforms/espressif32` to pull a newer
  release. Pin a version tag instead of `stable` for reproducible builds (resolved tag is
  in that dir's `.piopm`).
- **Boards are pioarduino built-ins** (`waveshare_esp32_s3_zero`,
  `nologo_esp32c3_super_mini`). The old project-local `boards/*.json` + `variants/` were
  removed in the migration — pioarduino ships these boards, so vendoring is no longer
  needed.
- **Upload/run workflow is the SAME for both boards** (neither has an auto-reset/download
  circuit): hold **BOOT**, tap **RESET**, release BOOT → flash → **press RESET to run**.
  esptool's own reset does **not** boot the app — it leaves the chip in the bootloader;
  a physical RESET (or power cycle) is required. Verified on both boards.
- **Both boards use HWCDC (`ARDUINO_USB_MODE=1`)** — the pioarduino built-in default for
  each. `Serial` is on **one stable port** (`303A:1001`) for flashing AND running; the S3
  no longer switches to a separate TinyUSB port (`303A:822B`) the way the old 2.0.17
  `USB_MODE=0` setup did. To test the TinyUSB CDC path on the S3, add
  `-DARDUINO_USB_MODE=0` to that env's `build_flags` (expect a macro-redefinition warning,
  since the built-in board already defines it as 1).
- **COM numbers can still drift**, so `platformio.ini` deliberately does **not** hard-code
  `upload_port`/`monitor_port`.

## Verifying serial without an interactive monitor

`pio device monitor` is unreliable in a non-interactive shell. To check output, find
the live Espressif port and read it with pyserial:

```powershell
# find it
Get-CimInstance Win32_PnPEntity | ? { $_.DeviceID -match 'VID_303A' } |
  Select Name, DeviceID | Format-List
# read it (penv python; replace COMxx)
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" -c "import serial,time;s=serial.Serial('COMxx',115200,timeout=.2);t=time.monotonic()+5
while time.monotonic()<t:
 d=s.read(256)
 print(d.decode('utf-8','replace'),end='')
s.close()"
```

Note: esptool's reset (`--after hard_reset run`) does **not** reliably boot the app on
these boards — it tends to leave them in the bootloader. A **physical RESET / power
cycle is required** to actually run freshly-flashed firmware, on both boards.

## Pitfalls

- **penv corruption (now avoided).** Pointing the *official* PlatformIO extension at a
  pioarduino URL breaks `pio` — pioarduino's dependency install removed
  `click`/`requests`/`tabulate` from `~/.platformio/penv`. This project avoids it by
  using the **pioarduino extension** with its own fresh `~/.platformio`. If it ever
  recurs, repair: `<penv python> -m pip install "click>=8.0.4,<8.4" "requests==2.*" "tabulate==0.*"`.
- The upload's closing `Cannot configure port` error is **cosmetic** (USB
  re-enumerating on reset); the flash verifies fine.
- **Arduino 3.x API:** the only migration code change was `neopixelWrite()` →
  `rgbLedWrite()` (deprecated in 3.x; identical `(pin, r, g, b)` signature, so a drop-in
  rename — see `src/main.cpp`). Everything else the sketch uses (`ESP.get*`, `psramFound`,
  `getCpuFrequencyMhz`) carried over unchanged from 2.x. `rgbLedWrite()` needs 3.x; it
  won't compile on the old 2.0.17 core. Watch for further 3.x / IDF-5.x breakage if you
  add new peripheral APIs (LEDC/I2S/ADC/Timer signatures changed in IDF 5.x).
