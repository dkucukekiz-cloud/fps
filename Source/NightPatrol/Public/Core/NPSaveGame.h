// Save game objects.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/NPTypes.h"
#include "NPSaveGame.generated.h"

/**
 * The gameplay save. Feature subsystems fill their own sections through INPSaveDataProvider, so
 * this class stays a stable container that only grows when a new persistent system is added.
 */
UCLASS()
class NIGHTPATROL_API UNPSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Bumped whenever the meaning of a field changes. Used to migrate old saves. */
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Meta")
	int32 SaveVersion = CurrentVersion;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Meta")
	FString SlotName;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Meta")
	FDateTime SavedAtUtc;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Meta")
	float PlayTimeSeconds = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|World")
	bool bHasPlayerTransform = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|World")
	FVector PlayerLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|World")
	FRotator PlayerRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|World")
	FRotator PlayerControlRotation = FRotator::ZeroRotator;

	/** Time of day in hours (0-24). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|World", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float TimeOfDayHours = 21.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|World")
	ENPWeatherType Weather = ENPWeatherType::Clear;

	// --- Story (written by UNPMissionSubsystem) --------------------------------------------------

	/** Act of the first unfinished mission (1..5, 6 = story complete). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	int32 CurrentChapter = 0;

	/** Main mission in progress (0 = none). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	int32 ActiveMissionId = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	TArray<int32> CompletedMissionIds;

	/** Progress of the active mission's objectives, aligned with its objective list. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	TArray<int32> ActiveObjectiveCounts;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	int32 SideActivitiesResolved = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	int32 SideActivitiesSucceeded = 0;

	// --- Hero progression (written by UNPProgressionSubsystem) -----------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	int32 HeroLevel = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	int32 HeroXP = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	int32 SkillPoints = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	TArray<int32> UnlockedSkillIds;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	TArray<int32> UnlockedCostumeIds;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	int32 EquippedCostumeId = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	int32 Collectibles = 0;

	// --- Map -------------------------------------------------------------------------------------

	/** Ids of discovered districts and points of interest (map fog of war). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Map")
	TArray<FName> DiscoveredIds;
};

/** Small metadata object stored next to every save so that the slot list loads quickly. */
UCLASS()
class NIGHTPATROL_API UNPSaveSlotMeta : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FString SlotName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FString DisplayName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FDateTime SavedAtUtc;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	float PlayTimeSeconds = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 SaveVersion = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 CurrentChapter = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FName CurrentMissionId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	bool bIsAutoSave = false;
};

/** Settings storage. Separate from gameplay saves so that settings survive deleting all slots. */
UCLASS()
class NIGHTPATROL_API UNPSettingsSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Settings")
	FNPSettings Settings;
};

/** Slot description shown in the load / save menu. */
USTRUCT(BlueprintType)
struct NIGHTPATROL_API FNPSaveSlotInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FString SlotName;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FDateTime SavedAtUtc;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	float PlayTimeSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 CurrentChapter = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FName CurrentMissionId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	bool bIsAutoSave = false;

	/** False when the slot is empty. */
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	bool bIsValid = false;
};
