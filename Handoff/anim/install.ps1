<#
.SYNOPSIS
  Copy the retargeted clips into the game project: Handoff\anim\Content\Anim -> AsCharged\Content\Anim.

.DESCRIPTION
  The clips are finished .uasset files made in a throwaway probe project that holds a byte-copy of
  AsCharged/Content/Characters at the same /Game paths, so each clip finds its body's skeleton by path.
  Proven on 2026-11-12 in a second clean project (D:\t\AnimCheck): all 60 clips loaded, pointed at the
  right skeleton and evaluated, with no warnings in the log.

  The editor notices new files by itself, but close it (or restart it after) so nothing is half-seen.
  Existing files are not replaced unless -Force is given.

.EXAMPLE
  .\Handoff\anim\install.ps1
#>
param([switch]$Force)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$from = Join-Path $PSScriptRoot 'Content\Anim'
$to = Join-Path $repo 'AsCharged\Content\Anim'
$copied = 0; $skipped = 0
Get-ChildItem -LiteralPath $from -Recurse -File -Filter *.uasset | ForEach-Object {
    $dest = Join-Path $to $_.FullName.Substring($from.Length + 1)
    if ((Test-Path -LiteralPath $dest) -and -not $Force) { $skipped++; return }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dest) | Out-Null
    Copy-Item -LiteralPath $_.FullName -Destination $dest -Force
    $copied++
}
Write-Host "copied $copied clip(s) into $to; skipped $skipped existing (use -Force to replace)"
