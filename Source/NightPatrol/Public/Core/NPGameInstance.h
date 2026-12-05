// Game instance: owns the subsystems that live for the whole session and the global game flow state.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Core/NPTypes.h"
#include "NPGameInstance.generated.h"

class UNPSaveSubsystem;
class UNPSettingsSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNPOnGameFlowStateChanged, ENPGameFlowState, PreviousState, ENPGameFlowState, NewState);

/**
 * Project game instance. Set as GameInstanceClass in DefaultEngine.ini.
 * Feature modules talk to each other through the subsystems and delegates exposed here, not through
 * hard references, so that they can be developed and tested independently.
 */
UCLASS()
class NIGHTPATROL_API UNPGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	/** Convenience accessor. Returns nullptr outside a game world. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol", meta = (WorldContext = "WorldContextObject"))
	static UNPGameInstance* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "NightPatrol")
	UNPSaveSubsystem* GetSaveSubsystem() const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol")
	UNPSettingsSubsystem* GetSettingsSubsystem() const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Flow")
	ENPGameFlowState GetGameFlowState() const { return GameFlowState; }

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Flow")
	void SetGameFlowState(ENPGameFlowState NewState);

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Flow")
	FNPOnGameFlowStateChanged OnGameFlowStateChanged;

private:
	UPROPERTY(Transient)
	ENPGameFlowState GameFlowState = ENPGameFlowState::MainMenu;
};
