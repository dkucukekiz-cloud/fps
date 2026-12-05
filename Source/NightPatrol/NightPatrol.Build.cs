// NightPatrol - shared core: types, game instance, save system, settings.
// This module is the lowest layer of the game code: feature modules depend on it, it depends on none of them.

using UnrealBuildTool;

public class NightPatrol : ModuleRules
{
	public NightPatrol(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"RHI",
			"RenderCore"
		});
	}
}
