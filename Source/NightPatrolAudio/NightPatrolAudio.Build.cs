// NightPatrolAudio - adaptive music, ambience and sound effect playback.

using UnrealBuildTool;

public class NightPatrolAudio : ModuleRules
{
	public NightPatrolAudio(ReadOnlyTargetRules Target) : base(Target)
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
