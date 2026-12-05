// NightPatrolWorld - the open world: city generation, time of day, weather, traffic, pedestrians.

using UnrealBuildTool;

public class NightPatrolWorld : ModuleRules
{
	public NightPatrolWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"NightPatrol",
			"NightPatrolSim"
		});
	}
}
