<#
.SYNOPSIS
  Port NVIDIA's DLSS 4.5 UE plugin package (built for UE 5.8) so it compiles and loads on UE 5.9.

.DESCRIPTION
  Tool script prepared before the jam (Official Rules 7h). It holds no game content and none of
  NVIDIA's source: it only applies small edits to a copy you extract yourself.

  Worked out on 2026-11-11 in a throwaway project (see DEVLOG.md, "NVIDIA DLSS 4.5 on UE 5.9").
  Result there: 24 modules compile on 5.9, DLSS-SR/Streamline/NIS load, NGX init succeeds on an
  RTX 4090, and DLSS upscaled 960x540 -> 1920x1080 in a render test.

  Steps this script does (idempotent; it says what it changed):
    1. printf-format fixes UE 5.9 rejects at compile time (int64 with %d -> %lld, enums cast).
    2. Restamps every .uplugin EngineVersion 5.8.0 -> 5.9.0 (otherwise unattended runs skip the plugin).
    3. Deletes the stale 5.8 compiled modules and Intermediate folders so UE 5.9 rebuilds from source.
       NVIDIA's runtime DLLs under Binaries/ThirdParty are kept.

  Still needed by hand in the game project:
    * Target.cs files (Game + Editor):  bValidateFormatStrings = false;   (the plugin has more %d-with-enum
      sites than this script fixes; the flag only skips a compile-time check)
    * Keep the project path SHORT (UBT stops on paths over 260 characters), e.g. D:\g\Game.
    * If an editor is open, build with  -NoHotReloadFromIDE  (UBT's Live Coding guard matches by exe path).
    * List the plugin in DEVLOG.md ("Tools used" / "Sourced assets": NVIDIA RTX SDK license) when it ships.
      The NVIDIA RTX SDK license allows shipping the DLLs in an app with "material additional functionality".

.PARAMETER PluginsDir
  The "Plugins" folder from NVIDIA's zip (contains DLSS, NIS, Streamline, StreamlineCore, ...),
  already copied into the project.

.NOTES
  Source package: DLSS 4.5 plugin 8.7.2 for UE 5.8, 2026.07.21_UE5.8_DLSS4.5Plugin_v8.7.2.zip (757 MB)
  https://developer.nvidia.com/downloads/assets/gameworks/downloads/secure/dlss/UE-DLSS-5.8/8.7.2/2026.07.21_UE5.8_DLSS4.5Plugin_v8.7.2.zip
  Listed on https://forums.developer.nvidia.com/t/nvidia-dlss-unreal-engine-plugin-archive/377564
  Newer packages may list 5.9 themselves: check that page first.
#>
param([Parameter(Mandatory = $true)][string]$PluginsDir)

$ErrorActionPreference = 'Stop'
if (-not (Test-Path (Join-Path $PluginsDir 'DLSS\DLSS.uplugin'))) { throw "No DLSS\DLSS.uplugin under $PluginsDir" }
$latin1 = [Text.Encoding]::GetEncoding(28591)   # byte-preserving, keeps BOMs and line endings as they are

# Read/write raw bytes so a BOM or non-ASCII character can never be altered (ReadAllText would strip a BOM).
function ReadRaw([string]$Path) { $latin1.GetString([IO.File]::ReadAllBytes($Path)) }
function WriteRaw([string]$Path, [string]$Text) { [IO.File]::WriteAllBytes($Path, $latin1.GetBytes($Text)) }

function Patch([string]$Rel, [string]$Old, [string]$New) {
    $p = Join-Path $PluginsDir $Rel
    if (-not (Test-Path $p)) { Write-Warning "missing: $Rel"; return }
    $t = ReadRaw $p
    if ($t.Contains($New) -and -not $t.Contains($Old)) { Write-Host "already patched: $Rel"; return }
    if (-not $t.Contains($Old)) { Write-Warning "pattern not found (newer package?): $Rel -> $Old"; return }
    WriteRaw $p ($t.Replace($Old, $New))
    Write-Host "patched: $Rel"
}

# 1. format strings
Patch 'DLSS\Source\DLSSBlueprint\Private\DLSSLibrary.cpp' 'enum value (%d)' 'enum value (%lld)'
Patch 'NIS\Source\NISBlueprint\Private\NISLibrary.cpp' 'enum value (%d)' 'enum value (%lld)'
$sl = 'StreamlineCore\Source\StreamlineBlueprint\Public\StreamlineLibrary.h'
Patch $sl 'enum value (%d)' 'enum value (%lld)'
Patch $sl 'enum bitflags (%d)' 'enum bitflags (%lld)'
Patch 'StreamlineCore\Source\StreamlineRHI\Private\StreamlineAPI.cpp' ', SupportedResult, ANSI_TO_TCHAR(' ', static_cast<int32>(SupportedResult), ANSI_TO_TCHAR('
Patch 'StreamlineCore\Source\StreamlineCore\Private\StreamlineDLSSG.cpp' 'getDLSSGStatusAsStr(State.status)), State.status);' 'getDLSSGStatusAsStr(State.status)), static_cast<int32>(State.status));'
Patch 'DLSS\Source\DLSS\Private\DLSSUpscaler.cpp' 'is not a valid Quality mode"), DLSSQualityMode);' 'is not a valid Quality mode"), static_cast<uint32>(DLSSQualityMode));'
Patch 'StreamlineCore\Source\StreamlineRHI\Public\StreamlineConversions.h' 'developer bug"), InResourceTag);' 'developer bug"), static_cast<uint32>(InResourceTag));'

# 2. engine version stamps
Get-ChildItem $PluginsDir -Recurse -Filter *.uplugin | ForEach-Object {
    $t = ReadRaw $_.FullName
    $n = [regex]::Replace($t, '("EngineVersion"\s*:\s*")5\.8\.0(")', '${1}5.9.0${2}')
    if ($n -ne $t) { WriteRaw $_.FullName $n; Write-Host "restamped 5.9.0: $($_.Name)" }
}

# 3. stale 5.8 build output (keep Binaries\ThirdParty)
Get-ChildItem $PluginsDir -Recurse -Directory -Filter Intermediate -ErrorAction SilentlyContinue | Remove-Item -Recurse -Force
Get-ChildItem $PluginsDir -Recurse -File -ErrorAction SilentlyContinue |
    Where-Object { $_.FullName -match '\\Binaries\\Win64\\' -and $_.Name -match '^UnrealEditor.*\.(dll|pdb|modules)$' } |
    Remove-Item -Force
Write-Host "Done. Remember: bValidateFormatStrings = false in the Target.cs files, short project path, -NoHotReloadFromIDE if an editor is open."
