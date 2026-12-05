// Host-side tests: story missions, objectives and side activities.

#include "CoreMinimal.h" // host shim

#include <set>
#include <vector>

#include "Sim/NPMissionGraph.h"
#include "Sim/NPRandom.h"

#include "test_framework.h"

namespace NPMissionTest
{
	/** Fills every objective of the active mission through the id based API. */
	void CompleteAllObjectives(FNPMissionTracker& Tracker, bool bIncludeOptional)
	{
		const FNPMissionDef* Mission = Tracker.GetActiveMission();
		if (Mission == nullptr)
		{
			return;
		}
		for (const FNPMissionObjectiveDef& Objective : Mission->Objectives)
		{
			if (Objective.bOptional && !bIncludeOptional)
			{
				continue;
			}
			Tracker.ReportObjectiveProgress(Objective.Id, Objective.RequiredCount);
		}
	}
}

NP_TEST(Missions_CatalogHas31MissionsInFiveActs)
{
	const std::vector<FNPMissionDef>& Missions = FNPMissionTracker::GetMainMissions();
	CHECK(Missions.size() == 31);

	int32 PerAct[6] = { 0, 0, 0, 0, 0, 0 };
	std::set<int32> Ids;
	for (const FNPMissionDef& Mission : Missions)
	{
		CHECK(Mission.Id >= 1 && Mission.Id <= 31);
		CHECK(Mission.Act >= 1 && Mission.Act <= 5);
		if (Mission.Act >= 1 && Mission.Act <= 5)
		{
			++PerAct[Mission.Act];
		}
		Ids.insert(Mission.Id);
	}
	CHECK(Ids.size() == 31);
	CHECK(PerAct[1] == 6);
	CHECK(PerAct[2] == 7);
	CHECK(PerAct[3] == 6);
	CHECK(PerAct[4] == 6);
	CHECK(PerAct[5] == 6);
}

NP_TEST(Missions_EveryMissionHasUniqueObjectives)
{
	std::set<int32> ObjectiveIds;
	for (const FNPMissionDef& Mission : FNPMissionTracker::GetMainMissions())
	{
		CHECK(!Mission.Objectives.empty());
		CHECK(!Mission.Title.empty());
		CHECK(!Mission.Code.empty());
		CHECK(Mission.RewardXP > 0);
		for (const FNPMissionObjectiveDef& Objective : Mission.Objectives)
		{
			CHECK(Objective.RequiredCount >= 1);
			CHECK(!Objective.Title.empty());
			CHECK(Objective.Id / 100 == Mission.Id);
			ObjectiveIds.insert(Objective.Id);
		}
	}
	CHECK(ObjectiveIds.size() > 31);
}

NP_TEST(Missions_PrerequisitesFormAChain)
{
	for (const FNPMissionDef& Mission : FNPMissionTracker::GetMainMissions())
	{
		if (Mission.Id == 1)
		{
			CHECK(Mission.Prerequisites.empty());
		}
		else
		{
			CHECK(Mission.Prerequisites.size() == 1);
			CHECK(Mission.Prerequisites[0] == Mission.Id - 1);
		}
	}
}

NP_TEST(Missions_FiveBossMissions)
{
	const int32 BossMissions[] = { 6, 12, 18, 24, 30 };
	std::set<int32> BossIds;
	for (int32 MissionId : BossMissions)
	{
		const FNPMissionDef* Mission = FNPMissionTracker::FindMission(MissionId);
		CHECK(Mission != nullptr);
		if (Mission != nullptr)
		{
			CHECK(Mission->Boss != ENPBossId::None);
			BossIds.insert(static_cast<int32>(Mission->Boss));

			bool bHasBossObjective = false;
			for (const FNPMissionObjectiveDef& Objective : Mission->Objectives)
			{
				if (Objective.Kind == ENPObjectiveKind::DefeatBoss)
				{
					bHasBossObjective = true;
				}
			}
			CHECK(bHasBossObjective);
		}
	}
	CHECK(BossIds.size() == 5);

	int32 BossMissionCount = 0;
	for (const FNPMissionDef& Mission : FNPMissionTracker::GetMainMissions())
	{
		if (Mission.Boss != ENPBossId::None)
		{
			++BossMissionCount;
		}
	}
	CHECK(BossMissionCount == 5);
}

NP_TEST(Missions_ActFinales)
{
	const std::vector<int32>& Finales = FNPMissionTracker::GetActFinaleMissions();
	CHECK(Finales.size() == 5);
	const int32 Expected[] = { 6, 13, 19, 25, 31 };
	for (size_t Index = 0; Index < Finales.size() && Index < 5; ++Index)
	{
		CHECK(Finales[Index] == Expected[Index]);
	}
}

