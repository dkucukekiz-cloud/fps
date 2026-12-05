// Game target: the standalone game (Development / Shipping builds).

using UnrealBuildTool;
using System.Collections.Generic;

public class NightPatrolTarget : TargetRules
{
	public NightPatrolTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;

		ExtraModuleNames.AddRange(new string[]
		{
			"NightPatrol",
			"NightPatrolSim",
			"NightPatrolHero",
			"NightPatrolWorld",
			"NightPatrolAI",
			"NightPatrolMissions",
			"NightPatrolAudio",
			"NightPatrolUI",
			"NightPatrolGame"
		});
	}
}
