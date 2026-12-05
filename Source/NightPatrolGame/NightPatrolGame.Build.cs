// NightPatrolGame - top level game flow: game mode, player controller. Depends on the feature modules.

using UnrealBuildTool;

public class NightPatrolGame : ModuleRules
{
	public NightPatrolGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"NightPatrol",
			"NightPatrolHero",
			"NightPatrolAI",
			"NightPatrolAudio",
			"NightPatrolMissions",
			"NightPatrolUI",
			"NightPatrolWorld"
		});
	}
}
