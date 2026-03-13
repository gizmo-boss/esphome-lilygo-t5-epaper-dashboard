@REM @echo off
setlocal

if not exist ".venv311\Scripts\activate.bat" (
  echo Missing venv: .venv311
  echo Run setup_venv.cmd first.
  goto :error
)

if not exist "run.yaml" (
  echo Missing run.yaml in current directory.
  goto :error
)

call ".venv311\Scripts\activate.bat"
if errorlevel 1 (
  echo Failed to activate virtual environment.
  goto :error
)

esphome run run.yaml
if errorlevel 1 (
  echo esphome run failed.
  goto :error
)

exit /b 0

:error
echo.
echo Press any key to close...
pause >nul
exit /b 1
