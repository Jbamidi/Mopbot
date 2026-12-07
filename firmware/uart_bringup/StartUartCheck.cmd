@echo off
set "MOPBOT_UART_PY=%LOCALAPPDATA%\Programs\Python\Python313\python.exe"
if not exist "%MOPBOT_UART_PY%" set "MOPBOT_UART_PY=python"
"%MOPBOT_UART_PY%" "%~dp0uart_check.py"
if errorlevel 1 pause
