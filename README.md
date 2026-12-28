# ESPHome e-paper dashboard for LilyGo T5 4.7" S3 (Home Assistant)

A Home Assistant panel on a LilyGo T5 E-Paper S3 V2.4 (T5-4.7 Plus, ED047TC1 panel, 960x540, touch) that
stands under the TV: time and temperature readable from the sofa, lights,
climate and energy at arm's length. Pure ESPHome.

![Screens](images/screens.png)

## Screens

- **Home**: clock, outdoor and living room temperature, the other rooms, air alert.
  On a power cut also how long the battery lasts.
- **Rooms**: every light and the fan. Black means on. Hold Stylage for its brightness.
- **Climate**: target, mode and fan speed of the floor heating and both ACs.
- **Energy**: current source, battery and grid.
- **Settings** (the gear): the panel's own battery, Wi-Fi and uptime; when to return
  to Home, how often to update and to clean the screen. Below 20% the gear turns into
  the charge of the panel's battery. The charge is estimated from the voltage.

The button on the side goes to Home and cleans the screen.

## Before the first start

The panel controls devices, which Home Assistant blocks by default: open
Settings > Devices & services > ESPHome, configure this device and turn on
**Allow the device to perform Home Assistant actions**.

## Structure

- `run.yaml`: the device. `run_sdl.yaml`: preview on a PC with example readings.
- `common.yaml`: network and Home Assistant. `device.yaml`: hardware.
- `ui/devices/index.yaml`: every light, room and climate device, one line each. **Start here to change what is shown.**
- `ui/pages/`, `ui/widgets/`: layout. `ui/data/`: the other readings. `ui/tokens.yaml`: colours and timings.
- `components/lilygo_t5_47_plus/`: display, touch and battery drivers.

## How the screen refreshes

- A change redraws only the pixels that differ, without flashing.
- This leaves faint traces. A flashing refresh removes them on every page change and at least once an hour (see Settings).
- Readings that change by themselves are shown at most every 10 s (see Settings). Touches, the clock and air alerts are shown right away.

If old digits stay visible, raise `erase_frames` in `device.yaml`.

## Build and upload (Python 3.11 or 3.12 venv)

On Windows, `setup_venv.cmd` creates `.venv311` with ESPHome and `build.cmd` runs it.

### 1) Set up virtual environment

Open `cmd.exe` in this folder and run:

```bat
setup_venv.cmd
```

This creates `.venv311` using Python 3.11 (`py -3.11`) when available, otherwise Python 3.12 (`py -3.12`).

### 2) Validate config only (no upload)

```bat
build.cmd validate
```

Use this while iterating UI YAML structure and IDs. It is the fastest feedback loop and does not touch the device.

### 3) Build firmware only

```bat
build.cmd build
```

### 4) Upload to device

Use your serial port (example: `COM7`):

```bat
build.cmd upload COM7
```

Or OTA by IP:

```bat
build.cmd upload 192.168.1.50
```

### 5) Build + upload in one command

```bat
build.cmd run COM7
```

Or OTA by IP:

```bat
build.cmd run 192.168.1.50
```

### 6) View logs

```bat
build.cmd logs COM7
```

Or OTA by IP:

```bat
build.cmd logs 192.168.1.50
```

### 7) Run SDL preview

```bat
build.cmd sdl
```

### Notes

- `build.cmd` supports: `validate`, `build`, `upload <device>`, `logs <device>`, `run <device>`, `sdl`.
- If `.venv311` does not exist, run `setup_venv.cmd` first.
- If neither `py -3.11` nor `py -3.12` works, install one of those Python versions and ensure the launcher is installed.
- Confirm the correct COM port in Device Manager before uploading.

## SDL Visual Preview on PC (Host)

If you want visual preview on PC without flashing device, use:

```yaml
run_sdl.yaml
```

This config uses ESPHome `host` + `display: sdl` with the same `ui/` and `fonts/`, filled with the example readings from `ui/demo.yaml`.

On Windows, ESPHome SDL is best run via WSL (Ubuntu). Native Windows setup usually fails without `sdl2-config` in PATH.

### WSL quick steps

```bash
sudo apt update
sudo apt install -y python3-venv python3-pip libsdl2-dev libsodium-dev build-essential git
cd /mnt/c/path/to/esphome-lilygo-t5-epaper-dashboard
python3 -m venv .venv_wsl
source .venv_wsl/bin/activate
pip install -U pip esphome
esphome run run_sdl.yaml
```

If you use Windows 11 + WSLg, the SDL window should open automatically.
