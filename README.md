# ESPHome Build + Upload (Python 3.11 venv)

This folder contains a Windows command workflow for the ESPHome config in `run.yaml`.

## Files

- `setup_venv.cmd`: Creates `.venv311` and installs ESPHome.
- `build.cmd`: Build/upload/run/log helper.
- `run.yaml`: ESPHome configuration.

## 1) Set up virtual environment

Open `cmd.exe` in this folder and run:

```bat
setup_venv.cmd
```

This creates `.venv311` using Python 3.11 (`py -3.11`) when available.

## 2) Build firmware

```bat
build.cmd build
```

## 3) Upload to device

Use your serial port (example: `COM7`):

```bat
build.cmd upload COM7
```

## 4) Build + upload in one command

```bat
build.cmd run COM7
```

## 5) View logs

```bat
build.cmd logs COM7
```

## Notes

- If `.venv311` does not exist, `build.cmd` will automatically run `setup_venv.cmd`.
- If `py -3.11` fails, install Python 3.11 from python.org and ensure the launcher is installed.
- Confirm the correct COM port in Device Manager before uploading.
