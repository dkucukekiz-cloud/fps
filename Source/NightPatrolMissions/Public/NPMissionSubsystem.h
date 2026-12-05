// Story missions, objectives and side activities as a game instance subsystem.
// The rules live in NightPatrolSim (FNPMissionTracker, FNPSideActivityDirector); this subsystem
// owns the state for the session, exposes it to Blueprint, grants rewards through the progression
// subsystem and persists everything through the save system.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Core/NPSaveDataProvider.h"
#include "Sim/NPMissionGraph.h"

#include "NPMissionSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnMissionStarted, int32, MissionId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNPOnObjectiveUpdated, int32, ObjectiveId, int32, Progress, int32, Required);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNPOnMissionCompleted, int32, MissionId, int32, RewardXP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnMissionFailed, int32, MissionId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNPOnSideActivitySpawned, int32, InstanceId, ENPSideActivityKind, Kind, FVector, Location);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNPOnSideActivityResolved, int32, InstanceId, bool, bSucceeded, int32, RewardXP);

UCLASS()
class NIGHTPATROLMISSIONS_API UNPMissionSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public INPSaveDataProvider
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject: spawns and retires side activities around the hero.
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual bool IsTickableWhenPaused() const override { return false; }

	// --- Story ----------------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Missions")
	bool StartMission(int32 MissionId);

	/** Advances one objective by id. Returns true when that call completed the objective. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Missions")
	bool ReportObjectiveProgress(int32 ObjectiveId, int32 Amount = 1);

	/** Advances every objective of the active mission that listens to this kind of event. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Missions")
	int32 ReportEvent(ENPObjectiveKind Kind, int32 Amount = 1);

	/** Completes the active mission when all required objectives are done. Returns true on success. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Missions")
	bool CompleteActiveMission();

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Missions")
	void FailActiveMission();

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	int32 GetActiveMissionId() const { return Tracker.GetActiveMissionId(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	FString GetActiveMissionTitle() const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	FString GetObjectiveTitle(int32 ObjectiveId) const;

	/** Ids of the active mission's objectives, in order. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	TArray<int32> GetActiveObjectiveIds() const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	int32 GetObjectiveProgress(int32 ObjectiveId) const { return Tracker.GetObjectiveProgress(ObjectiveId); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	int32 GetObjectiveRequiredCount(int32 ObjectiveId) const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	bool IsObjectiveComplete(int32 ObjectiveId) const { return Tracker.IsObjectiveComplete(ObjectiveId); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	bool IsActiveMissionReadyToComplete() const { return Tracker.IsActiveMissionComplete(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	int32 GetCurrentAct() const { return Tracker.GetCurrentAct(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	bool IsStoryComplete() const { return Tracker.IsStoryComplete(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	int32 GetCompletedMissionCount() const { return Tracker.GetCompletedMainMissionCount(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Missions")
	int32 GetTotalMissionCount() const { return static_cast<int32>(FNPMissionTracker::GetMainMissions().size()); }

	// --- Side activities ------------------------------------------------------------------------

	/** Places a side activity at a chosen location. Returns its instance id (0 on failure). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Side")
	int32 SpawnSideActivity(ENPSideActivityKind Kind, FVector Location, double TimeLimitSeconds = 0.0);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Side")
	int32 ResolveSideActivity(int32 InstanceId, bool bSucceeded);

	const std::vector<FNPSideActivityInstance>& GetActiveSideActivities() const { return SideActivities.GetActive(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Side")
	int32 GetSideActivitiesSucceeded() const { return SideActivities.GetSucceededCount(); }

	/** Turns the automatic spawner around the hero on or off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Side")
	bool bSpawnSideActivities = true;

	// --- INPSaveDataProvider --------------------------------------------------------------------

	virtual void WriteToSaveGame(UNPSaveGame* SaveGame) override;
	virtual void ReadFromSaveGame(const UNPSaveGame* SaveGame) override;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Missions")
	FNPOnMissionStarted OnMissionStarted;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Missions")
	FNPOnObjectiveUpdated OnObjectiveUpdated;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Missions")
	FNPOnMissionCompleted OnMissionCompleted;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Missions")
	FNPOnMissionFailed OnMissionFailed;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Side")
	FNPOnSideActivitySpawned OnSideActivitySpawned;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Side")
	FNPOnSideActivityResolved OnSideActivityResolved;

private:
	void BroadcastActiveObjectives();
	void GrantRewards(int32 MissionId, int32 RewardXP);

	FNPMissionTracker Tracker;
	FNPSideActivityDirector SideActivities;
	FNPRandom Random;
};
