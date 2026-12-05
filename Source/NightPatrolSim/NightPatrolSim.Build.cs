// NightPatrolSim - engine-independent gameplay simulation.
// This module contains pure C++ (no world access, no UObject ownership) so that the same
// sources are compiled by UnrealBuildTool and by the host test runner in Tests/HostSim.

using UnrealBuildTool;

public class NightPatrolSim : ModuleRules
{
	public NightPatrolSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject" // USTRUCT / UENUM reflection for tuning + layout data
		});
	}
}
