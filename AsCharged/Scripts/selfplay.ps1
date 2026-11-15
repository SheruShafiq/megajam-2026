<#
.SYNOPSIS
  Let a packaged build play itself from the title to the end card, from a clean folder, and keep its pictures.

.DESCRIPTION
  Extracts the zip to an empty temp folder, starts the game with -ACAutoPlay -ACAutoShots -ACAutoQuit
  (the film presses its own button, parries, walks the kitchen, takes a screenshot in every beat and
  quits at the end card), waits for it to close, and copies the screenshots next to the zip.
  The whole run takes about seven minutes. Written during the jam (2026-11-12).

.EXAMPLE
  .\AsCharged\Scripts\selfplay.ps1 -Zip .\Packaged\AsCharged\Dev_AsCharged.zip
#>
param(
    [Parameter(Mandatory = $true)][string]$Zip,
    [int]$TimeoutSeconds = 780,
    [string]$CleanRoot = (Join-Path $env:TEMP 'jam-selfplay'),
    [string]$Resolution = '1280x720',
    [string]$Extra = ''
)

$ErrorActionPreference = 'Stop'
$Zip = (Resolve-Path $Zip).Path
if (Test-Path $CleanRoot) { Remove-Item $CleanRoot -Recurse -Force }
New-Item -ItemType Directory -Path $CleanRoot | Out-Null
Expand-Archive -Path $Zip -DestinationPath $CleanRoot
$exe = Get-ChildItem $CleanRoot -Recurse -Filter '*.exe' | Where-Object { $_.Directory.Parent.FullName -eq $CleanRoot -or $_.Directory.FullName -eq $CleanRoot } | Select-Object -First 1
if (-not $exe) { $exe = Get-ChildItem $CleanRoot -Recurse -Filter '*.exe' | Where-Object { $_.Name -notmatch 'Crash|Prereq' } | Sort-Object { $_.FullName.Length } | Select-Object -First 1 }
$name = [IO.Path]::GetFileNameWithoutExtension($exe.Name)
$shots = Join-Path $env:LOCALAPPDATA "$name\Saved\Screenshots"
# The packaged game's Saved folder is also his (settings, Continue progress, pictures): what a run clears is set aside
# and put back at the end (Codex's review, Nov 15). An aside left by an interrupted run is his: kept, never overwritten.
function Set-Aside([string]$Path) {
    $kept = "$Path.selfplay-kept"
    if (Test-Path $Path) {
        if (Test-Path $kept) { Remove-Item $Path -Recurse -Force } else { Move-Item $Path $kept }
    }
}
function Restore-Aside([string]$Path) {
    $kept = "$Path.selfplay-kept"
    if (Test-Path $kept) {
        if (Test-Path $Path) { Remove-Item $Path -Recurse -Force }
        Move-Item $kept $Path
    }
}
Set-Aside $shots
$crashes = Join-Path $env:LOCALAPPDATA "$name\Saved\Crashes"
# A judge's machine has never run the game: remove the settings a previous run saved, so this is a first launch
# (the game then measures the machine and picks its picture quality, as it will for them).
$config = Join-Path $env:LOCALAPPDATA "$name\Saved\Config"
Set-Aside $config
$frames = Join-Path $env:LOCALAPPDATA "$name\Saved\selfplay_frames.txt"
if (Test-Path $frames) { Remove-Item $frames -Force }
$crashesBefore = if (Test-Path $crashes) { (Get-ChildItem $crashes).Count } else { 0 }

$w, $h = $Resolution.Split('x')
$arguments = "-windowed -ResX=$w -ResY=$h -ACAutoPlay -ACAutoShots -ACAutoQuit $Extra"
Write-Host "Starting $($exe.FullName) $arguments"
$started = Get-Date
Start-Process -FilePath $exe.FullName -ArgumentList $arguments | Out-Null
Start-Sleep -Seconds 8
$seen = $false
$timedOut = $false
while ($true) {
    $running = Get-Process | Where-Object { $_.Name -like "$name*" -and $_.Name -notlike '*Crash*' }
    if ($running) { $seen = $true }
    if (-not $running) { break }
    if (((Get-Date) - $started).TotalSeconds -gt $TimeoutSeconds) {
        $timedOut = $true
        $running | Stop-Process -Force
        break
    }
    Start-Sleep -Seconds 3
}
$seconds = [math]::Round(((Get-Date) - $started).TotalSeconds)
$crashesAfter = if (Test-Path $crashes) { (Get-ChildItem $crashes).Count } else { 0 }
$out = Join-Path (Split-Path $Zip) 'selfplay'
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory -Path $out | Out-Null
$files = @()
if (Test-Path $shots) { $files = Get-ChildItem $shots -Recurse -Filter '*.png' | Sort-Object Name }
foreach ($file in $files) { Copy-Item $file.FullName (Join-Path $out $file.Name) }
$last = if ($files.Count) { $files[-1].Name } else { '(none)' }
Write-Host "game seen: $seen; ran $seconds s; timed out: $timedOut; new crash reports: $($crashesAfter - $crashesBefore); pictures: $($files.Count); last: $last"
Write-Host "pictures in $out"
Restore-Aside $config
Restore-Aside $shots
if (Test-Path $frames) {
    Copy-Item $frames (Join-Path $out 'selfplay_frames.txt')
    Write-Host '--- frame times (ms), beat by beat ---'
    Get-Content $frames | Write-Host
}
if ($seen -and -not $timedOut -and ($crashesAfter -eq $crashesBefore) -and (@($files | Where-Object { $_.Name -match 'beat23' }).Count -gt 0)) { Write-Host 'SELFPLAY OK: reached the end card'; exit 0 }
Write-Host 'SELFPLAY FAILED'
exit 1
