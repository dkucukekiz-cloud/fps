// Time of day and weather. See NPTimeWeather.h.

#include "Sim/NPTimeWeather.h"
#include "Sim/NPRandom.h"

#include <cmath>

namespace NPTimeWeatherPrivate
{
	const double Pi = 3.14159265358979323846;
	const int32 NumWeatherTypes = 6;

	// Rows: current type. Columns: next type (Clear, Cloudy, Rain, HeavyRain, Fog, Storm).
	const double TransitionTable[NumWeatherTypes][NumWeatherTypes] = {
		{ 0.00, 0.55, 0.30, 0.00, 0.15, 0.00 }, // Clear
		{ 0.35, 0.00, 0.35, 0.10, 0.10, 0.10 }, // Cloudy
		{ 0.25, 0.35, 0.00, 0.25, 0.00, 0.15 }, // Rain
		{ 0.00, 0.20, 0.45, 0.00, 0.00, 0.35 }, // HeavyRain
		{ 0.45, 0.40, 0.15, 0.00, 0.00, 0.00 }, // Fog
		{ 0.00, 0.20, 0.40, 0.40, 0.00, 0.00 }  // Storm
	};

	/** Moves Value towards Target with an exponential approach (frame-rate independent). */
	double Approach(double Value, double Target, double Rate, double DeltaSeconds)
	{
		const double Alpha = 1.0 - std::exp(-Rate * DeltaSeconds);
		return Value + (Target - Value) * Alpha;
	}

	double SmoothStep(double Edge0, double Edge1, double Value)
	{
		const double T = FMath::Clamp((Value - Edge0) / (Edge1 - Edge0), 0.0, 1.0);
		return T * T * (3.0 - 2.0 * T);
	}
}

// ---------------------------------------------------------------------------------------------------
// Sky
// ---------------------------------------------------------------------------------------------------

double FNPSkyModel::ComputeSunElevationDegrees(double Hour, double LatitudeDegrees, int32 DayOfYear)
{
	// Solar declination (Cooper's approximation) and hour angle.
	const double Declination = 23.44 * std::sin(2.0 * NPTimeWeatherPrivate::Pi * (static_cast<double>(DayOfYear) - 81.0) / 365.0);
	const double HourAngle = 15.0 * (Hour - 12.0);

	const double Latitude = FMath::DegreesToRadians(LatitudeDegrees);
	const double DeclinationRad = FMath::DegreesToRadians(Declination);
	const double HourAngleRad = FMath::DegreesToRadians(HourAngle);

	const double SinElevation = std::sin(Latitude) * std::sin(DeclinationRad)
		+ std::cos(Latitude) * std::cos(DeclinationRad) * std::cos(HourAngleRad);
	return FMath::RadiansToDegrees(std::asin(FMath::Clamp(SinElevation, -1.0, 1.0)));
}

double FNPSkyModel::ComputeNightFactor(double SunElevationDegrees)
{
	return 1.0 - NPTimeWeatherPrivate::SmoothStep(-6.0, 6.0, SunElevationDegrees);
}

bool FNPSkyModel::IsSunBelowHorizon(double SunElevationDegrees)
{
	return SunElevationDegrees < 0.0;
}

// ---------------------------------------------------------------------------------------------------
// Weather
// ---------------------------------------------------------------------------------------------------

