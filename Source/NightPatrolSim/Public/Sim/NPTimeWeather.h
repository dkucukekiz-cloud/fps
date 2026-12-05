// Time of day and weather.
// The sky model gives sun elevation for a latitude and day of the year; the weather system is a
// small state machine that blends rain, fog, cloud, wind and wetness towards the targets of the
// current weather type. Both feed "world conditions": the gameplay modifiers (visibility, hearing,
// grip, wind) that AI perception, traversal and audio read.

#pragma once

#include "CoreMinimal.h"

#include "Sim/NPRandom.h"

#include "NPTimeWeather.generated.h"

UENUM(BlueprintType)
enum class ENPWeatherKind : uint8
{
	Clear UMETA(DisplayName = "Clear"),
	Cloudy UMETA(DisplayName = "Cloudy"),
	Rain UMETA(DisplayName = "Rain"),
	HeavyRain UMETA(DisplayName = "Heavy Rain"),
	Fog UMETA(DisplayName = "Fog"),
	Storm UMETA(DisplayName = "Storm")
};

/** Gameplay modifiers derived from time of day and weather. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPWorldConditions
{
	GENERATED_BODY()

	/** 1 = clear daylight, lower = shorter sight range. Never below 0.25. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conditions")
	double VisibilityScale = 1.0;

	/** 1 = quiet, lower = footsteps and fights are masked. Never below 0.4. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conditions")
	double HearingScale = 1.0;

	/** 1 = dry, lower = slippery surfaces. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conditions")
	double GripScale = 1.0;

	/** Horizontal acceleration the wind adds to airborne bodies (cm/s^2). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conditions")
	double WindAcceleration = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conditions")
	bool bNight = false;
};

/** Target intensities (0..1) of one weather type. */
struct FNPWeatherTargets
{
	double Rain = 0.0;
	double Fog = 0.0;
	double Cloud = 0.0;
	double Wind = 0.0;
	double Lightning = 0.0;
};

USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPWeatherState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	ENPWeatherKind Type = ENPWeatherKind::Clear;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	double RainIntensity = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	double FogDensity = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	double CloudCover = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	double WindStrength = 0.0;

	/** How wet the ground is. Rises with rain, dries slowly. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	double Wetness = 0.0;

	/** Average seconds between lightning strikes (0 = none). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	double LightningInterval = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	double TimeUntilChange = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	double TimeSinceLightning = 0.0;
};

USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPWeatherConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (ClampMin = "1.0"))
	double MinDurationSeconds = 180.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (ClampMin = "1.0"))
	double MaxDurationSeconds = 600.0;

	/** Seconds for the intensities to move most of the way to a new target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (ClampMin = "0.1"))
	double TransitionSeconds = 20.0;

	/** Seconds for a fully wet surface to dry completely without rain. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (ClampMin = "1.0"))
	double DryingSeconds = 120.0;

	/** Horizontal acceleration at full wind (cm/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (ClampMin = "0.0"))
	double MaxWindAcceleration = 600.0;
};

class NIGHTPATROLSIM_API FNPSkyModel
{
public:
	/** Sun elevation above the horizon in degrees (-90..90). Hour is local solar time (0..24). */
	static double ComputeSunElevationDegrees(double Hour, double LatitudeDegrees, int32 DayOfYear);

	/** 0 = full day, 1 = full night. Smooth across civil twilight (-6..+6 degrees). */
	static double ComputeNightFactor(double SunElevationDegrees);

	/** True when the sun is below the horizon. */
	static bool IsSunBelowHorizon(double SunElevationDegrees);
};

class NIGHTPATROLSIM_API FNPWeatherSystem
{
public:
	static FNPWeatherTargets GetTargets(ENPWeatherKind Type);

	/** Probability of moving from Current to each type, indexed by ENPWeatherKind. */
	static const double* GetTransitionWeights(ENPWeatherKind Current);

	static ENPWeatherKind PickNextType(ENPWeatherKind Current, FNPRandom& Random);

	/** Starts the system in a given type with its target intensities already applied. */
	static FNPWeatherState MakeState(ENPWeatherKind Type, const FNPWeatherConfig& Config, FNPRandom& Random);

	/** Advances the weather. OutLightningStrike is set when a lightning strike happens this step. */
	static void Tick(FNPWeatherState& State, const FNPWeatherConfig& Config, FNPRandom& Random, double DeltaSeconds, bool* OutLightningStrike = nullptr);

	/** Gameplay modifiers for a weather state and a night factor. */
	static FNPWorldConditions ComputeConditions(const FNPWeatherState& State, double NightFactor, const FNPWeatherConfig& Config);
};

/** In-game clock: turns real seconds into game hours. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPClockConfig
{
	GENERATED_BODY()

	/** Game minutes that pass per real second. 1.0 = a full day in 24 real minutes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clock", meta = (ClampMin = "0.001"))
	double GameMinutesPerRealSecond = 1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clock", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	double StartHour = 21.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clock", meta = (ClampMin = "-90.0", ClampMax = "90.0"))
	double LatitudeDegrees = 40.7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clock", meta = (ClampMin = "1", ClampMax = "366"))
	int32 DayOfYear = 172;
};

struct FNPClockState
{
	double Hour = 21.0;
	int32 Day = 1;
};

class NIGHTPATROLSIM_API FNPClock
{
public:
	static FNPClockState MakeState(const FNPClockConfig& Config);
	static void Tick(FNPClockState& State, const FNPClockConfig& Config, double DeltaSeconds);
	static double GetSunElevationDegrees(const FNPClockState& State, const FNPClockConfig& Config);
	static double GetNightFactor(const FNPClockState& State, const FNPClockConfig& Config);
	/** "HH:MM" style hour with minutes in 0..59. */
	static int32 GetHourOfDay(const FNPClockState& State);
	static int32 GetMinuteOfHour(const FNPClockState& State);
};
