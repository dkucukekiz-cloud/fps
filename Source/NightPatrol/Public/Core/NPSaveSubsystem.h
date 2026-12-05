// Save subsystem: multiple slots, auto save, slot metadata.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Core/NPSaveGame.h"
#include "NPSaveSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNPOnSaveCompleted, const FString&, SlotName, bool, bSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNPOnLoadCompleted, const FString&, SlotName, bool, bSuccess);

/**
 * Owns save / load for the whole game.
 *  - Manual slots: NP_Slot_1 .. NP_Slot_5
 *  - Auto save slot: NP_Autosave
 *  - Every slot has a small metadata object (slot name + "_Meta") so the menu does not need to
 *    load full saves to show the slot list.
 * Gameplay systems register as INPSaveDataProvider and are asked for their state on every save.
 */
UCLASS()
class NIGHTPATROL_API UNPSaveSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	static const FString AutoSaveSlotName;
	static const FString MetaSlotSuffix;
	static constexpr int32 MaxManualSlots = 5;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject: accumulates play time while the game is in the Playing state.
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual bool IsTickableWhenPaused() const override { return false; }

	/** Name of a manual slot (1-based index). */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Save")
	static FString MakeManualSlotName(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Save")
	bool SaveGameToSlot(const FString& SlotName);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Save")
	bool LoadGameFromSlot(const FString& SlotName);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Save")
	bool DeleteSlot(const FString& SlotName);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Save")
	bool DoesSlotExist(const FString& SlotName) const;

	/** Auto save slot first, then the manual slots. Empty slots are returned with bIsValid = false. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Save")
	TArray<FNPSaveSlotInfo> GetAllSlots() const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Save")
	FString GetCurrentSlotName() const { return CurrentSlotName; }

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Save")
	void SetCurrentSlotName(const FString& SlotName) { CurrentSlotName = SlotName; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Save")
	float GetPlayTimeSeconds() const { return PlayTimeSeconds; }

	/** Starts the repeating auto save. Only saves while the game flow state is Playing. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Save")
	void StartAutoSave(float IntervalSeconds = 300.0f);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Save")
	void StopAutoSave();

	/** The most recently saved or loaded game. Never null after initialisation. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Save")
	UNPSaveGame* GetActiveSaveGame() const { return ActiveSaveGame; }

	/** Registers a system that owns persistent state. The object must implement INPSaveDataProvider. */
	void RegisterSaveDataProvider(UObject* Provider);
	void UnregisterSaveDataProvider(UObject* Provider);

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Save")
	FNPOnSaveCompleted OnSaveCompleted;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Save")
	FNPOnLoadCompleted OnLoadCompleted;

private:
	void OnAutoSaveTimer();
	FString MakeMetaSlotName(const FString& SlotName) const;
	bool WriteSlotMeta(const FString& SlotName, const UNPSaveGame* SaveGame);
	FNPSaveSlotInfo ReadSlotMeta(const FString& SlotName) const;

	UPROPERTY(Transient)
	TObjectPtr<UNPSaveGame> ActiveSaveGame;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UObject>> SaveDataProviders;

	FString CurrentSlotName;
	float PlayTimeSeconds = 0.0f;
	FTimerHandle AutoSaveTimerHandle;
};