NP_TEST(Missions_NewGameState)
{
	FNPMissionTracker Tracker;
	CHECK(Tracker.GetActiveMissionId() == 0);
	CHECK(Tracker.GetCompletedMainMissionCount() == 0);
	CHECK(Tracker.GetCurrentAct() == 1);
	CHECK(!Tracker.IsStoryComplete());
	CHECK(Tracker.GetMissionState(1) == ENPMissionState::Available);
	for (int32 MissionId = 2; MissionId <= 31; ++MissionId)
	{
		CHECK(Tracker.GetMissionState(MissionId) == ENPMissionState::Locked);
	}
	CHECK(Tracker.GetMissionState(999) == ENPMissionState::Locked);
}

NP_TEST(Missions_StartRequiresAvailableAndNoActiveMission)
{
	FNPMissionTracker Tracker;
	CHECK(!Tracker.StartMission(2));
	CHECK(!Tracker.StartMission(0));
	CHECK(Tracker.StartMission(1));
	CHECK(Tracker.GetActiveMissionId() == 1);
	CHECK(Tracker.GetMissionState(1) == ENPMissionState::Active);
	// Only one main mission at a time.
	CHECK(!Tracker.StartMission(1));
	CHECK(!Tracker.CanStartMission(2));
}

NP_TEST(Missions_ObjectivesAdvanceAndComplete)
{
	FNPMissionTracker Tracker;
	Tracker.StartMission(1);
	const FNPMissionDef* Mission = Tracker.GetActiveMission();
	CHECK(Mission != nullptr);

	// Mission 1: ReachLocation x2 + Traversal x3.
	CHECK(Tracker.GetObjectiveProgress(101) == 0);
	CHECK(!Tracker.IsObjectiveComplete(101));
	CHECK(Tracker.ReportObjectiveProgress(101, 1));
	CHECK(Tracker.IsObjectiveComplete(101));
	// Already complete: no further progress.
	CHECK(!Tracker.ReportObjectiveProgress(101, 1));
	CHECK(Tracker.GetObjectiveProgress(101) == 1);
	// Over-reporting completes the objective and is clamped to the required count.
	CHECK(Tracker.ReportObjectiveProgress(102, 10));
	CHECK(Tracker.GetObjectiveProgress(102) == 3);
	CHECK(Tracker.ReportObjectiveProgress(102, 1) == false);
	CHECK(Tracker.IsActiveMissionComplete() == false);
	CHECK(Tracker.ReportObjectiveProgress(103, 1));
	CHECK(Tracker.IsActiveMissionComplete());

	const int32 Reward = Tracker.CompleteActiveMission();
	CHECK(Reward == Mission->RewardXP);
	CHECK(Tracker.GetActiveMissionId() == 0);
	CHECK(Tracker.GetMissionState(1) == ENPMissionState::Completed);
	CHECK(Tracker.GetMissionState(2) == ENPMissionState::Available);
	CHECK(Tracker.GetCompletedMainMissionCount() == 1);
	// Nothing is active any more, so nothing can be reported.
	CHECK(Tracker.ReportEvent(ENPObjectiveKind::ReachLocation, 1) == 0);
	CHECK(Tracker.CompleteActiveMission() == 0);
}

NP_TEST(Missions_OptionalObjectiveDoesNotBlockCompletion)
{
	FNPMissionTracker Tracker;
	Tracker.StartMission(1);
	NPMissionTest::CompleteAllObjectives(Tracker, false);
	CHECK(Tracker.CompleteActiveMission() > 0);
	CHECK(Tracker.StartMission(2));
	// Mission 2 has an optional third objective.
	CHECK(!Tracker.IsActiveMissionComplete());
	Tracker.ReportObjectiveProgress(201, 1);
	Tracker.ReportObjectiveProgress(202, 6);
	CHECK(Tracker.IsActiveMissionComplete());
	CHECK(!Tracker.IsObjectiveComplete(203));
	CHECK(Tracker.CompleteActiveMission() > 0);
}

