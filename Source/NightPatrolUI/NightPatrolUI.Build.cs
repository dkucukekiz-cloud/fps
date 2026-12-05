// NightPatrolUI - HUD, menus, map and other widgets.

using UnrealBuildTool;

public class NightPatrolUI : ModuleRules
{
	public NightPatrolUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"UMG",
			"NightPatrol",
			"NightPatrolSim",
			"NightPatrolHero",
			"NightPatrolMissions",
			"NightPatrolWorld"
		});
	}
}
