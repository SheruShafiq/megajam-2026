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

		PublicIncludePaths.AddRange(new string[] { "AsCharged" });
	}
}