FNPWeatherTargets FNPWeatherSystem::GetTargets(ENPWeatherKind Type)
{
	FNPWeatherTargets Targets;
	switch (Type)
	{
	case ENPWeatherKind::Clear:
		Targets.Rain = 0.0; Targets.Fog = 0.0; Targets.Cloud = 0.05; Targets.Wind = 0.10; Targets.Lightning = 0.0;
		break;
	case ENPWeatherKind::Cloudy:
		Targets.Rain = 0.0; Targets.Fog = 0.10; Targets.Cloud = 0.70; Targets.Wind = 0.25; Targets.Lightning = 0.0;
		break;
	case ENPWeatherKind::Rain:
		Targets.Rain = 0.50; Targets.Fog = 0.20; Targets.Cloud = 0.90; Targets.Wind = 0.40; Targets.Lightning = 0.0;
		break;
	case ENPWeatherKind::HeavyRain:
		Targets.Rain = 0.85; Targets.Fog = 0.35; Targets.Cloud = 1.00; Targets.Wind = 0.60; Targets.Lightning = 0.0;
		break;
	case ENPWeatherKind::Fog:
		Targets.Rain = 0.0; Targets.Fog = 0.80; Targets.Cloud = 0.50; Targets.Wind = 0.05; Targets.Lightning = 0.0;
		break;
	case ENPWeatherKind::Storm:
		Targets.Rain = 1.00; Targets.Fog = 0.40; Targets.Cloud = 1.00; Targets.Wind = 1.00; Targets.Lightning = 1.0;
		break;
	default:
		break;
	}
	return Targets;
}

const double* FNPWeatherSystem::GetTransitionWeights(ENPWeatherKind Current)
{
	const int32 Row = FMath::Clamp(static_cast<int32>(Current), 0, NPTimeWeatherPrivate::NumWeatherTypes - 1);
	return NPTimeWeatherPrivate::TransitionTable[Row];
}

ENPWeatherKind FNPWeatherSystem::PickNextType(ENPWeatherKind Current, FNPRandom& Random)
{
	const double* Weights = GetTransitionWeights(Current);
	double Roll = Random.NextDouble();
	for (int32 Index = 0; Index < NPTimeWeatherPrivate::NumWeatherTypes; ++Index)
	{
		Roll -= Weights[Index];
		if (Roll < 0.0)
		{
			return static_cast<ENPWeatherKind>(Index);
		}
	}
	// Only reachable when every weight is zero, which the table never is.
	return ENPWeatherKind::Clear;
}

FNPWeatherState FNPWeatherSystem::MakeState(ENPWeatherKind Type, const FNPWeatherConfig& Config, FNPRandom& Random)
{
	const FNPWeatherTargets Targets = GetTargets(Type);
	FNPWeatherState State;
	State.Type = Type;
	State.RainIntensity = Targets.Rain;
	State.FogDensity = Targets.Fog;
	State.CloudCover = Targets.Cloud;
	State.WindStrength = Targets.Wind;
	State.Wetness = Targets.Rain > 0.0 ? Targets.Rain : 0.0;
	State.LightningInterval = (Targets.Lightning > 0.0) ? 8.0 / Targets.Lightning : 0.0;
	State.TimeUntilChange = Random.Range(Config.MinDurationSeconds, Config.MaxDurationSeconds);
	State.TimeSinceLightning = 0.0;
	return State;
}

void FNPWeatherSystem::Tick(FNPWeatherState& State, const FNPWeatherConfig& Config, FNPRandom& Random, double DeltaSeconds, bool* OutLightningStrike)
{
	if (OutLightningStrike != nullptr)
	{
		*OutLightningStrike = false;
	}
	if (DeltaSeconds <= 0.0)
	{
		return;
	}

	// Change of weather type.
	State.TimeUntilChange -= DeltaSeconds;
	if (State.TimeUntilChange <= 0.0)
	{
		State.Type = PickNextType(State.Type, Random);
		State.TimeUntilChange = Random.Range(Config.MinDurationSeconds, Config.MaxDurationSeconds);
	}

	// Blend intensities towards the targets of the current type.
	const FNPWeatherTargets Targets = GetTargets(State.Type);
	const double Rate = 3.0 / FMath::Max(0.1, Config.TransitionSeconds);
	State.RainIntensity = FMath::Clamp(NPTimeWeatherPrivate::Approach(State.RainIntensity, Targets.Rain, Rate, DeltaSeconds), 0.0, 1.0);
	State.FogDensity = FMath::Clamp(NPTimeWeatherPrivate::Approach(State.FogDensity, Targets.Fog, Rate, DeltaSeconds), 0.0, 1.0);
	State.CloudCover = FMath::Clamp(NPTimeWeatherPrivate::Approach(State.CloudCover, Targets.Cloud, Rate, DeltaSeconds), 0.0, 1.0);
	State.WindStrength = FMath::Clamp(NPTimeWeatherPrivate::Approach(State.WindStrength, Targets.Wind, Rate, DeltaSeconds), 0.0, 1.0);

	// Wetness follows rain quickly and dries slowly.
	if (State.RainIntensity > State.Wetness)
	{
		State.Wetness = FMath::Clamp(NPTimeWeatherPrivate::Approach(State.Wetness, State.RainIntensity, 0.5, DeltaSeconds), 0.0, 1.0);
	}
	else
	{
		State.Wetness = FMath::Clamp(State.Wetness - DeltaSeconds / FMath::Max(1.0, Config.DryingSeconds), 0.0, 1.0);
	}

	// Lightning.
	State.LightningInterval = (Targets.Lightning > 0.0 && State.CloudCover > 0.8) ? 8.0 / Targets.Lightning : 0.0;
	State.TimeSinceLightning += DeltaSeconds;
	if (State.LightningInterval > 0.0 && State.TimeSinceLightning >= State.LightningInterval)
	{
		State.TimeSinceLightning = 0.0;
		if (OutLightningStrike != nullptr)
		{
			*OutLightningStrike = true;
		}
	}
}

