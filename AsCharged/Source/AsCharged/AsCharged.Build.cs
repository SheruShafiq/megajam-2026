using System.IO;
using UnrealBuildTool;

public class AsCharged : ModuleRules
{
	public AsCharged(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });   // the HUD picks a cut and a tracking of the engine font

		// NVIDIA's DLSS plugin is not in git. With its folder present the game can switch DLSS on; without it, it builds the same.
		bool bDLSS = Directory.Exists(Path.Combine(ModuleDirectory, "..", "..", "Plugins", "DLSS"));
		if (bDLSS) { PrivateDependencyModuleNames.Add("DLSSBlueprint"); }
		PublicDefinitions.Add("AC_WITH_DLSS=" + (bDLSS ? "1" : "0"));

		PublicIncludePaths.AddRange(new string[] { "AsCharged" });
	}
}