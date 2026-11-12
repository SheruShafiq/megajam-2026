using UnrealBuildTool;
using System.Collections.Generic;

public class AsChargedEditorTarget : TargetRules
{
	public AsChargedEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("AsCharged");
		bValidateFormatStrings = false;   // NVIDIA's DLSS plugin (built for 5.8) prints enums with %d
	}
}