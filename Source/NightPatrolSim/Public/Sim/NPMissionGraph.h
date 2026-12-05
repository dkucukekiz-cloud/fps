// Story missions, objectives and side activities.
// Pure data + state machine: no world access, no UObject. The game layer feeds events in
// ("an enemy was defeated", "the hero reached a location") and reads state back.
//
// The catalogue contains the 31 main story missions of the five act story described in
// Documentation/09_HikayeVeGorevler.md. Side activities are generated at runtime around the hero.

#pragma once

#include "CoreMinimal.h"
#include <string>
#include <vector>

#include "Sim/NPRandom.h"

#include "NPMissionGraph.generated.h"

UENUM(BlueprintType)
enum class ENPMissionKind : uint8
{
	Main UMETA(DisplayName = "Main Story"),
	Side UMETA(DisplayName = "Side Activity")
};

/** What the player has to do for an objective. Gameplay systems report events of these kinds. */
UENUM(BlueprintType)
enum class ENPObjectiveKind : uint8
{
	ReachLocation UMETA(DisplayName = "Reach Location"),
	Traversal UMETA(DisplayName = "Traversal"),
	DefeatEnemies UMETA(DisplayName = "Defeat Enemies"),
	DefeatBoss UMETA(DisplayName = "Defeat Boss"),
	Protect UMETA(DisplayName = "Protect"),
	Rescue UMETA(DisplayName = "Rescue"),
	Investigate UMETA(DisplayName = "Investigate"),
	Tail UMETA(DisplayName = "Tail"),
	Race UMETA(DisplayName = "Race"),
	Stealth UMETA(DisplayName = "Stealth"),
	Survive UMETA(DisplayName = "Survive"),
	Collect UMETA(DisplayName = "Collect"),
	Sabotage UMETA(DisplayName = "Sabotage"),
	Evacuate UMETA(DisplayName = "Evacuate"),
	Climb UMETA(DisplayName = "Climb"),
	Story UMETA(DisplayName = "Story Beat")
};

UENUM(BlueprintType)
enum class ENPMissionState : uint8
{
	Locked UMETA(DisplayName = "Locked"),
	Available UMETA(DisplayName = "Available"),
	Active UMETA(DisplayName = "Active"),
	Completed UMETA(DisplayName = "Completed")
};

/** The five bosses of the story. Maps 1:1 to the boss archetypes in NPAIDirector.h. */
UENUM(BlueprintType)
enum class ENPBossId : uint8
{
	None UMETA(DisplayName = "None"),
	Kaya UMETA(DisplayName = "Baron Kaya"),
	Kiska UMETA(DisplayName = "Dr. Kiska"),
	Akbaba UMETA(DisplayName = "Akbaba"),
	Golge UMETA(DisplayName = "Golge"),
	Mimar UMETA(DisplayName = "Mimar")
};

UENUM(BlueprintType)
enum class ENPSideActivityKind : uint8
{
	Crime UMETA(DisplayName = "Crime"),
	HostageRescue UMETA(DisplayName = "Hostage Rescue"),
	Tail UMETA(DisplayName = "Tail"),
	Stealth UMETA(DisplayName = "Stealth"),
	TimeTrial UMETA(DisplayName = "Time Trial"),
	Investigation UMETA(DisplayName = "Investigation"),
	Collectible UMETA(DisplayName = "Collectible"),
	CityEvent UMETA(DisplayName = "City Event")
};

/** One objective of a mission. Plain struct: text is not reflected. */
struct FNPMissionObjectiveDef
{
	int32 Id = 0;
	ENPObjectiveKind Kind = ENPObjectiveKind::Story;
	std::string Title;
	int32 RequiredCount = 1;
	bool bOptional = false;
};

/** One mission definition. Plain struct: the catalogue is static data. */
struct FNPMissionDef
{
	int32 Id = 0;
	/** Act number, 1..5. */
	int32 Act = 1;
	std::string Code;
	std::string Title;
	std::string Summary;
	ENPMissionKind Kind = ENPMissionKind::Main;
	std::vector<int32> Prerequisites;
	std::vector<FNPMissionObjectiveDef> Objectives;
	int32 RewardXP = 0;
	ENPBossId Boss = ENPBossId::None;
};

/** Everything that has to survive a save. The game save object mirrors these fields. */
struct FNPMissionProgress
{
	std::vector<int32> CompletedMissionIds;
	int32 ActiveMissionId = 0;
	/** Progress of the active mission's objectives, aligned with FNPMissionDef::Objectives. */
	std::vector<int32> ActiveObjectiveCounts;
	int32 SideActivitiesResolved = 0;
	int32 SideActivitiesSucceeded = 0;
	int32 CollectiblesFound = 0;
};

/**
 * Runtime state of the story. One main mission can be active at a time.
 * All methods are deterministic.
 */
class NIGHTPATROLSIM_API FNPMissionTracker
{
public:
	FNPMissionTracker();

	/** Back to a new game. */
	void Reset();

	static const std::vector<FNPMissionDef>& GetMainMissions();
	static const FNPMissionDef* FindMission(int32 MissionId);
	/** Last mission of every act: { 6, 13, 19, 25, 31 }. */
	static const std::vector<int32>& GetActFinaleMissions();

	ENPMissionState GetMissionState(int32 MissionId) const;
	bool CanStartMission(int32 MissionId) const;
	bool StartMission(int32 MissionId);

