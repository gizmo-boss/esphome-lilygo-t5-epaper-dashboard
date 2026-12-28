@echo off
setlocal

REM Create and bootstrap a Python 3.11 virtual environment for ESPHome.
set "VENV_DIR=.venv311"

where py >nul 2>nul
if %ERRORLEVEL%==0 (
  py -3.11 -m venv "%VENV_DIR%"
  if errorlevel 1 (
    py -3.12 -m venv "%VENV_DIR%"
    if errorlevel 1 (
      echo Failed to create venv with Python 3.11 or 3.12.
      exit /b 1
    )
  )
) else (
  where python >nul 2>nul
  if not %ERRORLEVEL%==0 (
    echo Python is not installed or not on PATH.
    exit /b 1
  )
  python -m venv "%VENV_DIR%"
  if errorlevel 1 (
    echo Failed to create venv with python.
    exit /b 1
  )
)

call "%VENV_DIR%\Scripts\activate.bat"
if errorlevel 1 (
  echo Failed to activate virtual environment.
  exit /b 1
)

python -m pip install --upgrade pip setuptools wheel
if errorlevel 1 exit /b 1

python -m pip install --upgrade esphome
if errorlevel 1 exit /b 1

echo.
echo Virtual environment is ready in "%VENV_DIR%".
echo ESPHome installed successfully.
