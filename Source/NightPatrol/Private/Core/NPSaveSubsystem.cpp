// Save subsystem implementation.

#include "Core/NPSaveSubsystem.h"
#include "Core/NPGameInstance.h"
#include "Core/NPSaveDataProvider.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "NightPatrol.h"
#include "TimerManager.h"

const FString UNPSaveSubsystem::AutoSaveSlotName = TEXT("NP_Autosave");
const FString UNPSaveSubsystem::MetaSlotSuffix = TEXT("_Meta");

void UNPSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ActiveSaveGame = Cast<UNPSaveGame>(UGameplayStatics::CreateSaveGameObject(UNPSaveGame::StaticClass()));
}

void UNPSaveSubsystem::Deinitialize()
{
	StopAutoSave();
	SaveDataProviders.Empty();
	ActiveSaveGame = nullptr;
	Super::Deinitialize();
}

void UNPSaveSubsystem::Tick(float DeltaTime)
{
	const UNPGameInstance* GameInstance = Cast<UNPGameInstance>(GetGameInstance());
	if (GameInstance != nullptr && GameInstance->GetGameFlowState() == ENPGameFlowState::Playing)
	{
		PlayTimeSeconds += DeltaTime;
	}
}

TStatId UNPSaveSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNPSaveSubsystem, STATGROUP_Tickables);
}

FString UNPSaveSubsystem::MakeManualSlotName(int32 SlotIndex)
{
	return FString::Printf(TEXT("NP_Slot_%d"), SlotIndex);
}

FString UNPSaveSubsystem::MakeMetaSlotName(const FString& SlotName) const
{
	return SlotName + MetaSlotSuffix;
}

void UNPSaveSubsystem::RegisterSaveDataProvider(UObject* Provider)
{
	if (Provider == nullptr || Cast<INPSaveDataProvider>(Provider) == nullptr)
	{
		UE_LOG(LogNightPatrol, Warning, TEXT("RegisterSaveDataProvider: object does not implement INPSaveDataProvider."));
		return;
	}
	SaveDataProviders.AddUnique(Provider);
}

void UNPSaveSubsystem::UnregisterSaveDataProvider(UObject* Provider)
{
	SaveDataProviders.Remove(Provider);
}

bool UNPSaveSubsystem::SaveGameToSlot(const FString& SlotName)
{
	if (SlotName.IsEmpty())
	{
		UE_LOG(LogNightPatrol, Warning, TEXT("SaveGameToSlot called with an empty slot name."));
		OnSaveCompleted.Broadcast(SlotName, false);
		return false;
	}

	// Always build a fresh object so that data removed by a provider cannot leak into the new save.
	UNPSaveGame* SaveObject = Cast<UNPSaveGame>(UGameplayStatics::CreateSaveGameObject(UNPSaveGame::StaticClass()));
	if (SaveObject == nullptr)
	{
		UE_LOG(LogNightPatrol, Error, TEXT("SaveGameToSlot: could not create the save object."));
		OnSaveCompleted.Broadcast(SlotName, false);
		return false;
	}

	SaveObject->SaveVersion = UNPSaveGame::CurrentVersion;
	SaveObject->SlotName = SlotName;
	SaveObject->SavedAtUtc = FDateTime::UtcNow();
	SaveObject->PlayTimeSeconds = PlayTimeSeconds;

	for (const TWeakObjectPtr<UObject>& WeakProvider : SaveDataProviders)
	{
		UObject* ProviderObject = WeakProvider.Get();
		if (INPSaveDataProvider* Provider = Cast<INPSaveDataProvider>(ProviderObject))
		{
			Provider->WriteToSaveGame(SaveObject);
		}
	}

	const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveObject, SlotName, 0);
	const bool bMetaSaved = bSaved && WriteSlotMeta(SlotName, SaveObject);
	const bool bSuccess = bSaved && bMetaSaved;

	if (bSuccess)
	{
		ActiveSaveGame = SaveObject;
		UE_LOG(LogNightPatrol, Log, TEXT("Saved game to slot '%s' (%.1f s played)."), *SlotName, PlayTimeSeconds);
	}
	else
	{
		UE_LOG(LogNightPatrol, Error, TEXT("Failed to save game to slot '%s'."), *SlotName);
	}

	OnSaveCompleted.Broadcast(SlotName, bSuccess);
	return bSuccess;
}

bool UNPSaveSubsystem::LoadGameFromSlot(const FString& SlotName)
{
	if (SlotName.IsEmpty() || !UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		UE_LOG(LogNightPatrol, Warning, TEXT("LoadGameFromSlot: slot '%s' does not exist."), *SlotName);
		OnLoadCompleted.Broadcast(SlotName, false);
		return false;
	}

	UNPSaveGame* LoadedGame = Cast<UNPSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (LoadedGame == nullptr)
	{
		UE_LOG(LogNightPatrol, Error, TEXT("LoadGameFromSlot: slot '%s' could not be read."), *SlotName);
		OnLoadCompleted.Broadcast(SlotName, false);
		return false;
	}

	if (LoadedGame->SaveVersion > UNPSaveGame::CurrentVersion)
	{
		UE_LOG(LogNightPatrol, Warning, TEXT("Slot '%s' was written by a newer game version (%d > %d). Unknown fields are ignored."),
			*SlotName, LoadedGame->SaveVersion, UNPSaveGame::CurrentVersion);
	}

	ActiveSaveGame = LoadedGame;
	CurrentSlotName = SlotName;
	PlayTimeSeconds = LoadedGame->PlayTimeSeconds;

	for (const TWeakObjectPtr<UObject>& WeakProvider : SaveDataProviders)
	{
		UObject* ProviderObject = WeakProvider.Get();
		if (INPSaveDataProvider* Provider = Cast<INPSaveDataProvider>(ProviderObject))
		{
			Provider->ReadFromSaveGame(LoadedGame);
		}
	}

	UE_LOG(LogNightPatrol, Log, TEXT("Loaded game from slot '%s'."), *SlotName);
	OnLoadCompleted.Broadcast(SlotName, true);
	return true;
}

