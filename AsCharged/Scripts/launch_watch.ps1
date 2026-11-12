<#
  What a person sees when the packaged game starts: starts it as a player would (no test switches), photographs
  the screen every half second, stops it, and tiles the pictures with the time under each.

    AsCharged\Scripts\launch_watch.ps1 [-Exe <AsCharged.exe>] [-Seconds 18] [-Extra "-windowed -ResX=1280 -ResY=720"]

  The exe defaults to the copy the last self-play unpacked. Pictures and the sheet go to Packaged\AsCharged\launch.
  The game's own timing of the same launch is printed last (Saved\PlayNotes\launch_last.txt).
  Written during the jam (2026-11-12).
#>
param(
    [string]$Exe = (Join-Path $env:TEMP 'jam-selfplay\Dev_AsCharged\AsCharged.exe'),
    [double]$Seconds = 18,
    [double]$Every = 0.5,
    [string]$Extra = '-windowed -ResX=1280 -ResY=720'
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$repo = Split-Path (Split-Path $PSScriptRoot)
$out = Join-Path $repo 'Packaged\AsCharged\launch'
New-Item -ItemType Directory -Force $out | Out-Null
Get-ChildItem $out -Filter 'launch_*.png' | Remove-Item -Confirm:$false

$bounds = [System.Windows.Forms.SystemInformation]::VirtualScreen   # every screen: the game may open on another one
$began = Get-Date
$game = Start-Process -FilePath $Exe -ArgumentList $Extra -PassThru
$index = 0
while (((Get-Date) - $began).TotalSeconds -lt $Seconds) {
    $at = ((Get-Date) - $began).TotalSeconds
    $picture = New-Object System.Drawing.Bitmap $bounds.Width, $bounds.Height
    $pen = [System.Drawing.Graphics]::FromImage($picture)
    $pen.CopyFromScreen($bounds.Location, [System.Drawing.Point]::Empty, $bounds.Size)
    $pen.Dispose()
    $picture.Save((Join-Path $out ('launch_{0:000}_{1:00.0}s.png' -f $index, $at)))
    $picture.Dispose()
    $index++
    $left = $Every - (((Get-Date) - $began).TotalSeconds - $at)
    if ($left -gt 0) { Start-Sleep -Milliseconds ([int]($left * 1000)) }
}
Get-Process -Name 'AsCharged-Win64-Shipping' -ErrorAction SilentlyContinue | Stop-Process -Force
if (-not $game.HasExited) { $game | Stop-Process -Force -ErrorAction SilentlyContinue }

$sheet = Join-Path $out 'launch_sheet.png'
& magick montage (Get-ChildItem $out -Filter 'launch_*s.png' | Sort-Object Name | ForEach-Object FullName) -tile 6x -geometry 640x+3+3 -background '#181818' -fill '#d0d0d0' -label '%t' $sheet
"pictures: $index in $out"
"sheet: $sheet"
$notes = Join-Path $env:LOCALAPPDATA 'AsCharged\Saved\PlayNotes\launch_last.txt'
if (Test-Path $notes) { Get-Content $notes }
