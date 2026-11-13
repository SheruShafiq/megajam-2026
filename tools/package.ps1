<#
.SYNOPSIS
  Package an Unreal project as a Windows build from the command line (UE 5.9, installed engine).

.DESCRIPTION
  Tool script prepared before the jam (Official Rules 7h: scripts may be prepared before the
  contest period). It holds no game content.

  Runs BuildCookRun with the same switches the editor's "Package Project" uses, plus app-local
  runtime DLLs, so the build starts on a PC that has no Visual C++ redistributable installed
  (jam rule 7f: the entry must run with no extra software).

  Output lands in <Out>\Windows. With -ZipName the build is also zipped as <Out>\<ZipName>.zip
  with one top folder inside, and the size is checked against the jam's 1 GB limit.

  -SkipEditorBuild uses an already-built editor target and skips host process detection.
  -UbtArgs passes extra compiler options, and -CookerArgs passes extra cook options.

.EXAMPLE
  .\tools\package.ps1 -Project "C:\Users\Sheru\Documents\Unreal Projects\TestProject\TestProject.uproject"

.EXAMPLE
  .\tools\package.ps1 -Project .\Game\Game.uproject -ZipName TeamName_GameName
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Project,
    [string]$Out,
    [ValidateSet('Shipping', 'Development', 'Test')][string]$Config = 'Shipping',
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.9',
    [string]$ZipName,
    [switch]$Clean,
    [switch]$KeepDebugInfo,
    # Use an already-built editor target without querying host processes (for restricted shells).
    [switch]$SkipEditorBuild,
    [string]$UbtArgs,
    [string]$CookerArgs,
    [string]$CookOutputDir
)

$ErrorActionPreference = 'Stop'
$started = Get-Date
$repo = Split-Path -Parent $PSScriptRoot
$Project = (Resolve-Path -LiteralPath $Project).Path
$name = [IO.Path]::GetFileNameWithoutExtension($Project)
$projectDir = Split-Path -Parent $Project
if (-not $Out) { $Out = Join-Path $repo "Packaged\$name" }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$Out = (Resolve-Path -LiteralPath $Out).Path

$uat = Join-Path $Engine 'Engine\Build\BatchFiles\RunUAT.bat'
$editorCmd = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$appLocal = Join-Path $Engine 'Engine\Binaries\ThirdParty\AppLocalDependencies'
$log = Join-Path $Out "package-$Config.log"
foreach ($need in $uat, $editorCmd, $appLocal) {
    if (-not (Test-Path -LiteralPath $need)) { throw "Missing: $need" }
}

# The editor locks its own module DLL. If it has this project open, leave the editor target alone.
$editorOpen = $SkipEditorBuild.IsPresent
if (-not $SkipEditorBuild) {
    $editorOpen = @(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe'" |
            Where-Object { $_.CommandLine -like "*$name.uproject*" }).Count -gt 0
}

$uatArgs = @(
    'BuildCookRun',
    "-project=`"$Project`"",
    '-platform=Win64', "-clientconfig=$Config",
    '-build', '-cook', '-stage', '-package', '-archive', "-archivedirectory=`"$Out`"",
    '-pak', '-iostore', '-compressed',
    '-prereqs', "-applocaldirectory=`"$appLocal`"",
    '-installed', "-unrealexe=`"$editorCmd`"",
    '-nop4', '-utf8output', '-unattended', '-nocompile', '-nocompileuat'
)
# A C++ project has its own game target; a Blueprint-only project uses the engine's UnrealGame.
if (Test-Path -LiteralPath (Join-Path $projectDir "Source\$name.Target.cs")) { $uatArgs += "-target=$name" }
if (-not $KeepDebugInfo) { $uatArgs += '-nodebuginfo' }
if ($editorOpen) { $uatArgs += '-nocompileeditor' }
if ($Clean) { $uatArgs += '-clean' }
if ($UbtArgs) { $uatArgs += "-ubtargs=`"$UbtArgs`"" }
if ($CookerArgs) { $uatArgs += "-additionalcookeroptions=`"$CookerArgs`"" }
if ($CookOutputDir) { $uatArgs += "-cookoutputdir=`"$CookOutputDir`"" }

Write-Host "Packaging $name ($Config) -> $Out"
if ($SkipEditorBuild) { Write-Host 'Using the existing editor target; process detection skipped (-SkipEditorBuild).' }
else { Write-Host "Editor open on this project: $editorOpen" }
Write-Host "Log: $log"

$proc = Start-Process -FilePath $uat -ArgumentList ($uatArgs -join ' ') -NoNewWindow -Wait -PassThru `
    -RedirectStandardOutput $log -RedirectStandardError "$log.err"
$minutes = [math]::Round(((Get-Date) - $started).TotalMinutes, 1)

if ($proc.ExitCode -ne 0) {
    Write-Host "PACKAGE FAILED (exit $($proc.ExitCode)) after $minutes min. Errors from the log:"
    Select-String -LiteralPath $log -Pattern '\berror\b|ERROR:|AutomationTool exiting' |
        Select-Object -Last 40 | ForEach-Object { $_.Line }
    exit $proc.ExitCode
}

$stage = Join-Path $Out 'Windows'
if (-not (Test-Path -LiteralPath $stage)) { throw "UAT reported success but $stage does not exist" }
$files = Get-ChildItem -LiteralPath $stage -Recurse -File
$sizeMB = [math]::Round(($files | Measure-Object Length -Sum).Sum / 1MB, 1)
Write-Host "PACKAGE OK in $minutes min: $stage ($sizeMB MB, $($files.Count) files)"
Get-ChildItem -LiteralPath $stage -Filter '*.exe' | ForEach-Object { Write-Host "  exe: $($_.FullName)" }

if ($ZipName) {
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = Join-Path $Out "$ZipName.zip"
    if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
    $stream = [IO.File]::Open($zip, [IO.FileMode]::CreateNew)
    $archive = New-Object IO.Compression.ZipArchive($stream, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($f in $files) {
            # One top folder inside the zip, so extracting never scatters files.
            $entry = $ZipName + '/' + $f.FullName.Substring($stage.Length + 1).Replace('\', '/')
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $f.FullName, $entry, [IO.Compression.CompressionLevel]::Optimal)
        }
    }
    finally { $archive.Dispose(); $stream.Dispose() }
    $zipBytes = (Get-Item -LiteralPath $zip).Length
    $zipMB = [math]::Round($zipBytes / 1MB, 1)
    Write-Host "ZIP: $zip ($zipMB MB)"
    if ($zipBytes -ge 1000000000) { Write-Host 'ZIP TOO BIG: the jam limit is under 1 GB.'; exit 2 }
    elseif ($zipBytes -ge 900000000) { Write-Host 'WARNING: zip is within 10% of the 1 GB limit.' }
}
exit 0