bool UNPSaveSubsystem::DeleteSlot(const FString& SlotName)
{
	if (SlotName.IsEmpty() || !UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		return false;
	}

	const FString MetaSlot = MakeMetaSlotName(SlotName);
	if (UGameplayStatics::DoesSaveGameExist(MetaSlot, 0))
	{
		UGameplayStatics::DeleteGameInSlot(MetaSlot, 0);
	}
	const bool bDeleted = UGameplayStatics::DeleteGameInSlot(SlotName, 0);

	if (bDeleted && CurrentSlotName == SlotName)
	{
		CurrentSlotName.Reset();
	}
	return bDeleted;
}

bool UNPSaveSubsystem::DoesSlotExist(const FString& SlotName) const
{
	return !SlotName.IsEmpty() && UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

TArray<FNPSaveSlotInfo> UNPSaveSubsystem::GetAllSlots() const
{
	TArray<FNPSaveSlotInfo> Slots;
	Slots.Reserve(MaxManualSlots + 1);
	Slots.Add(ReadSlotMeta(AutoSaveSlotName));
	for (int32 SlotIndex = 1; SlotIndex <= MaxManualSlots; ++SlotIndex)
	{
		Slots.Add(ReadSlotMeta(MakeManualSlotName(SlotIndex)));
	}
	return Slots;
}

void UNPSaveSubsystem::StartAutoSave(float IntervalSeconds)
{
	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance == nullptr || IntervalSeconds <= 0.0f)
	{
		return;
	}

	GameInstance->GetTimerManager().SetTimer(AutoSaveTimerHandle, this, &UNPSaveSubsystem::OnAutoSaveTimer, IntervalSeconds, true);
	UE_LOG(LogNightPatrol, Log, TEXT("Auto save every %.0f s."), IntervalSeconds);
}

void UNPSaveSubsystem::StopAutoSave()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameInstance->GetTimerManager().ClearTimer(AutoSaveTimerHandle);
	}
}

void UNPSaveSubsystem::OnAutoSaveTimer()
{
	const UNPGameInstance* GameInstance = Cast<UNPGameInstance>(GetGameInstance());
	if (GameInstance == nullptr || GameInstance->GetGameFlowState() != ENPGameFlowState::Playing)
	{
		return;
	}
	if (CurrentSlotName.IsEmpty())
	{
		// The player has not chosen or created a slot yet; nothing to auto save into.
		return;
	}
	SaveGameToSlot(AutoSaveSlotName);
}

bool UNPSaveSubsystem::WriteSlotMeta(const FString& SlotName, const UNPSaveGame* SaveGame)
{
	UNPSaveSlotMeta* Meta = Cast<UNPSaveSlotMeta>(UGameplayStatics::CreateSaveGameObject(UNPSaveSlotMeta::StaticClass()));
	if (Meta == nullptr || SaveGame == nullptr)
	{
		return false;
	}

	Meta->SlotName = SlotName;
	Meta->DisplayName = (SlotName == AutoSaveSlotName) ? TEXT("Auto Save") : SlotName;
	Meta->SavedAtUtc = SaveGame->SavedAtUtc;
	Meta->PlayTimeSeconds = SaveGame->PlayTimeSeconds;
	Meta->SaveVersion = SaveGame->SaveVersion;
	Meta->CurrentChapter = SaveGame->CurrentChapter;
	Meta->CurrentMissionId = FName(*FString::FromInt(SaveGame->ActiveMissionId));
	Meta->bIsAutoSave = (SlotName == AutoSaveSlotName);

	return UGameplayStatics::SaveGameToSlot(Meta, MakeMetaSlotName(SlotName), 0);
}

FNPSaveSlotInfo UNPSaveSubsystem::ReadSlotMeta(const FString& SlotName) const
{
	FNPSaveSlotInfo Info;
	Info.SlotName = SlotName;
	Info.bIsAutoSave = (SlotName == AutoSaveSlotName);

	const FString MetaSlot = MakeMetaSlotName(SlotName);
	if (!UGameplayStatics::DoesSaveGameExist(MetaSlot, 0))
	{
		return Info;
	}

	const UNPSaveSlotMeta* Meta = Cast<UNPSaveSlotMeta>(UGameplayStatics::LoadGameFromSlot(MetaSlot, 0));
	if (Meta == nullptr)
	{
		return Info;
	}

	Info.bIsValid = true;
	Info.DisplayName = Meta->DisplayName;
	Info.SavedAtUtc = Meta->SavedAtUtc;
	Info.PlayTimeSeconds = Meta->PlayTimeSeconds;
	Info.CurrentChapter = Meta->CurrentChapter;
	Info.CurrentMissionId = Meta->CurrentMissionId;
	return Info;
}
