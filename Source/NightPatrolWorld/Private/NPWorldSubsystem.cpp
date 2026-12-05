// World state subsystem. See NPWorldSubsystem.h.

#include "NPWorldSubsystem.h"
#include "Core/NPGameInstance.h"
#include "Core/NPSaveGame.h"
#include "Core/NPSaveSubsystem.h"
#include "Core/NPTypes.h"
#include "Engine/GameInstance.h"
#include "NightPatrol.h"

namespace
{
	ENPWeatherType ToCoreWeather(ENPWeatherKind Kind)
	{
		switch (Kind)
		{
		case ENPWeatherKind::Cloudy: return ENPWeatherType::Overcast;
		case ENPWeatherKind::Rain: return ENPWeatherType::Rain;
		case ENPWeatherKind::HeavyRain: return ENPWeatherType::HeavyRain;
		case ENPWeatherKind::Fog: return ENPWeatherType::Fog;
		case ENPWeatherKind::Storm: return ENPWeatherType::Storm;
		default: return ENPWeatherType::Clear;
		}
	}

	ENPWeatherKind ToSimWeather(ENPWeatherType Type)
	{
		switch (Type)
		{
		case ENPWeatherType::Overcast: return ENPWeatherKind::Cloudy;
		case ENPWeatherType::Rain: return ENPWeatherKind::Rain;
		case ENPWeatherType::HeavyRain: return ENPWeatherKind::HeavyRain;
		case ENPWeatherType::Fog: return ENPWeatherKind::Fog;
		case ENPWeatherType::Storm: return ENPWeatherKind::Storm;
		default: return ENPWeatherKind::Clear;
		}
	}
}

void UNPWorldSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Random = FNPRandom(static_cast<uint64>(CityConfig.Seed) + 1u);
	FNPCityGenerator::Generate(CityConfig, City);
	FNPTrafficGraph::Build(City, TrafficConfig, Traffic);

	Clock = FNPClock::MakeState(ClockConfig);
	Weather = FNPWeatherSystem::MakeState(ENPWeatherKind::Clear, WeatherConfig, Random);
	RefreshConditions();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNPSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UNPSaveSubsystem>())
		{
			SaveSubsystem->RegisterSaveDataProvider(this);
		}
	}
}

void UNPWorldSubsystem::Deinitialize()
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

TStatId UNPWorldSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNPWorldSubsystem, STATGROUP_Tickables);
}

UNPWorldSubsystem* UNPWorldSubsystem::Get(const UObject* WorldContextObject)
{
	UNPGameInstance* GameInstance = UNPGameInstance::Get(WorldContextObject);
	return (GameInstance != nullptr) ? GameInstance->GetSubsystem<UNPWorldSubsystem>() : nullptr;
}

void UNPWorldSubsystem::Tick(float DeltaTime)
{
	if (bTimeFlows)
	{
		FNPClock::Tick(Clock, ClockConfig, static_cast<double>(DeltaTime));
	}

	if (bWeatherChanges)
	{
		const ENPWeatherKind Previous = Weather.Type;
		bool bLightning = false;
		FNPWeatherSystem::Tick(Weather, WeatherConfig, Random, static_cast<double>(DeltaTime), &bLightning);
		if (Weather.Type != Previous)
		{
			OnWeatherChanged.Broadcast(Weather.Type);
		}
		if (bLightning)
		{
			OnLightningStrike.Broadcast();
		}
	}

	RefreshConditions();
}

void UNPWorldSubsystem::RefreshConditions()
{
	NightFactor = FNPClock::GetNightFactor(Clock, ClockConfig);
	Conditions = FNPWeatherSystem::ComputeConditions(Weather, NightFactor, WeatherConfig);
}

double UNPWorldSubsystem::GetSunElevationDegrees() const
{
	return FNPClock::GetSunElevationDegrees(Clock, ClockConfig);
}

void UNPWorldSubsystem::SetHour(double NewHour)
{
	Clock.Hour = FMath::Fmod(FMath::Max(0.0, NewHour), 24.0);
	RefreshConditions();
}

void UNPWorldSubsystem::SetWeather(ENPWeatherKind NewWeather, bool bInstant)
{
	if (bInstant)
	{
		Weather = FNPWeatherSystem::MakeState(NewWeather, WeatherConfig, Random);
		RefreshConditions();
	}
	else
	{
		// Keep the current intensities and let the normal transition move them to the new targets.
		Weather.Type = NewWeather;
		Weather.TimeUntilChange = WeatherConfig.MaxDurationSeconds;
	}
	OnWeatherChanged.Broadcast(NewWeather);
}

bool UNPWorldSubsystem::FindTrafficRoute(const FVector& From, const FVector& To, std::vector<FVector>& OutWaypoints) const
{
	OutWaypoints.clear();
	const int32 StartNode = Traffic.FindNearestNode(From);
	const int32 GoalNode = Traffic.FindNearestNode(To);
	if (StartNode < 0 || GoalNode < 0)
	{
		return false;
	}

	std::vector<int32> NodePath;
	if (!Traffic.FindPath(StartNode, GoalNode, NodePath))
	{
		return false;
	}
	for (int32 NodeId : NodePath)
	{
		if (const FNPTrafficNode* Node = Traffic.FindNode(NodeId))
		{
			OutWaypoints.push_back(Node->Position);
		}
	}
	return !OutWaypoints.empty();
}

void UNPWorldSubsystem::WriteToSaveGame(UNPSaveGame* SaveGame)
{
	if (SaveGame == nullptr)
	{
		return;
	}
	SaveGame->TimeOfDayHours = static_cast<float>(Clock.Hour);
	SaveGame->Weather = ToCoreWeather(Weather.Type);
}

void UNPWorldSubsystem::ReadFromSaveGame(const UNPSaveGame* SaveGame)
{
	if (SaveGame == nullptr)
	{
		return;
	}
	Clock.Hour = FMath::Clamp(static_cast<double>(SaveGame->TimeOfDayHours), 0.0, 23.999);
	Weather = FNPWeatherSystem::MakeState(ToSimWeather(SaveGame->Weather), WeatherConfig, Random);
	RefreshConditions();
	OnWeatherChanged.Broadcast(Weather.Type);
}
