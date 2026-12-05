// NightPatrolHero - the playable hero: character, camera, input, traversal (web swing), combat.

using UnrealBuildTool;

public class NightPatrolHero : ModuleRules
{
	public NightPatrolHero(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"NightPatrol",
			"NightPatrolSim"
		});
	}
}
