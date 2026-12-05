// World state as a game instance subsystem: generated city layout, traffic graph, time of day,
// weather and the gameplay conditions derived from them. The rules live in NightPatrolSim; this
// subsystem owns the state for the session and persists it through the save system.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Core/NPSaveDataProvider.h"
#include "Sim/NPCityLayout.h"
#include "Sim/NPRandom.h"
#include "Sim/NPTimeWeather.h"
#include "Sim/NPTrafficGraph.h"

#include "NPWorldSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNPOnLightningStrike);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnWeatherChanged, ENPWeatherKind, NewWeather);

UCLASS()
class NIGHTPATROLWORLD_API UNPWorldSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public INPSaveDataProvider
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual bool IsTickableWhenPaused() const override { return false; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|World", meta = (WorldContext = "WorldContextObject"))
	static UNPWorldSubsystem* Get(const UObject* WorldContextObject);

	// --- Configuration --------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City")
	FNPCityConfig CityConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Traffic")
	FNPTrafficConfig TrafficConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Time")
	FNPClockConfig ClockConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Weather")
	FNPWeatherConfig WeatherConfig;

	/** When false the clock stays where it is (useful for missions that need a fixed time). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Time")
	bool bTimeFlows = true;

	/** When false the weather never changes on its own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Weather")
	bool bWeatherChanges = true;

	// --- Queries --------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Time")
	double GetHour() const { return Clock.Hour; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Time")
	int32 GetDay() const { return Clock.Day; }

	/** 0 = full daylight, 1 = night. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Time")
	double GetNightFactor() const { return NightFactor; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Time")
	bool IsNight() const { return Conditions.bNight; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Time")
	double GetSunElevationDegrees() const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Weather")
	FNPWeatherState GetWeatherState() const { return Weather; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Weather")
	ENPWeatherKind GetWeatherKind() const { return Weather.Type; }

	/** Modifiers used by AI perception, movement and the swing physics. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|World")
	FNPWorldConditions GetConditions() const { return Conditions; }

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Time")
	void SetHour(double NewHour);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Weather")
	void SetWeather(ENPWeatherKind NewWeather, bool bInstant = false);

	// --- C++ access to the generated data ---------------------------------------------------------

	const FNPCityLayout& GetCityLayout() const { return City; }
	const FNPTrafficGraph& GetTrafficGraph() const { return Traffic; }
	const FNPWorldConditions& GetConditionsRef() const { return Conditions; }
	const FNPWeatherState& GetWeatherStateRef() const { return Weather; }

	/** Route between two intersections of the traffic graph. Returns false when there is no route. */
	bool FindTrafficRoute(const FVector& From, const FVector& To, std::vector<FVector>& OutWaypoints) const;

	// --- INPSaveDataProvider --------------------------------------------------------------------

	virtual void WriteToSaveGame(UNPSaveGame* SaveGame) override;
	virtual void ReadFromSaveGame(const UNPSaveGame* SaveGame) override;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Weather")
	FNPOnLightningStrike OnLightningStrike;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Weather")
	FNPOnWeatherChanged OnWeatherChanged;

private:
	void RefreshConditions();

	FNPCityLayout City;
	FNPTrafficGraph Traffic;
	FNPClockState Clock;
	FNPWeatherState Weather;
	FNPWorldConditions Conditions;
	FNPRandom Random;
	double NightFactor = 0.0;
};
