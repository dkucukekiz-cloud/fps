// Mission subsystem. See NPMissionSubsystem.h.

#include "NPMissionSubsystem.h"
#include "Core/NPGameInstance.h"
#include "Core/NPSaveGame.h"
#include "Core/NPSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NPProgressionSubsystem.h"
#include "NightPatrol.h"

void UNPMissionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Tracker.Reset();
	SideActivities.Reset();
	Random = FNPRandom(static_cast<uint64>(FDateTime::UtcNow().GetTicks()));

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNPSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UNPSaveSubsystem>())
		{
			SaveSubsystem->RegisterSaveDataProvider(this);
		}
	}
}

void UNPMissionSubsystem::Deinitialize()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNPSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UNPSaveSubsystem>())
		{
			SaveSubsystem->UnregisterSaveDataProvider(this);
		}
	}
	Super::Deinitialize();
}

TStatId UNPMissionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNPMissionSubsystem, STATGROUP_Tickables);
}

void UNPMissionSubsystem::Tick(float DeltaTime)
{
	if (!bSpawnSideActivities)
	{
		return;
	}
	const UGameInstance* GameInstance = GetGameInstance();
	const UNPGameInstance* NPGameInstance = Cast<UNPGameInstance>(GameInstance);
	if (GameInstance == nullptr || NPGameInstance == nullptr || NPGameInstance->GetGameFlowState() != ENPGameFlowState::Playing)
	{
		return;
	}
	UWorld* World = GameInstance->GetWorld();
	const APawn* Hero = (World != nullptr) ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (Hero == nullptr)
	{
		return;
	}

	const FNPSideActivityTickResult Result = SideActivities.Tick(static_cast<double>(DeltaTime), Hero->GetActorLocation(), Random);
	for (int32 InstanceId : Result.SpawnedIds)
	{
		if (const FNPSideActivityInstance* Instance = SideActivities.Find(InstanceId))
		{
			OnSideActivitySpawned.Broadcast(InstanceId, Instance->Kind, Instance->Location);
		}
	}
}

bool UNPMissionSubsystem::StartMission(int32 MissionId)
{
	if (!Tracker.StartMission(MissionId))
	{
		return false;
	}
	OnMissionStarted.Broadcast(MissionId);
	BroadcastActiveObjectives();
	return true;
}

bool UNPMissionSubsystem::ReportObjectiveProgress(int32 ObjectiveId, int32 Amount)
{
	const bool bCompleted = Tracker.ReportObjectiveProgress(ObjectiveId, Amount);
	const FNPMissionDef* Mission = Tracker.GetActiveMission();
	if (Mission != nullptr)
	{
		for (const FNPMissionObjectiveDef& Objective : Mission->Objectives)
		{
			if (Objective.Id == ObjectiveId)
			{
				OnObjectiveUpdated.Broadcast(ObjectiveId, Tracker.GetObjectiveProgress(ObjectiveId), Objective.RequiredCount);
				break;
			}
		}
	}
	return bCompleted;
}

int32 UNPMissionSubsystem::ReportEvent(ENPObjectiveKind Kind, int32 Amount)
{
	const int32 Advanced = Tracker.ReportEvent(Kind, Amount);
	if (Advanced > 0)
	{
		BroadcastActiveObjectives();
	}
	return Advanced;
}

void UNPMissionSubsystem::BroadcastActiveObjectives()
{
	const FNPMissionDef* Mission = Tracker.GetActiveMission();
	if (Mission == nullptr)
	{
		return;
	}
	for (const FNPMissionObjectiveDef& Objective : Mission->Objectives)
	{
		OnObjectiveUpdated.Broadcast(Objective.Id, Tracker.GetObjectiveProgress(Objective.Id), Objective.RequiredCount);
	}
}

bool UNPMissionSubsystem::CompleteActiveMission()
{
	const int32 MissionId = Tracker.GetActiveMissionId();
	const int32 RewardXP = Tracker.CompleteActiveMission();
	if (RewardXP <= 0)
	{
		return false;
	}
	GrantRewards(MissionId, RewardXP);
	OnMissionCompleted.Broadcast(MissionId, RewardXP);
	return true;
}

void UNPMissionSubsystem::GrantRewards(int32 MissionId, int32 RewardXP)
{
	UGameInstance* GameInstance = GetGameInstance();
	UNPProgressionSubsystem* Progression = (GameInstance != nullptr) ? GameInstance->GetSubsystem<UNPProgressionSubsystem>() : nullptr;
	if (Progression == nullptr)
	{
		return;
	}

	Progression->AddXP(RewardXP);
	Progression->SetCompletedMissionCount(Tracker.GetCompletedMainMissionCount());

	// Finishing an act (except the last one, which is the end of the story) grants extra skill points.
	const std::vector<int32>& Finales = FNPMissionTracker::GetActFinaleMissions();
	for (size_t Index = 0; Index + 1 < Finales.size(); ++Index)
	{
		if (Finales[Index] == MissionId)
		{
			Progression->GrantSkillPoints(FNPHeroProgression::GetActCompletionSkillPoints());
			break;
		}
	}
}