NP_TEST(Missions_ReportEventAdvancesEveryMatchingObjective)
{
	FNPMissionTracker Tracker;
	for (int32 MissionId = 1; MissionId <= 22; ++MissionId)
	{
		CHECK(Tracker.StartMission(MissionId));
		NPMissionTest::CompleteAllObjectives(Tracker, false);
		CHECK(Tracker.CompleteActiveMission() > 0);
	}
	CHECK(Tracker.StartMission(23));
	// Mission 23: Survive x5 and DefeatEnemies x15.
	CHECK(Tracker.ReportEvent(ENPObjectiveKind::DefeatEnemies, 5) == 1);
	CHECK(Tracker.GetObjectiveProgress(2302) == 5);
	CHECK(Tracker.ReportEvent(ENPObjectiveKind::Survive, 2) == 1);
	CHECK(Tracker.ReportEvent(ENPObjectiveKind::Rescue, 1) == 0);
	CHECK(Tracker.ReportEvent(ENPObjectiveKind::DefeatEnemies, 100) == 1);
	CHECK(Tracker.GetObjectiveProgress(2302) == 15);
	CHECK(Tracker.ReportEvent(ENPObjectiveKind::DefeatEnemies, 1) == 0);
	CHECK(Tracker.ReportEvent(ENPObjectiveKind::Survive, 3) == 1);
	CHECK(Tracker.IsActiveMissionComplete());
}

NP_TEST(Missions_FailReturnsMissionToAvailable)
{
	FNPMissionTracker Tracker;
	Tracker.StartMission(1);
	Tracker.ReportObjectiveProgress(101, 1);
	Tracker.FailActiveMission();
	CHECK(Tracker.GetActiveMissionId() == 0);
	CHECK(Tracker.GetMissionState(1) == ENPMissionState::Available);
	CHECK(Tracker.StartMission(1));
	// Progress was reset.
	CHECK(Tracker.GetObjectiveProgress(101) == 0);
}

NP_TEST(Missions_FullPlaythrough)
{
	FNPMissionTracker Tracker;
	int32 TotalXP = 0;
	for (int32 MissionId = 1; MissionId <= 31; ++MissionId)
	{
		CHECK(Tracker.GetCurrentAct() == FNPMissionTracker::FindMission(MissionId)->Act);
		CHECK(Tracker.StartMission(MissionId));
		NPMissionTest::CompleteAllObjectives(Tracker, false);
		CHECK(Tracker.IsActiveMissionComplete());
		const int32 Reward = Tracker.CompleteActiveMission();
		CHECK(Reward > 0);
		TotalXP += Reward;
	}
	CHECK(Tracker.IsStoryComplete());
	CHECK(Tracker.GetCurrentAct() == 6);
	CHECK(Tracker.GetCompletedMainMissionCount() == 31);
	CHECK(Tracker.GetCompletedActCount() == 5);
	CHECK(TotalXP > 30000);
	// Everything is completed, nothing can be started.
	CHECK(!Tracker.StartMission(31));
	CHECK(Tracker.GetMissionState(31) == ENPMissionState::Completed);
}

NP_TEST(Missions_ProgressRoundTrip)
{
	FNPMissionTracker Tracker;
	Tracker.StartMission(1);
	Tracker.ReportObjectiveProgress(101, 1);
	Tracker.ReportObjectiveProgress(102, 2);
	CHECK(Tracker.CompleteActiveMission() == 0); // objectives 102 and 103 are still open
	Tracker.ReportObjectiveProgress(102, 1);
	CHECK(Tracker.CompleteActiveMission() == 0); // objective 103 is still open
	Tracker.ReportObjectiveProgress(103, 1);
	CHECK(Tracker.CompleteActiveMission() > 0);
	CHECK(Tracker.StartMission(2));
	Tracker.ReportObjectiveProgress(202, 4);

	const FNPMissionProgress Saved = Tracker.ExportProgress();
	FNPMissionTracker Restored;
	Restored.ImportProgress(Saved);

	CHECK(Restored.GetCompletedMainMissionCount() == 1);
	CHECK(Restored.GetMissionState(1) == ENPMissionState::Completed);
	CHECK(Restored.GetActiveMissionId() == 2);
	CHECK(Restored.GetObjectiveProgress(202) == 4);
	CHECK(Restored.GetObjectiveProgress(201) == 0);

	// A corrupted save (active mission without its prerequisite) is repaired, not trusted.
	FNPMissionProgress Corrupted = Saved;
	Corrupted.CompletedMissionIds.clear();
	Corrupted.ActiveMissionId = 7;
	FNPMissionTracker Repaired;
	Repaired.ImportProgress(Corrupted);
	CHECK(Repaired.GetActiveMissionId() == 0);
	CHECK(Repaired.GetMissionState(7) == ENPMissionState::Locked);

	// Out-of-range objective counts are clamped.
	FNPMissionProgress Inflated = Saved;
	Inflated.ActiveObjectiveCounts.assign(Inflated.ActiveObjectiveCounts.size(), 9999);
	FNPMissionTracker Clamped;
	Clamped.ImportProgress(Inflated);
	CHECK(Clamped.GetObjectiveProgress(202) == 6);
}

