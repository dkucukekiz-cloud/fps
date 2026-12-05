// Editor target: Unreal Editor, Play-In-Editor and commandlets (cook, automation tests).

using UnrealBuildTool;
using System.Collections.Generic;

public class NightPatrolEditorTarget : TargetRules
{
	public NightPatrolEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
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
