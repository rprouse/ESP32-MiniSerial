# CLAUDE.md — ESP32-MiniSerial

PlatformIO project testing USB-CDC serial on two native-USB ESP32 boards. See
`README.md` (overview) and `boards/README.md` (board rationale) first. This file
captures the operational details and pitfalls that aren't obvious from the config.

## Toolchain access (Windows)

`pio` is **not on PATH**. Use full paths, or prepend in PowerShell:

```powershell
$env:PATH += ";$env:USERPROFILE\.platformio\penv\Scripts"   # then `pio ...`
```

- PlatformIO CLI: `~/.platformio/penv/Scripts/pio.exe`
- PlatformIO's Python (has pyserial): `~/.platformio/penv/Scripts/python.exe`
- esptool: `~/.platformio/packages/tool-esptoolpy/esptool.py`
  (run as `<penv python> <esptool.py> ...`; the system `python` has no esptool)

## Build / upload / monitor

```powershell
pio run                                  # build both envs
pio run -e esp32-s3-zero -t upload       # board must be in BOOT mode first (see below)
pio device monitor -e esp32-s3-zero      # auto-detects the running port
```

## Board behavior — this is the crux, don't relitigate it

- **Platform is pinned** (`espressif32@6.12.0` = arduino-esp32 **2.0.17**). Boards are
  project-local JSONs in `boards/`; pin maps are vendored in `variants/` and exposed
  via `board_build.variants_dir = variants` (the 2.0.17 core lacks these variants).
  `variants_dir` is confirmed honored by this platform.
- **Upload/run workflow is the SAME for both boards** (neither has an auto-reset/download
  circuit): hold **BOOT**, tap **RESET**, release BOOT → flash → **press RESET to run**.
  esptool's own reset does **not** boot the app — it leaves the chip in the bootloader;
  a physical RESET (or power cycle) is required. This is verified on both boards.
- **S3-Zero uses `ARDUINO_USB_MODE=0` (TinyUSB CDC)** — verified working, `Serial` on
  VID:PID `303A:822B` ("ESP32-S3-Zero"); bootloader is a *different* device
  (USB-Serial-JTAG `303A:1001`), so the S3 **switches COM ports** between flashing and
  running. This is a **choice, not a requirement**: the early "HWCDC is silent on the
  S3" finding was almost certainly the app-not-running artifact above (the C3 proves
  HWCDC works on this core). HWCDC on the S3 should work; don't assert it's broken.
- **C3 SuperMini** has only USB-Serial-JTAG (no USB-OTG) → uses `USB_MODE=1` (HWCDC),
  verified working, `Serial` on `303A:1001` (one port, no switching).
- **COM numbers drift** (bootloader vs running app are different USB devices, esp. on the
  S3), so `platformio.ini` deliberately does **not** hard-code `upload_port`/`monitor_port`.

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

- **pioarduino (arduino-esp32 3.x) corrupts the official PlatformIO penv** — its
  dependency install removed `click`/`requests`/`tabulate` from `~/.platformio/penv`,
  breaking `pio`. Repair: `<penv python> -m pip install "click>=8.0.4,<8.4" "requests==2.*" "tabulate==0.*"`.
  pioarduino installs under the same `espressif32` dir name; the official platform
  survives as `espressif32@6.12.0` (hence the explicit pin). 3.x is the upgrade path if
  you ever want HWCDC on the S3 with one stable port, but only adopt it deliberately,
  expecting to repair the penv.
- The upload's closing `Cannot configure port` error is **cosmetic** (USB
  re-enumerating on reset); the flash verifies fine.