NP_TEST(SideActivities_SpawnInsideWorldAndAtDistance)
{
	FNPSideActivityDirector Director;
	FNPRandom Random(1234);
	const FVector Hero(0.0, 0.0, 0.0);
	int32 TotalSpawned = 0;
	int32 MaxConcurrent = 0;
	for (int32 Step = 0; Step < 3600; ++Step)
	{
		const FNPSideActivityTickResult Result = Director.Tick(1.0, Hero, Random);
		TotalSpawned += static_cast<int32>(Result.SpawnedIds.size());
		MaxConcurrent = FMath::Max(MaxConcurrent, static_cast<int32>(Director.GetActive().size()));
	}
	const FNPSideActivityConfig& Config = Director.GetConfig();

	CHECK(TotalSpawned > 10);
	CHECK(MaxConcurrent <= Config.MaxActive);
	for (const FNPSideActivityInstance& Instance : Director.GetActive())
	{
		const double Distance = FMath::Sqrt(Instance.Location.X * Instance.Location.X + Instance.Location.Y * Instance.Location.Y);
		CHECK(Distance >= Config.MinSpawnRadius - 1.0);
		CHECK(Distance <= Config.MaxSpawnRadius + 1.0);
		CHECK(FMath::Abs(Instance.Location.X) <= Config.WorldHalfExtentX);
		CHECK(FMath::Abs(Instance.Location.Y) <= Config.WorldHalfExtentY);
	}
}

NP_TEST(SideActivities_ResolveAwardsXPAndCounts)
{
	FNPSideActivityDirector Director;
	FNPRandom Random(7);
	FNPSideActivityTickResult Result;
	for (int32 Step = 0; Step < 60 && Result.SpawnedIds.empty(); ++Step)
	{
		Result = Director.Tick(1.0, FVector::ZeroVector, Random);
	}
	CHECK(!Result.SpawnedIds.empty());
	if (!Result.SpawnedIds.empty())
	{
		const int32 InstanceId = Result.SpawnedIds[0];
		const FNPSideActivityInstance* Instance = Director.Find(InstanceId);
		CHECK(Instance != nullptr);
		const int32 ExpectedXP = FNPSideActivityDirector::GetXP(Instance->Kind);
		CHECK(Director.Resolve(InstanceId, true) == ExpectedXP);
		CHECK(Director.GetResolvedCount() == 1);
		CHECK(Director.GetSucceededCount() == 1);
		// Resolving twice does nothing.
		CHECK(Director.Resolve(InstanceId, true) == 0);
		CHECK(Director.Find(InstanceId) == nullptr);
	}
	CHECK(Director.Resolve(987654, true) == 0);
	CHECK(Director.GetResolvedCount() == 1);
}

NP_TEST(SideActivities_TimeOutAndDespawn)
{
	FNPSideActivityDirector Director;
	FNPRandom Random(99);

	// Time out: a timed activity is removed once its limit passes.
	FNPSideActivityTickResult Result;
	for (int32 Step = 0; Step < 60 && Result.SpawnedIds.empty(); ++Step)
	{
		Result = Director.Tick(1.0, FVector::ZeroVector, Random);
	}
	CHECK(!Result.SpawnedIds.empty());
	const int32 FirstId = Result.SpawnedIds[0];
	const FNPSideActivityInstance* First = Director.Find(FirstId);
	CHECK(First != nullptr);
	const double Limit = First->TimeLimitSeconds;
	const FVector FirstLocation = First->Location;
	bool bExpired = false;
	for (int32 Step = 0; Step < 400 && !bExpired; ++Step)
	{
		// Keep the hero on top of the activity so that only the timer can remove it.
		const FNPSideActivityTickResult TickResult = Director.Tick(1.0, FirstLocation, Random);
		for (int32 Id : TickResult.ExpiredIds)
		{
			if (Id == FirstId)
			{
				bExpired = true;
			}
		}
	}
	if (Limit > 0.0)
	{
		CHECK(bExpired);
	}

	// Despawn: moving the hero far away removes what is left.
	FNPSideActivityDirector Far;
	FNPRandom FarRandom(5);
	Far.Tick(Far.GetConfig().SpawnIntervalSeconds + 1.0, FVector::ZeroVector, FarRandom);
	CHECK(!Far.GetActive().empty());
	const FNPSideActivityTickResult FarResult = Far.Tick(1.0, FVector(500000.0, 500000.0, 0.0), FarRandom);
	CHECK(!FarResult.ExpiredIds.empty());
	CHECK(Far.GetActive().empty());
}

