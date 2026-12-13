@echo off
setlocal
cd /d "%~dp0"
echo Run this build from the MSYS2 UCRT64 terminal using: bash build.sh
echo This batch file is a convenience launcher only.
where bash >nul 2>nul
if errorlevel 1 (
  echo MSYS2 bash was not found in PATH. Open MSYS2 UCRT64 and run: bash build.sh
  pause
  exit /b 1
)
bash build.sh
pause
