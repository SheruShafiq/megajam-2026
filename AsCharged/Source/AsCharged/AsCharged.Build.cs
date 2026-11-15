using System.IO;
using UnrealBuildTool;

public class AsCharged : ModuleRules
{
	public AsCharged(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Each file is compiled on its own. Merged ("unity") builds group files by count, so adding one file moved
		// the groups and names private to two files met in one (Nov 12: Lens, Section, SetCVar).
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"Niagara"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "RHI", "RenderCore", "AssetRegistry", "AnimationCore" });   // lettering; display modes and ray tracing support for the settings

		// NVIDIA's DLSS plugin is not in git. With its folder present the game can switch DLSS on; without it, it builds the same.
		bool bDLSS = Directory.Exists(Path.Combine(ModuleDirectory, "..", "..", "Plugins", "DLSS"));
		if (bDLSS) { PrivateDependencyModuleNames.Add("DLSSBlueprint"); }
		PublicDefinitions.Add("AC_WITH_DLSS=" + (bDLSS ? "1" : "0"));
		// Frame generation and low latency (NVIDIA Streamline), the same way: used when the folders are there.
		bool bDLSSG = Directory.Exists(Path.Combine(ModuleDirectory, "..", "..", "Plugins", "StreamlineDLSSG"));
		if (bDLSSG) { PrivateDependencyModuleNames.AddRange(new string[] { "StreamlineBlueprint", "StreamlineDLSSGBlueprint", "StreamlineReflexBlueprint" }); }
		PublicDefinitions.Add("AC_WITH_DLSSG=" + (bDLSSG ? "1" : "0"));

		PublicIncludePaths.AddRange(new string[] { "AsCharged" });
	}
}