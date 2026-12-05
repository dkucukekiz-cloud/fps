// NightPatrolAI - enemies and bosses: perception, behaviour trees, squad coordination.

using UnrealBuildTool;

public class NightPatrolAI : ModuleRules
{
	public NightPatrolAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"AIModule",
			"NavigationSystem",
			"GameplayTasks",
			"NightPatrol",
			"NightPatrolSim",
			"NightPatrolHero",
			"NightPatrolMissions",
			"NightPatrolWorld"
		});
	}
}
