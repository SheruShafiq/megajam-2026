<#
.SYNOPSIS
  Smoke-test a packaged build the way a judge meets it: extract the zip to a clean folder,
  start the game from there, capture frames, and confirm it exits without a crash.

.DESCRIPTION
  Tool script prepared before the jam (Official Rules 7h). It holds no game content.

  With -Views (a views.json for the engine's AgentLook plugin, which the project must have
  enabled) the game moves the player's view to each listed camera, saves a screenshot per view
  and exits by itself; the screenshots are copied next to the zip. Without -Views the game
  just runs for -RunSeconds and is then closed, which still catches a build that cannot start.

.EXAMPLE
  .\tools\smoke.ps1 -Zip .\Packaged\Game\TeamName_GameName.zip -Views .\tools\views\smoke.json
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Zip,
    [string]$Views,
    [int]$RunSeconds = 20,
    [int]$TimeoutSeconds = 150,
    [string]$CleanRoot = (Join-Path $env:TEMP 'jam-smoke'),
    [string]$Resolution = '1280x720'
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$Zip = (Resolve-Path -LiteralPath $Zip).Path
if ($Views) { $Views = (Resolve-Path -LiteralPath $Views).Path }

# 1. A clean folder outside the project and the engine, holding nothing but the extracted zip.
if (Test-Path -LiteralPath $CleanRoot) { Remove-Item -LiteralPath $CleanRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path $CleanRoot | Out-Null
[IO.Compression.ZipFile]::ExtractToDirectory($Zip, $CleanRoot)
$exe = Get-ChildItem -LiteralPath $CleanRoot -Recurse -Depth 1 -Filter '*.exe' | Select-Object -First 1
if (-not $exe) { Write-Host 'SMOKE FAILED: no .exe in the top folder of the zip'; exit 1 }
$name = $exe.BaseName
$saved = Join-Path $env:LOCALAPPDATA "$name\Saved"
Write-Host "Extracted to $CleanRoot; launching $($exe.FullName)"

# 2. Launch windowed, so a test never takes over the screen.
$w, $h = $Resolution.Split('x')
$gameArgs = @('-windowed', "-ResX=$w", "-ResY=$h")
if ($Views) { $gameArgs += @("-LookViews=`"$Views`"", '-LookExit') }
$started = Get-Date
$boot = Start-Process -FilePath $exe.FullName -ArgumentList ($gameArgs -join ' ') -PassThru

# 3. The root exe is a small launcher; the game itself is <Name>-Win64-<Config>.exe. Watch both.
function Get-GameProcesses { @(Get-Process | Where-Object { $_.ProcessName -eq $name -or $_.ProcessName -like "$name-Win64-*" }) }
$sawGame = $false
$timedOut = $false
while ($true) {
    Start-Sleep -Milliseconds 500
    $alive = Get-GameProcesses
    if ($alive | Where-Object { $_.ProcessName -like "$name-Win64-*" }) { $sawGame = $true }
    $elapsed = ((Get-Date) - $started).TotalSeconds
    if ($alive.Count -eq 0) { break }
    if (-not $Views -and $sawGame -and $elapsed -ge $RunSeconds) { break }
    if ($elapsed -ge $TimeoutSeconds) { $timedOut = $true; break }
}
$stillRunning = Get-GameProcesses
$ranFor = [math]::Round(((Get-Date) - $started).TotalSeconds, 1)
if ($stillRunning.Count -gt 0) { $stillRunning | Stop-Process -Force }

# 4. Evidence: crash reports and screenshots written since launch.
$crashes = @()
if (Test-Path -LiteralPath (Join-Path $saved 'Crashes')) {
    $crashes = @(Get-ChildItem -LiteralPath (Join-Path $saved 'Crashes') -Directory | Where-Object { $_.LastWriteTime -ge $started })
}
$shots = @()
if (Test-Path -LiteralPath (Join-Path $saved 'Screenshots')) {
    $shots = @(Get-ChildItem -LiteralPath (Join-Path $saved 'Screenshots') -Recurse -Filter '*.png' | Where-Object { $_.LastWriteTime -ge $started })
}
$outDir = Join-Path (Split-Path -Parent $Zip) 'smoke'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
foreach ($shot in $shots) { Copy-Item -LiteralPath $shot.FullName -Destination $outDir -Force; Write-Host "  frame: $(Join-Path $outDir $shot.Name)" }

$ok = $sawGame -and ($crashes.Count -eq 0) -and (-not $timedOut)
if ($Views) { $ok = $ok -and ($shots.Count -gt 0) -and ($stillRunning.Count -eq 0) }
Write-Host "game process seen: $sawGame; ran $ranFor s; exited by itself: $($stillRunning.Count -eq 0); crash reports: $($crashes.Count); frames: $($shots.Count); timed out: $timedOut"
if ($ok) { Write-Host 'SMOKE OK'; exit 0 }
Write-Host 'SMOKE FAILED'
exit 1
