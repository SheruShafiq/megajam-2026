@echo off
rem Play As Charged in its own window from the current build (no editor, no packaging).
rem   tools\play.cmd            starts the film from the top
rem   tools\play.cmd 0          starts at a beat (0 practice room, 11 first duel, 13 blades and bullets, 17 roof)
rem No window mode on the command line: it overrode his saved settings every launch (Nov 13). The settings default to borderless.
rem (Switching to fullscreen from inside the game crashed it once, Nov 13: on the fix list.)
rem The feel numbers the driver is trying with the human are set in FEEL below.
set FEEL=
set BEAT=
if not "%~1"=="" set BEAT=ac.Beat %~1,
start "" "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\AsCharged\AsCharged.uproject" -game -log=Play.log "-ExecCmds=%BEAT%%FEEL%"
