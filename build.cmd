@echo off
setlocal

set "VENV_ACTIVATE=.venv311\Scripts\activate.bat"
set "CONFIG=run.yaml"
set "COMMAND=%~1"
set "DEVICE=%~2"
set "DEFAULT_DEVICE=COM4"

if "%COMMAND%"=="" goto :usage

if not exist "%VENV_ACTIVATE%" (
  echo Missing venv: .venv311
  echo Run setup_venv.cmd first.
  goto :error
)

call "%VENV_ACTIVATE%"
if errorlevel 1 (
  echo Failed to activate virtual environment.
  goto :error
)

if /I "%COMMAND%"=="validate" goto :validate
if /I "%COMMAND%"=="build" goto :build
if /I "%COMMAND%"=="upload" goto :upload
if /I "%COMMAND%"=="logs" goto :logs
if /I "%COMMAND%"=="run" goto :run
if /I "%COMMAND%"=="sdl" goto :sdl

echo Unknown command: %COMMAND%
goto :usage

:validate
esphome config "%CONFIG%"
goto :done

:build
esphome compile "%CONFIG%"
goto :done

:upload
if "%DEVICE%"=="" (
  set "DEVICE=%DEFAULT_DEVICE%"
  echo No device specified, using default: %DEVICE%
)
esphome upload "%CONFIG%" --device "%DEVICE%"
goto :done

:logs
if "%DEVICE%"=="" (
  set "DEVICE=%DEFAULT_DEVICE%"
  echo No device specified, using default: %DEVICE%
)
esphome logs "%CONFIG%" --device "%DEVICE%"
goto :done

:run
if "%DEVICE%"=="" (
  set "DEVICE=%DEFAULT_DEVICE%"
  echo No device specified, using default: %DEVICE%
)
esphome run "%CONFIG%" --device "%DEVICE%"
goto :done

:sdl
if not exist "run_sdl.yaml" (
  echo Missing run_sdl.yaml in current directory.
  goto :error
)
esphome run run_sdl.yaml
goto :done

:done
if errorlevel 1 (
  echo ESPHome command failed.
  goto :error
)
exit /b 0

:usage
echo.
echo Usage:
echo   build.cmd validate
echo   build.cmd build
echo   build.cmd upload ^<COMx^|ip^>
echo   build.cmd logs ^<COMx^|ip^>
echo   build.cmd run ^<COMx^|ip^>
echo   build.cmd sdl
exit /b 1

:error
echo.
echo Press any key to close...
pause >nul
exit /b 1
