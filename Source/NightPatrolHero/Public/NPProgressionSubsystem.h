// Hero progression as a game instance subsystem: XP, levels, skills, costumes.
// The rules live in NightPatrolSim (FNPHeroProgression); this subsystem owns the state for the
// session, exposes it to Blueprint and persists it through the save system.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/NPSaveDataProvider.h"
#include "Sim/NPProgression.h"

#include "NPProgressionSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNPOnHeroStatsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnHeroLevelUp, int32, NewLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnCostumeChanged, int32, CostumeId);

UCLASS()
class NIGHTPATROLHERO_API UNPProgressionSubsystem : public UGameInstanceSubsystem, public INPSaveDataProvider
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- XP and levels --------------------------------------------------------------------------

	/** Adds XP. Returns the number of levels gained. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Progression")
	int32 AddXP(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	int32 GetLevel() const { return Progression.GetLevel(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	int32 GetXP() const { return Progression.GetXP(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	int32 GetXPToNextLevel() const { return Progression.GetXPToNextLevel(); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	int32 GetSkillPoints() const { return Progression.GetSkillPoints(); }

	// --- Skills ---------------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Progression")
	bool UnlockSkill(int32 SkillId);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	bool IsSkillUnlocked(int32 SkillId) const { return Progression.IsSkillUnlocked(SkillId); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	int32 GetUnlockedSkillCount() const { return Progression.GetUnlockedSkillCount(); }

	/** Skill points that do not come from levelling (story acts). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Progression")
	void GrantSkillPoints(int32 Amount);

	// --- Costumes -------------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Progression")
	bool UnlockCostume(int32 CostumeId, int32 CompletedMissions);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Progression")
	bool EquipCostume(int32 CostumeId);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	bool IsCostumeUnlocked(int32 CostumeId) const { return Progression.IsCostumeUnlocked(CostumeId); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	int32 GetEquippedCostumeId() const { return Progression.GetEquippedCostumeId(); }

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Progression")
	void AddCollectibles(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	int32 GetCollectibles() const { return Progression.GetCollectibles(); }

	// --- Stats ----------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	FNPHeroStats GetStats() const { return CachedStats; }

	const FNPHeroStats& GetStatsRef() const { return CachedStats; }
	const FNPHeroProgression& GetProgression() const { return Progression; }

	/** Number of missions the player has completed; needed for costume unlocks. Set by the mission system. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Progression")
	void SetCompletedMissionCount(int32 Count) { CompletedMissionCount = FMath::Max(0, Count); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Progression")
	int32 GetCompletedMissionCount() const { return CompletedMissionCount; }

	// --- INPSaveDataProvider --------------------------------------------------------------------

	virtual void WriteToSaveGame(UNPSaveGame* SaveGame) override;
	virtual void ReadFromSaveGame(const UNPSaveGame* SaveGame) override;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Progression")
	FNPOnHeroStatsChanged OnStatsChanged;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Progression")
	FNPOnHeroLevelUp OnLevelUp;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Progression")
	FNPOnCostumeChanged OnCostumeChanged;

private:
	void RefreshStats();

	FNPHeroProgression Progression;
	FNPHeroStats CachedStats;
	int32 CompletedMissionCount = 0;
};
