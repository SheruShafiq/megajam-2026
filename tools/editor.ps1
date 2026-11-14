<#
.SYNOPSIS
  Build, start, stop or restart the Unreal editor for a project, unattended.

.DESCRIPTION
  Tool script prepared before the jam (Official Rules 7h). It holds no game content.

  Live Coding patches the running editor but leaves the project's DLL on disk stale, so after a
  live-coding session the editor target needs a real build before the next launch or package.

    .\tools\editor.ps1 -Project <uproject> -Action build      build the editor target (editor must be closed)
    .\tools\editor.ps1 -Project <uproject> -Action start      launch the editor and wait for its MCP server
    .\tools\editor.ps1 -Project <uproject> -Action stop       ask the editor to exit (discarding unsaved changes
                                                              only with -DiscardUnsaved), then wait for it
    .\tools\editor.ps1 -Project <uproject> -Action restart    stop, build, start

  "start" waits until http://127.0.0.1:<Port>/mcp answers, which needs bAutoStartServer=True in
  the project's Config/DefaultEditorPerProjectUserSettings.ini.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Project,
    [Parameter(Mandatory = $true)][ValidateSet('build', 'start', 'stop', 'restart')][string]$Action,
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.9',
    [int]$Port = 0,
    [int]$StartTimeoutSeconds = 900,
    [switch]$DiscardUnsaved
)

$ErrorActionPreference = 'Stop'
$Project = (Resolve-Path -LiteralPath $Project).Path
$name = [IO.Path]::GetFileNameWithoutExtension($Project)
$tools = $PSScriptRoot
if ($Port -eq 0) {
    # The project's own setting decides the port; the engine default is 8000.
    $Port = 8000
    $ini = Join-Path (Split-Path -Parent $Project) 'Config\DefaultEditorPerProjectUserSettings.ini'
    if ((Test-Path -LiteralPath $ini) -and ((Get-Content -LiteralPath $ini -Raw) -match 'ServerPortNumber=(\d+)')) { $Port = [int]$Matches[1] }
}
$env:UE_MCP_URL = "http://127.0.0.1:$Port/mcp"   # so the uemcp.py calls below talk to this project's editor

