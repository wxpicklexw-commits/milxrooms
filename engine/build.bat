@echo off
setlocal
cd /d "%~dp0"
where bash >nul 2>nul
if errorlevel 1 (
  echo MSYS2 bash was not found. Open the MSYS2 UCRT64 terminal.
  pause
  exit /b 1
)
bash build.sh
pause