NP_TEST(SideActivities_PlacedActivities)
{
	FNPSideActivityDirector Director;
	FNPRandom Random(17);

	// No automatic spawning: only the placed activities exist.
	FNPSideActivityConfig Config = Director.GetConfig();
	Config.MaxActive = 0;
	Config.SpawnIntervalSeconds = 1.0e9;
	Director.SetConfig(Config);

	const FVector Location(1234.0, -5678.0, 90.0);
	const int32 First = Director.AddActivity(ENPSideActivityKind::HostageRescue, Location);
	const int32 Second = Director.AddActivity(ENPSideActivityKind::Collectible, Location, 30.0);
	CHECK(First > 0 && Second > First);
	CHECK(Director.GetActive().size() == 2);

	const FNPSideActivityInstance* Placed = Director.Find(First);
	CHECK(Placed != nullptr);
	if (Placed != nullptr)
	{
		CHECK(Placed->Kind == ENPSideActivityKind::HostageRescue);
		CHECK(Placed->Location == Location);
		// TimeLimitSeconds <= 0 uses the kind's default limit.
		CHECK_NEAR(Placed->TimeLimitSeconds, FNPSideActivityDirector::GetTimeLimitSeconds(ENPSideActivityKind::HostageRescue), 1.0e-9);
	}
	const FNPSideActivityInstance* Custom = Director.Find(Second);
	CHECK(Custom != nullptr);
	if (Custom != nullptr)
	{
		CHECK_NEAR(Custom->TimeLimitSeconds, 30.0, 1.0e-9);
	}

	// A collectible that is resolved successfully is counted.
	CHECK(Director.Resolve(Second, true) == FNPSideActivityDirector::GetXP(ENPSideActivityKind::Collectible));
	CHECK(Director.GetCollectiblesFound() == 1);
	CHECK(Director.GetActive().size() == 1);

	// An unknown id resolves to nothing.
	CHECK(Director.Resolve(Second, true) == 0);

	// Placed activities time out like spawned ones: 30 s is not enough for the 180 s hostage rescue.
	CHECK(Director.Tick(30.0, Location, Random).ExpiredIds.empty());
	const FNPSideActivityTickResult Result = Director.Tick(151.0, Location, Random);
	CHECK(Result.ExpiredIds.size() == 1);
	if (Result.ExpiredIds.size() == 1)
	{
		CHECK(Result.ExpiredIds[0] == First);
	}
	CHECK(Director.GetActive().empty());
	CHECK(Director.GetResolvedCount() == 1);
}

NP_TEST(SideActivities_Deterministic)
{
	auto Run = [](uint64 Seed) -> std::vector<int32>
	{
		FNPSideActivityDirector Director;
		FNPRandom Random(Seed);
		std::vector<int32> Spawned;
		for (int32 Step = 0; Step < 600; ++Step)
		{
			const FNPSideActivityTickResult Result = Director.Tick(1.0, FVector(1000.0, -2000.0, 0.0), Random);
			Spawned.insert(Spawned.end(), Result.SpawnedIds.begin(), Result.SpawnedIds.end());
		}
		return Spawned;
	};

	const std::vector<int32> First = Run(42);
	const std::vector<int32> Second = Run(42);
	const std::vector<int32> Third = Run(43);
	CHECK(First == Second);
	CHECK(First != Third);
}

NP_TEST(SideActivities_KindDistribution)
{
	FNPRandom Random(2026);
	int32 Counts[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
	const int32 Samples = 20000;
	for (int32 Index = 0; Index < Samples; ++Index)
	{
		++Counts[static_cast<int32>(FNPSideActivityDirector::PickKind(Random))];
	}

	double WeightSum = 0.0;
	for (int32 Kind = 0; Kind < 8; ++Kind)
	{
		const double Weight = FNPSideActivityDirector::GetSpawnWeight(static_cast<ENPSideActivityKind>(Kind));
		WeightSum += Weight;
		// Every kind appears and roughly matches its weight (loose bound: 40 % relative).
		const double Expected = Weight * Samples;
		CHECK(Counts[Kind] > 0);
		CHECK(std::fabs(static_cast<double>(Counts[Kind]) - Expected) <= 0.4 * Expected + 50.0);
		CHECK(FNPSideActivityDirector::GetXP(static_cast<ENPSideActivityKind>(Kind)) > 0);
	}
	CHECK_NEAR(WeightSum, 1.0, 1.0e-9);
	// Crime is the most common activity.
	CHECK(Counts[0] > Counts[1]);
}