function Get-Editor {
    # this checkout's editor only: a lane's checkout has a project of the same name (Nov 14: its runs blocked every build here)
    $checkout = Split-Path -Leaf (Split-Path -Parent (Split-Path -Parent (Resolve-Path $Project).Path))
    @(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe'" | Where-Object { ($_.CommandLine.Replace('\', '/')) -like "*$checkout/*$name.uproject*" })
}

function Test-Mcp {
    $client = New-Object Net.Sockets.TcpClient
    try { $client.Connect('127.0.0.1', $Port); return $client.Connected } catch { return $false } finally { $client.Dispose() }
}

function Stop-Editor {
    if ((Get-Editor).Count -eq 0) { Write-Host 'editor: not running'; return }
    $json = if ($DiscardUnsaved) { '{\"bDiscardUnsavedChanges\": true}' } else { '{}' }
    cmd /c "python `"$(Join-Path $tools 'uemcp.py')`" ready $name >nul 2>nul"
    if ($LASTEXITCODE -eq 0 -or $LASTEXITCODE -eq 5) {
        cmd /c "python `"$(Join-Path $tools 'uemcp.py')`" tool EditorToolset.EditorAppToolset.ExitEditor `"$json`" 2>&1" | Out-Host
    }
    elseif ($DiscardUnsaved) {
        # The editor's MCP server is not answering (for example its port was taken at startup): end the process.
        Write-Host 'editor: MCP not answering; ending the process'
        Get-Editor | ForEach-Object { Stop-Process -Id $_.ProcessId -Force }
    }
    else { throw "The editor's MCP server is not answering, so it cannot be asked to exit. Close it by hand, or rerun with -DiscardUnsaved to end the process." }
    $deadline = (Get-Date).AddSeconds(120)
    while ((Get-Editor).Count -gt 0 -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 500 }
    if ((Get-Editor).Count -gt 0) { throw 'The editor did not exit (unsaved changes? rerun with -DiscardUnsaved, or save first).' }
    # The Live Coding console outlives the editor by a moment and blocks UnrealBuildTool while it does.
    # Only this project's console counts: another session's probe editor has one of its own, which stays.
    while (@(Get-CimInstance Win32_Process -Filter "Name = 'LiveCodingConsole.exe'" -ErrorAction SilentlyContinue |
            Where-Object { $_.CommandLine -match "-ProjectName=`"$name`"" }).Count -gt 0 -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 500 }
    Write-Host 'editor: stopped'
}

function Build-Editor {
    if ((Get-Editor).Count -gt 0) { throw 'Close the editor before building its target (it locks the project DLL).' }
    $started = Get-Date
    $build = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
    $log = Join-Path $env:TEMP "editor-build-$name.log"
    foreach ($attempt in 1..4) {
        # -NoHotReloadFromIDE: the build tool's "Live Coding is active" guard is keyed on the engine's editor
        # executable, not on the project, so any other editor on this engine (a second session's probe project)
        # blocked every build here (Nov 12). This project's own editor is closed by now, so the guard has nothing
        # left to protect.
        $proc = Start-Process -FilePath $build -ArgumentList "${name}Editor Win64 Development -Project=`"$Project`" -WaitMutex -NoHotReload -NoHotReloadFromIDE" `
            -NoNewWindow -Wait -PassThru -RedirectStandardOutput $log -RedirectStandardError "$log.err"
        # A Live Coding session that is still closing makes UnrealBuildTool refuse; wait and try again.
        if ($proc.ExitCode -eq 0 -or -not (Select-String -LiteralPath $log -Pattern 'Live Coding is active' -Quiet)) { break }
        Write-Host "build: Live Coding still closing, retry $attempt"
        Start-Sleep -Seconds 5
    }
    $seconds = [math]::Round(((Get-Date) - $started).TotalSeconds)
    if ($proc.ExitCode -ne 0) {
        Write-Host "BUILD FAILED (exit $($proc.ExitCode)) after $seconds s. Errors:"
        Select-String -LiteralPath $log -Pattern 'error ' | Select-Object -First 30 | ForEach-Object { $_.Line }
        exit $proc.ExitCode
    }
    Write-Host "build: OK in $seconds s ($(Get-Content -LiteralPath $log | Select-Object -Last 1))"
}

function Start-Editor {
    if ((Get-Editor).Count -gt 0) { Write-Host 'editor: already running'; return }
    $started = Get-Date
    Start-Process -FilePath (Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList "`"$Project`"" | Out-Null
    $deadline = $started.AddSeconds($StartTimeoutSeconds)
    # The server answers before the editor is usable (tools are refused while the map loads), and another
    # program may hold the port for a moment, so ask the server itself: right project, and accepting calls.
    $ready = $false
    while (-not $ready -and (Get-Date) -lt $deadline) {
        if ((Get-Editor).Count -eq 0 -and ((Get-Date) - $started).TotalSeconds -gt 20) { throw 'The editor process exited during startup.' }
        Start-Sleep -Seconds 2
        if (Test-Mcp) {
            cmd /c "python `"$(Join-Path $tools 'uemcp.py')`" ready $name >nul 2>nul"
            $ready = ($LASTEXITCODE -eq 0)
        }
    }
    if (-not $ready) { throw "The editor never became ready for tool calls within $StartTimeoutSeconds s." }
    Write-Host "editor: ready for tool calls after $([math]::Round(((Get-Date) - $started).TotalSeconds)) s"
}

switch ($Action) {
    'build' { Build-Editor }
    'start' { Start-Editor }
    'stop' { Stop-Editor }
    'restart' { Stop-Editor; Build-Editor; Start-Editor }
}
