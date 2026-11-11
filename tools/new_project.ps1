<#
.SYNOPSIS
  Create a clean, empty C++ Unreal 5.9 project that is ready for agents: MCP on, nothing from a template.

.DESCRIPTION
  Tool script prepared before the jam (Official Rules 7h). It holds no game content: the project it
  writes is empty scaffolding (a module with no gameplay, engine and packaging settings, no levels,
  no assets). It refuses to run before the contest period unless -PreJamTest is given, and a
  pre-jam test must be written outside this repo and thrown away.

  Starting empty rather than from Epic's third-person template keeps the entry clear of rules 7(d)
  and 7(e) (not a template with minor changes) and keeps 260 MB of template content out of the zip.

    .\tools\new_project.ps1 -Name MyGame                 creates <repo>\MyGame\MyGame.uproject
    .\tools\editor.ps1 -Project <that> -Action build     then build
    .\tools\editor.ps1 -Project <that> -Action start     and open the editor
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][ValidatePattern('^[A-Za-z][A-Za-z0-9_]{1,30}$')][string]$Name,
    [string]$Root,
    [string]$ReferenceProject = 'C:\Users\Sheru\Documents\Unreal Projects\TestProject\TestProject.uproject',
    [int]$McpPort = 18059,
    [switch]$PreJamTest
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
if (-not $Root) { $Root = $repo }
$jamStart = [DateTime]::Parse('2026-11-12T05:00:00Z').ToUniversalTime()   # 00:00 ET
if ([DateTime]::UtcNow -lt $jamStart) {
    if (-not $PreJamTest) { throw "The contest period has not started (00:00 ET, Nov 12). The game's project may not exist yet. Use -PreJamTest for a throwaway rehearsal." }
    if ((Resolve-Path -LiteralPath $Root).Path.StartsWith($repo, [StringComparison]::OrdinalIgnoreCase)) { throw 'A pre-jam test project must be created outside the jam repo.' }
}

$dir = Join-Path $Root $Name
if (Test-Path -LiteralPath $dir) { throw "$dir already exists." }
# Use the same engine registration as a project this machine already opens with UE 5.9.
$engine = (Get-Content -LiteralPath $ReferenceProject -Raw | ConvertFrom-Json).EngineAssociation
New-Item -ItemType Directory -Force -Path "$dir\Source\$Name", "$dir\Config", "$dir\Content" | Out-Null

function Write-Text([string]$Path, [string]$Text) {
    [IO.File]::WriteAllText($Path, $Text.Replace("`r`n", "`n").Replace("`n", "`r`n"), (New-Object Text.UTF8Encoding($false)))
}

Write-Text "$dir\$Name.uproject" @"
{
	"FileVersion": 3,
	"EngineAssociation": "$engine",
	"Category": "",
	"Description": "",
	"Modules": [
		{
			"Name": "$Name",
			"Type": "Runtime",
			"LoadingPhase": "Default",
			"AdditionalDependencies": [
				"Engine"
			]
		}
	],
	"Plugins": [
		{
			"Name": "ModelingToolsEditorMode",
			"Enabled": true,
			"TargetAllowList": [
				"Editor"
			]
		},
		{
			"Name": "ModelContextProtocol",
			"Enabled": true,
			"TargetAllowList": [
				"Editor"
			]
		},
		{
			"Name": "AllToolsets",
			"Enabled": true,
			"TargetAllowList": [
				"Editor"
			]
		},
		{
			"Name": "AgentLook",
			"Enabled": true
		}
	]
}
"@

foreach ($kind in 'Game', 'Editor') {
    $suffix = if ($kind -eq 'Editor') { 'Editor' } else { '' }
    Write-Text "$dir\Source\$Name$suffix.Target.cs" @"
using UnrealBuildTool;
using System.Collections.Generic;

public class $Name${suffix}Target : TargetRules
{
	public $Name${suffix}Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.$kind;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("$Name");
	}
}
"@
}

Write-Text "$dir\Source\$Name\$Name.Build.cs" @"
using UnrealBuildTool;

public class $Name : ModuleRules
{
	public $Name(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] { "$Name" });
	}
}
"@

Write-Text "$dir\Source\$Name\$Name.h" @"
#pragma once

#include "CoreMinimal.h"

/** Main log category used across the project */
DECLARE_LOG_CATEGORY_EXTERN(Log$Name, Log, All);
"@

Write-Text "$dir\Source\$Name\$Name.cpp" @"
#include "$Name.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, $Name, "$Name");

DEFINE_LOG_CATEGORY(Log$Name)
"@

Write-Text "$dir\Config\DefaultEngine.ini" @"
[/Script/Engine.RendererSettings]
r.ReflectionMethod=1
r.GenerateMeshDistanceFields=True
r.DynamicGlobalIlluminationMethod=1
r.Lumen.TraceMeshSDFs=0
r.Shadow.Virtual.Enable=1
r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True
r.AllowStaticLighting=False
r.SkinCache.CompileShaders=True
r.RayTracing=True
r.RayTracing.RayTracingProxies.ProjectEnabled=True
r.Substrate=True
r.Substrate.ProjectGBufferFormat=0

[/Script/WindowsTargetPlatform.WindowsTargetSettings]
DefaultGraphicsRHI=DefaultGraphicsRHI_DX12
-D3D12TargetedShaderFormats=PCD3D_SM5
+D3D12TargetedShaderFormats=PCD3D_SM6
-D3D11TargetedShaderFormats=PCD3D_SM5
+D3D11TargetedShaderFormats=PCD3D_SM5
Compiler=Default

[/Script/HardwareTargeting.HardwareTargetingSettings]
TargetedHardwareClass=Desktop
AppliedTargetedHardwareClass=Desktop
DefaultGraphicsPerformance=Maximum
AppliedDefaultGraphicsPerformance=Maximum
"@

Write-Text "$dir\Config\DefaultGame.ini" @"
[/Script/EngineSettings.GeneralProjectSettings]
ProjectID=$([Guid]::NewGuid().ToString('N').ToUpper())
ProjectName=$Name

[/Script/UnrealEd.ProjectPackagingSettings]
BuildConfiguration=PPBC_Shipping
IncludePrerequisites=True
IncludeAppLocalPrerequisites=True
"@

# The editor's MCP server is off by default; this starts it with the editor. Its default port, 8000, is a
# common development port: on 2026-11-11 another program held it for a moment and the server silently
# failed to start. The project gets its own port, which .mcp.json must match.
Write-Text "$dir\Config\DefaultEditorPerProjectUserSettings.ini" @"
[/Script/ModelContextProtocol.ModelContextProtocolSettings]
bAutoStartServer=True
ServerPortNumber=$McpPort
"@

Write-Host "Created $dir\$Name.uproject (engine $engine); editor MCP port $McpPort (.mcp.json must point at it)"
Get-ChildItem -LiteralPath $dir -Recurse -File | ForEach-Object { '  ' + $_.FullName.Substring($dir.Length + 1) }