	int32 GetActiveMissionId() const { return ActiveMissionId; }
	const FNPMissionDef* GetActiveMission() const;
	int32 GetObjectiveProgress(int32 ObjectiveId) const;
	bool IsObjectiveComplete(int32 ObjectiveId) const;
	/** True when every non-optional objective of the active mission is complete. */
	bool IsActiveMissionComplete() const;

	/** Advances one objective by id. Returns true when that call completed the objective. */
	bool ReportObjectiveProgress(int32 ObjectiveId, int32 Amount = 1);
	/** Advances every unfinished objective of the active mission that listens to Kind. Returns how many were advanced. */
	int32 ReportEvent(ENPObjectiveKind Kind, int32 Amount = 1);

	/** Completes the active mission and returns its XP reward (0 when it cannot be completed). */
	int32 CompleteActiveMission();
	/** Fails or abandons the active mission. The mission becomes available again. */
	void FailActiveMission();

	int32 GetCompletedMainMissionCount() const;
	int32 GetCompletedActCount() const;
	/** Act of the first unfinished main mission: 1..5, or 6 when the story is complete. */
	int32 GetCurrentAct() const;
	bool IsStoryComplete() const;

	FNPMissionProgress ExportProgress() const;
	void ImportProgress(const FNPMissionProgress& Progress);

private:
	bool IsCompleted(int32 MissionId) const;

	std::vector<int32> CompletedMissionIds; // sorted, unique
	int32 ActiveMissionId = 0;
	std::vector<int32> ActiveObjectiveCounts;
};

/** Tuning of the side activity spawner. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPSideActivityConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Side", meta = (ClampMin = "1"))
	int32 MaxActive = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Side", meta = (ClampMin = "1.0"))
	double SpawnIntervalSeconds = 45.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Side", meta = (ClampMin = "0.0"))
	double MinSpawnRadius = 8000.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Side", meta = (ClampMin = "0.0"))
	double MaxSpawnRadius = 30000.0;

	/** Activities farther than this from the hero are removed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Side", meta = (ClampMin = "0.0"))
	double DespawnRadius = 60000.0;

	/** Activities without a time limit are removed after this many seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Side", meta = (ClampMin = "1.0"))
	double MaxLifetimeSeconds = 600.0;

	/** Half extent of the playable world along X (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Side", meta = (ClampMin = "1.0"))
	double WorldHalfExtentX = 180000.0;

	/** Half extent of the playable world along Y (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Side", meta = (ClampMin = "1.0"))
	double WorldHalfExtentY = 180000.0;
};

/** One live side activity. */
struct FNPSideActivityInstance
{
	int32 InstanceId = 0;
	ENPSideActivityKind Kind = ENPSideActivityKind::Crime;
	FVector Location = FVector::ZeroVector;
	/** 0 = no time limit. */
	double TimeLimitSeconds = 0.0;
	double ElapsedSeconds = 0.0;
};

struct FNPSideActivityTickResult
{
	std::vector<int32> SpawnedIds;
	std::vector<int32> ExpiredIds;
};

/**
 * Spawns and retires side activities around the hero. Locations are chosen by a seeded generator,
 * so a given seed and hero path always produce the same activities.
 */
class NIGHTPATROLSIM_API FNPSideActivityDirector
{
public:
	FNPSideActivityDirector();

	void Reset();

	const FNPSideActivityConfig& GetConfig() const { return Config; }
	void SetConfig(const FNPSideActivityConfig& InConfig) { Config = InConfig; }

	FNPSideActivityTickResult Tick(double DeltaSeconds, const FVector& HeroPosition, FNPRandom& Random);

	/**
	 * Places one activity of a chosen kind at a chosen location (scripted events, mission design).
	 * Does not count against MaxActive. TimeLimitSeconds <= 0 uses the kind's default limit.
	 * Returns the instance id.
	 */
	int32 AddActivity(ENPSideActivityKind Kind, const FVector& Location, double TimeLimitSeconds = 0.0);

	/** Marks an activity as finished. Returns its XP reward (0 when the id is unknown or already resolved). */
	int32 Resolve(int32 InstanceId, bool bSucceeded);

	const std::vector<FNPSideActivityInstance>& GetActive() const { return Active; }
	const FNPSideActivityInstance* Find(int32 InstanceId) const;

	int32 GetResolvedCount() const { return ResolvedCount; }
	int32 GetSucceededCount() const { return SucceededCount; }
	int32 GetCollectiblesFound() const { return CollectiblesFound; }
	void ImportCounts(int32 InResolved, int32 InSucceeded, int32 InCollectibles);

	static const char* GetKindLabel(ENPSideActivityKind Kind);
	static int32 GetXP(ENPSideActivityKind Kind);
	static double GetTimeLimitSeconds(ENPSideActivityKind Kind);
	/** Relative spawn weight of each kind. */
	static double GetSpawnWeight(ENPSideActivityKind Kind);
	static ENPSideActivityKind PickKind(FNPRandom& Random);

private:
	FNPSideActivityConfig Config;
	std::vector<FNPSideActivityInstance> Active;
	int32 NextInstanceId = 1;
	double TimeSinceLastSpawn = 0.0;
	int32 ResolvedCount = 0;
	int32 SucceededCount = 0;
	int32 CollectiblesFound = 0;
};
