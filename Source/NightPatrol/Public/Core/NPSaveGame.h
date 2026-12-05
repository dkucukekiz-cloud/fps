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

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	int32 CurrentChapter = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	FName CurrentMissionId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Story")
	TMap<FName, ENPMissionProgressState> MissionStates;

	/** Generic counters owned by feature subsystems (skill levels, statistics, currency). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	TMap<FName, int32> ProgressCounters;

	/** Ids of collected items. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	TArray<FName> CollectedIds;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	TArray<FName> UnlockedCostumes;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	FName EquippedCostumeId = NAME_None;

	/** Ids of discovered districts and points of interest (map fog of war). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	TArray<FName> DiscoveredIds;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Save|Progress")
	TArray<FName> CompletedActivityIds;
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
