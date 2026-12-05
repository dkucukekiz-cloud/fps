// Game instance implementation.

#include "Core/NPGameInstance.h"
#include "Core/NPSaveSubsystem.h"
#include "Core/NPSettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "NightPatrol.h"

void UNPGameInstance::Init()
{
	Super::Init();

	if (UNPSettingsSubsystem* Settings = GetSettingsSubsystem())
	{
		Settings->LoadAndApplySettings();
	}

	UE_LOG(LogNightPatrol, Log, TEXT("NightPatrol game instance initialised."));
}

void UNPGameInstance::Shutdown()
{
	UE_LOG(LogNightPatrol, Log, TEXT("NightPatrol game instance shutting down."));
	Super::Shutdown();
}

UNPGameInstance* UNPGameInstance::Get(const UObject* WorldContextObject)
{
	return Cast<UNPGameInstance>(UGameplayStatics::GetGameInstance(WorldContextObject));
}

UNPSaveSubsystem* UNPGameInstance::GetSaveSubsystem() const
{
	return const_cast<UNPGameInstance*>(this)->GetSubsystem<UNPSaveSubsystem>();
}

UNPSettingsSubsystem* UNPGameInstance::GetSettingsSubsystem() const
{
	return const_cast<UNPGameInstance*>(this)->GetSubsystem<UNPSettingsSubsystem>();
}

void UNPGameInstance::SetGameFlowState(ENPGameFlowState NewState)
{
	if (NewState == GameFlowState)
	{
		return;
	}

	const ENPGameFlowState PreviousState = GameFlowState;
	GameFlowState = NewState;
	UE_LOG(LogNightPatrol, Log, TEXT("Game flow state %d -> %d"), static_cast<int32>(PreviousState), static_cast<int32>(NewState));
	OnGameFlowStateChanged.Broadcast(PreviousState, NewState);
}
