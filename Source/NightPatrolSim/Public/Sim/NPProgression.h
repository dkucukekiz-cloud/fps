// Hero progression: XP, levels, skill points, the skill tree and costume unlocks.
// Pure data + rules; the game layer persists the state through its save object.

#pragma once

#include "CoreMinimal.h"
#include <string>
#include <vector>

#include "NPProgression.generated.h"

UENUM(BlueprintType)
enum class ENPSkillBranch : uint8
{
	Health UMETA(DisplayName = "Health"),
	Web UMETA(DisplayName = "Web"),
	Traversal UMETA(DisplayName = "Traversal"),
	Combat UMETA(DisplayName = "Combat"),
	Focus UMETA(DisplayName = "Focus"),
	Special UMETA(DisplayName = "Special")
};

UENUM(BlueprintType)
enum class ENPCostumeUnlock : uint8
{
	Default UMETA(DisplayName = "Default"),
	MissionsCompleted UMETA(DisplayName = "Missions Completed"),
	Collectibles UMETA(DisplayName = "Collectibles"),
	HeroLevel UMETA(DisplayName = "Hero Level"),
	SkillsUnlocked UMETA(DisplayName = "Skills Unlocked")
};

/** One node of the skill tree. */
struct FNPSkillDef
{
	int32 Id = 0;
	ENPSkillBranch Branch = ENPSkillBranch::Health;
	std::string Code;
	std::string Name;
	std::string Description;
	int32 Tier = 1;
	int32 Cost = 1;
	/** 0 = no prerequisite. */
	int32 PrerequisiteId = 0;
};

struct FNPCostumeDef
{
	int32 Id = 0;
	std::string Code;
	std::string Name;
	ENPCostumeUnlock Unlock = ENPCostumeUnlock::Default;
	int32 UnlockValue = 0;
};

/** Gameplay values derived from the base hero plus every unlocked skill. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPHeroStats
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double MaxHealth = 100.0;

	/** Health regenerated per second after the regen delay. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double HealthRegenPerSecond = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double WebRangeScale = 1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double SwingSpeedScale = 1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double WebZipCooldownScale = 1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double FocusMax = 100.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double FocusGainScale = 1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double DodgeWindowScale = 1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double ComboDamageScale = 1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double FinisherDamageScale = 1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double StealthDamageScale = 1.0;

	/** Extra XP fraction granted by air tricks. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double AirTrickBonusXP = 0.0;

	/** Extra focus granted by a perfect dodge. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double PerfectDodgeFocusBonus = 0.0;

	/** Fraction of incoming damage ignored (0..0.8). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	double DamageReduction = 0.0;
};

/** Persistent progression state. The game save object mirrors these fields. */
struct FNPProgressionSave
{
	int32 Level = 1;
	int32 XP = 0;
	int32 SkillPoints = 0;
	std::vector<int32> UnlockedSkillIds;
	std::vector<int32> UnlockedCostumeIds;
	int32 EquippedCostumeId = 1;
	int32 Collectibles = 0;
};

class NIGHTPATROLSIM_API FNPHeroProgression
{
public:
	FNPHeroProgression();

	void Reset();

	static int32 GetMaxLevel() { return 40; }
	/** XP needed to advance from Level to Level + 1. */
	static int32 GetXPRequiredForLevel(int32 Level);
	/** Total XP needed to reach Level from level 1. */
	static int32 GetTotalXPForLevel(int32 Level);

	static const std::vector<FNPSkillDef>& GetSkillCatalog();
	static const FNPSkillDef* FindSkill(int32 SkillId);
	static const std::vector<FNPCostumeDef>& GetCostumeCatalog();
	static const FNPCostumeDef* FindCostume(int32 CostumeId);
	/** Sum of the costs of every skill: the number of points needed to unlock everything. */
	static int32 GetTotalSkillCost();
	/** Skill points granted for completing a story act. */
	static int32 GetActCompletionSkillPoints() { return 2; }

	/** Adds XP and applies every level up. Returns the number of levels gained. */
	int32 AddXP(int32 Amount);
	int32 GetLevel() const { return Level; }
	int32 GetXP() const { return XP; }
	/** XP needed for the next level (0 at max level). */
	int32 GetXPToNextLevel() const;
	int32 GetSkillPoints() const { return SkillPoints; }

	bool IsSkillUnlocked(int32 SkillId) const;
	bool CanUnlockSkill(int32 SkillId) const;
	bool UnlockSkill(int32 SkillId);
	int32 GetUnlockedSkillCount() const;

	/** Adds skill points that do not come from levelling (act completion, story rewards). */
	void GrantSkillPoints(int32 Amount);

	int32 GetCollectibles() const { return Collectibles; }
	void AddCollectibles(int32 Amount);

	bool IsCostumeUnlocked(int32 CostumeId) const;
	bool CanUnlockCostume(int32 CostumeId, int32 CompletedMissions) const;
	bool UnlockCostume(int32 CostumeId, int32 CompletedMissions);
	int32 GetEquippedCostumeId() const { return EquippedCostumeId; }
	bool EquipCostume(int32 CostumeId);

	/** Base stats plus the effect of every unlocked skill. */
	FNPHeroStats ComputeStats() const;

	FNPProgressionSave ExportSave() const;
	void ImportSave(const FNPProgressionSave& Save);

private:
	int32 Level = 1;
	int32 XP = 0;
	int32 SkillPoints = 0;
	std::vector<int32> UnlockedSkillIds;
	std::vector<int32> UnlockedCostumeIds;
	int32 EquippedCostumeId = 1;
	int32 Collectibles = 0;
};