FNPWorldConditions FNPWeatherSystem::ComputeConditions(const FNPWeatherState& State, double NightFactor, const FNPWeatherConfig& Config)
{
	FNPWorldConditions Conditions;
	const double Night = FMath::Clamp(NightFactor, 0.0, 1.0);

	double Visibility = 1.0;
	Visibility *= 1.0 - 0.45 * State.FogDensity;
	Visibility *= 1.0 - 0.25 * State.RainIntensity;
	Visibility *= 1.0 - 0.25 * Night;
	Conditions.VisibilityScale = FMath::Clamp(Visibility, 0.25, 1.0);

	Conditions.HearingScale = FMath::Clamp(1.0 - 0.5 * State.RainIntensity, 0.4, 1.0);
	Conditions.GripScale = FMath::Clamp(1.0 - 0.2 * State.Wetness, 0.6, 1.0);
	Conditions.WindAcceleration = State.WindStrength * Config.MaxWindAcceleration;
	Conditions.bNight = Night > 0.5;
	return Conditions;
}

// ---------------------------------------------------------------------------------------------------
// Clock
// ---------------------------------------------------------------------------------------------------

FNPClockState FNPClock::MakeState(const FNPClockConfig& Config)
{
	FNPClockState State;
	State.Hour = FMath::Clamp(Config.StartHour, 0.0, 24.0);
	State.Day = 1;
	return State;
}

void FNPClock::Tick(FNPClockState& State, const FNPClockConfig& Config, double DeltaSeconds)
{
	if (DeltaSeconds <= 0.0)
	{
		return;
	}
	State.Hour += DeltaSeconds * Config.GameMinutesPerRealSecond / 60.0;
	while (State.Hour >= 24.0)
	{
		State.Hour -= 24.0;
		++State.Day;
	}
}

double FNPClock::GetSunElevationDegrees(const FNPClockState& State, const FNPClockConfig& Config)
{
	return FNPSkyModel::ComputeSunElevationDegrees(State.Hour, Config.LatitudeDegrees, Config.DayOfYear);
}

double FNPClock::GetNightFactor(const FNPClockState& State, const FNPClockConfig& Config)
{
	return FNPSkyModel::ComputeNightFactor(GetSunElevationDegrees(State, Config));
}

int32 FNPClock::GetHourOfDay(const FNPClockState& State)
{
	return FMath::Clamp(FMath::FloorToInt(State.Hour), 0, 23);
}

int32 FNPClock::GetMinuteOfHour(const FNPClockState& State)
{
	const double Fraction = State.Hour - static_cast<double>(GetHourOfDay(State));
	return FMath::Clamp(FMath::FloorToInt(Fraction * 60.0), 0, 59);
}
