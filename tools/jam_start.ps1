<#
.SYNOPSIS
  The first minutes of the jam in one command: create the empty project, build it, open the
  editor, and make the first commit of the contest period.

.DESCRIPTION
  Tool script prepared before the jam (Official Rules 7h). It holds no game content, and it cannot
  run early: tools/new_project.ps1 refuses before 2026-11-12 00:00 ET. A rehearsal needs -PreJamTest
  and a -Root outside this repo, and makes no commit.

    .\tools\jam_start.ps1 -Name MyGame

  Steps: new_project.ps1 (empty C++ project in <repo>\<Name>) -> editor.ps1 build -> editor.ps1 start
  (waits until the editor's MCP server accepts tool calls) -> git add/commit the new project ->
  git push if a remote exists (skip with -NoPush).
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Name,
    [string]$Root,
    [switch]$PreJamTest,
    [switch]$NoPush
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
if (-not $Root) { $Root = $repo }
$started = Get-Date

$create = @{ Name = $Name; Root = $Root }
if ($PreJamTest) { $create.PreJamTest = $true }
& (Join-Path $PSScriptRoot 'new_project.ps1') @create
$project = Join-Path $Root "$Name\$Name.uproject"

& (Join-Path $PSScriptRoot 'editor.ps1') -Project $project -Action build
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& (Join-Path $PSScriptRoot 'editor.ps1') -Project $project -Action start
if ($LASTEXITCODE) { exit $LASTEXITCODE }

if ($PreJamTest) {
    Write-Host "REHEARSAL OK in $([math]::Round(((Get-Date) - $started).TotalSeconds)) s (no commit; delete $Root\$Name when done)"
    exit 0
}

# The first commit of the contest period: scaffolding only.
$stamp = [System.TimeZoneInfo]::ConvertTimeBySystemTimeZoneId([DateTime]::UtcNow, 'Eastern Standard Time').ToString('yyyy-MM-dd HH:mm')
git -C $repo add -- $Name
git -C $repo commit -q -m "Jam start: empty $Name project" `
    -m "Created at $stamp ET by tools/new_project.ps1, inside the contest period. Scaffolding only: no gameplay, levels or assets yet." `
    -m "Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>"
if (-not $NoPush -and (git -C $repo remote)) { git -C $repo push -q }
Write-Host "JAM START OK in $([math]::Round(((Get-Date) - $started).TotalSeconds)) s: $project is open and committed ($stamp ET)"
