@echo off
rem Double-click to open the motor test serial monitor. Optional: OpenMonitor.cmd COM6
title Mopbot motor monitor
cd /d "%~dp0"
set "PY=%LOCALAPPDATA%\Programs\Python\Python313\python.exe"
if not exist "%PY%" (
  echo Python 3.13 not found at %PY%
  pause
  exit /b 1
)
"%PY%" -u monitor.py %*
echo.
pause