void UNPMissionSubsystem::FailActiveMission()
{
	const int32 MissionId = Tracker.GetActiveMissionId();
	if (MissionId == 0)
	{
		return;
	}
	Tracker.FailActiveMission();
	OnMissionFailed.Broadcast(MissionId);
}

FString UNPMissionSubsystem::GetActiveMissionTitle() const
{
	const FNPMissionDef* Mission = Tracker.GetActiveMission();
	return (Mission != nullptr) ? FString(UTF8_TO_TCHAR(Mission->Title.c_str())) : FString();
}

FString UNPMissionSubsystem::GetObjectiveTitle(int32 ObjectiveId) const
{
	const FNPMissionDef* Mission = Tracker.GetActiveMission();
	if (Mission != nullptr)
	{
		for (const FNPMissionObjectiveDef& Objective : Mission->Objectives)
		{
			if (Objective.Id == ObjectiveId)
			{
				return FString(UTF8_TO_TCHAR(Objective.Title.c_str()));
			}
		}
	}
	return FString();
}

TArray<int32> UNPMissionSubsystem::GetActiveObjectiveIds() const
{
	TArray<int32> Ids;
	if (const FNPMissionDef* Mission = Tracker.GetActiveMission())
	{
		for (const FNPMissionObjectiveDef& Objective : Mission->Objectives)
		{
			Ids.Add(Objective.Id);
		}
	}
	return Ids;
}

int32 UNPMissionSubsystem::GetObjectiveRequiredCount(int32 ObjectiveId) const
{
	const FNPMissionDef* Mission = Tracker.GetActiveMission();
	if (Mission != nullptr)
	{
		for (const FNPMissionObjectiveDef& Objective : Mission->Objectives)
		{
			if (Objective.Id == ObjectiveId)
			{
				return Objective.RequiredCount;
			}
		}
	}
	return 0;
}

int32 UNPMissionSubsystem::SpawnSideActivity(ENPSideActivityKind Kind, FVector Location, double TimeLimitSeconds)
{
	const int32 InstanceId = SideActivities.AddActivity(Kind, Location, TimeLimitSeconds);
	OnSideActivitySpawned.Broadcast(InstanceId, Kind, Location);
	return InstanceId;
}

int32 UNPMissionSubsystem::ResolveSideActivity(int32 InstanceId, bool bSucceeded)
{
	const FNPSideActivityInstance* Instance = SideActivities.Find(InstanceId);
	if (Instance == nullptr)
	{
		return 0;
	}
	const bool bIsCollectible = (Instance->Kind == ENPSideActivityKind::Collectible);

	const int32 RewardXP = SideActivities.Resolve(InstanceId, bSucceeded);
	if (bSucceeded && RewardXP > 0)
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UNPProgressionSubsystem* Progression = GameInstance->GetSubsystem<UNPProgressionSubsystem>())
			{
				Progression->AddXP(RewardXP);
				if (bIsCollectible)
				{
					Progression->AddCollectibles(1);
				}
			}
		}
	}
	OnSideActivityResolved.Broadcast(InstanceId, bSucceeded, RewardXP);
	return RewardXP;
}

void UNPMissionSubsystem::WriteToSaveGame(UNPSaveGame* SaveGame)
{
	if (SaveGame == nullptr)
	{
		return;
	}
	const FNPMissionProgress Progress = Tracker.ExportProgress();
	SaveGame->CurrentChapter = Tracker.GetCurrentAct();
	SaveGame->ActiveMissionId = Progress.ActiveMissionId;
	SaveGame->CompletedMissionIds.Reset();
	for (int32 MissionId : Progress.CompletedMissionIds)
	{
		SaveGame->CompletedMissionIds.Add(MissionId);
	}
	SaveGame->ActiveObjectiveCounts.Reset();
	for (int32 Count : Progress.ActiveObjectiveCounts)
	{
		SaveGame->ActiveObjectiveCounts.Add(Count);
	}
	SaveGame->SideActivitiesResolved = SideActivities.GetResolvedCount();
	SaveGame->SideActivitiesSucceeded = SideActivities.GetSucceededCount();
}

void UNPMissionSubsystem::ReadFromSaveGame(const UNPSaveGame* SaveGame)
{
	if (SaveGame == nullptr)
	{
		return;
	}
	FNPMissionProgress Progress;
	Progress.ActiveMissionId = SaveGame->ActiveMissionId;
	Progress.CompletedMissionIds.assign(SaveGame->CompletedMissionIds.GetData(), SaveGame->CompletedMissionIds.GetData() + SaveGame->CompletedMissionIds.Num());
	Progress.ActiveObjectiveCounts.assign(SaveGame->ActiveObjectiveCounts.GetData(), SaveGame->ActiveObjectiveCounts.GetData() + SaveGame->ActiveObjectiveCounts.Num());
	Tracker.ImportProgress(Progress);
	SideActivities.ImportCounts(SaveGame->SideActivitiesResolved, SaveGame->SideActivitiesSucceeded, SaveGame->Collectibles);

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNPProgressionSubsystem* Progression = GameInstance->GetSubsystem<UNPProgressionSubsystem>())
		{
			Progression->SetCompletedMissionCount(Tracker.GetCompletedMainMissionCount());
		}
	}
	BroadcastActiveObjectives();
}
