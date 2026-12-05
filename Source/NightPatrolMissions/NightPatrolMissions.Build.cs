// NightPatrolMissions - story, missions, objectives, side activities, boss encounters.

using UnrealBuildTool;

public class NightPatrolMissions : ModuleRules
{
	public NightPatrolMissions(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"NightPatrol",
			"NightPatrolSim",
			"NightPatrolHero"
		});
	}
}
