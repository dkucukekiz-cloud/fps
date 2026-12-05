// Hero progression subsystem. See NPProgressionSubsystem.h.

#include "NPProgressionSubsystem.h"
#include "Core/NPGameInstance.h"
#include "Core/NPSaveGame.h"
#include "Core/NPSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "NightPatrol.h"

void UNPProgressionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Progression.Reset();
	RefreshStats();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNPSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UNPSaveSubsystem>())
		{
			SaveSubsystem->RegisterSaveDataProvider(this);
		}
	}
}

void UNPProgressionSubsystem::Deinitialize()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNPSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UNPSaveSubsystem>())
		{
			SaveSubsystem->UnregisterSaveDataProvider(this);
		}
	}
	Super::Deinitialize();
}

void UNPProgressionSubsystem::RefreshStats()
{
	CachedStats = Progression.ComputeStats();
	OnStatsChanged.Broadcast();
}

int32 UNPProgressionSubsystem::AddXP(int32 Amount)
{
	const int32 LevelsGained = Progression.AddXP(Amount);
	if (LevelsGained > 0)
	{
		OnLevelUp.Broadcast(Progression.GetLevel());
	}
	return LevelsGained;
}

bool UNPProgressionSubsystem::UnlockSkill(int32 SkillId)
{
	if (!Progression.UnlockSkill(SkillId))
	{
		return false;
	}
	RefreshStats();
	return true;
}

void UNPProgressionSubsystem::GrantSkillPoints(int32 Amount)
{
	Progression.GrantSkillPoints(Amount);
}

bool UNPProgressionSubsystem::UnlockCostume(int32 CostumeId, int32 CompletedMissions)
{
	return Progression.UnlockCostume(CostumeId, CompletedMissions);
}

bool UNPProgressionSubsystem::EquipCostume(int32 CostumeId)
{
	if (!Progression.EquipCostume(CostumeId))
	{
		return false;
	}
	OnCostumeChanged.Broadcast(CostumeId);
	return true;
}

void UNPProgressionSubsystem::AddCollectibles(int32 Amount)
{
	Progression.AddCollectibles(Amount);
}

void UNPProgressionSubsystem::WriteToSaveGame(UNPSaveGame* SaveGame)
{
	if (SaveGame == nullptr)
	{
		return;
	}
	const FNPProgressionSave Save = Progression.ExportSave();
	SaveGame->HeroLevel = Save.Level;
	SaveGame->HeroXP = Save.XP;
	SaveGame->SkillPoints = Save.SkillPoints;
	SaveGame->UnlockedSkillIds.Reset();
	for (int32 SkillId : Save.UnlockedSkillIds)
	{
		SaveGame->UnlockedSkillIds.Add(SkillId);
	}
	SaveGame->UnlockedCostumeIds.Reset();
	for (int32 CostumeId : Save.UnlockedCostumeIds)
	{
		SaveGame->UnlockedCostumeIds.Add(CostumeId);
	}
	SaveGame->EquippedCostumeId = Save.EquippedCostumeId;
	SaveGame->Collectibles = Save.Collectibles;
}

void UNPProgressionSubsystem::ReadFromSaveGame(const UNPSaveGame* SaveGame)
{
	if (SaveGame == nullptr)
	{
		return;
	}
	FNPProgressionSave Save;
	Save.Level = SaveGame->HeroLevel;
	Save.XP = SaveGame->HeroXP;
	Save.SkillPoints = SaveGame->SkillPoints;
	Save.UnlockedSkillIds.assign(SaveGame->UnlockedSkillIds.GetData(), SaveGame->UnlockedSkillIds.GetData() + SaveGame->UnlockedSkillIds.Num());
	Save.UnlockedCostumeIds.assign(SaveGame->UnlockedCostumeIds.GetData(), SaveGame->UnlockedCostumeIds.GetData() + SaveGame->UnlockedCostumeIds.Num());
	Save.EquippedCostumeId = SaveGame->EquippedCostumeId;
	Save.Collectibles = SaveGame->Collectibles;

	Progression.ImportSave(Save);
	RefreshStats();
	OnCostumeChanged.Broadcast(Progression.GetEquippedCostumeId());
}
