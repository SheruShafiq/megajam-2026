@echo off
rem Starts the newest packaged build of As Charged on this PC. Double-click it any time.
rem (The build is whatever was packaged last; Claude repackages after each change it tells you about.)
set GAME=%~dp0Packaged\AsCharged\Windows\AsCharged.exe
if not exist "%GAME%" (
  echo No packaged build found at %GAME%
  pause
  exit /b 1
)
start "" "%GAME%"
