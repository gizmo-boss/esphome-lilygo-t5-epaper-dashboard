# ESPHome Build + Upload (Python 3.11 or 3.12 venv)

This folder contains a Windows command workflow for ESPHome using `run.yaml` (device) and `run_sdl.yaml` (host preview).

## Files

- `setup_venv.cmd`: Creates `.venv311` with Python 3.11 (or 3.12 if 3.11 is unavailable) and installs ESPHome.
- `build.cmd`: Command-based helper (`validate`, `build`, `upload`, `logs`, `run`, `sdl`).
- `run.yaml`: Device configuration for LilyGo T5.
- `run_sdl.yaml`: SDL host preview config.
- `runtime/device_updates.yaml`: Runtime LVGL updates for device mode.
- `runtime/sdl_updates.yaml`: Runtime LVGL updates for SDL preview.

## 1) Set up virtual environment

Open `cmd.exe` in this folder and run:

```bat
setup_venv.cmd
```

This creates `.venv311` using Python 3.11 (`py -3.11`) when available, otherwise Python 3.12 (`py -3.12`).

## 2) Validate config only (no upload)

```bat
build.cmd validate
```

Use this while iterating UI YAML structure and IDs. It is the fastest feedback loop and does not touch the device.

## 3) Build firmware only

```bat
build.cmd build
```

## 4) Upload to device

Use your serial port (example: `COM7`):

```bat
build.cmd upload COM7
```

Or OTA by IP:

```bat
build.cmd upload 192.168.1.50
```

## 5) Build + upload in one command

```bat
build.cmd run COM7
```

Or OTA by IP:

```bat
build.cmd run 192.168.1.50
```

## 6) View logs

```bat
build.cmd logs COM7
```

Or OTA by IP:

```bat
build.cmd logs 192.168.1.50
```

## 7) Run SDL preview

```bat
build.cmd sdl
```

## Notes

- `build.cmd` supports: `validate`, `build`, `upload <device>`, `logs <device>`, `run <device>`, `sdl`.
- If `.venv311` does not exist, run `setup_venv.cmd` first.
- If neither `py -3.11` nor `py -3.12` works, install one of those Python versions and ensure the launcher is installed.
- Confirm the correct COM port in Device Manager before uploading.

## SDL Visual Preview on PC (Host)

If you want visual preview on PC without flashing device, use:

```yaml
run_sdl.yaml
```

This config uses ESPHome `host` + `display: sdl` and reuses your `layout/`, `pages/`, `widgets/`, and `fonts/` packages.

On Windows, ESPHome SDL is best run via WSL (Ubuntu). Native Windows setup usually fails without `sdl2-config` in PATH.

### WSL quick steps

```bash
sudo apt update
sudo apt install -y python3-venv python3-pip libsdl2-dev libsodium-dev build-essential git
cd /mnt/w/My/esphome-dashboard-lilygo-T5-ePaper-S3-V2.4-touch
python3 -m venv .venv_wsl
source .venv_wsl/bin/activate
pip install -U pip esphome
esphome run run_sdl.yaml
```

If you use Windows 11 + WSLg, the SDL window should open automatically.
