// Sky controller. See NPSkyController.h.

#include "NPSkyController.h"
#include "NPWorldSubsystem.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "EngineUtils.h"
#include "NightPatrol.h"

ANPSkyController::ANPSkyController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
}

void ANPSkyController::BeginPlay()
{
	Super::BeginPlay();
	FindActors();
	Apply();
}

void ANPSkyController::FindActors()
{
	if (!bAutoFindActors)
	{
		return;
	}
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	if (SunLight == nullptr)
	{
		for (TActorIterator<ADirectionalLight> It(World); It; ++It)
		{
			SunLight = *It;
			break;
		}
	}
	if (SkyLight == nullptr)
	{
		for (TActorIterator<ASkyLight> It(World); It; ++It)
		{
			SkyLight = *It;
			break;
		}
	}
	if (HeightFog == nullptr)
	{
		for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
		{
			HeightFog = *It;
			break;
		}
	}
}

void ANPSkyController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TimeSinceRecapture += DeltaSeconds;
	Apply();
}

void ANPSkyController::Apply()
{
	const UNPWorldSubsystem* WorldSubsystem = UNPWorldSubsystem::Get(this);
	if (WorldSubsystem == nullptr)
	{
		return;
	}
	const float Night = static_cast<float>(WorldSubsystem->GetNightFactor());
	const double Elevation = WorldSubsystem->GetSunElevationDegrees();
	const FNPWeatherState& Weather = WorldSubsystem->GetWeatherStateRef();

	// Sun / moon. Below the horizon the light points down from a low angle so the scene stays readable.
	const double LightElevation = FMath::Max(Elevation, 20.0);
	if (SunLight != nullptr)
	{
		SunLight->SetActorRotation(FRotator(-LightElevation, static_cast<double>(SunAzimuthDegrees), 0.0));
		if (UDirectionalLightComponent* LightComponent = SunLight->GetComponentByClass<UDirectionalLightComponent>())
		{
			LightComponent->SetIntensity(FMath::Lerp(DaySunIntensity, NightSunIntensity, Night));
		}
	}

	if (SkyLight != nullptr)
	{
		if (USkyLightComponent* SkyComponent = SkyLight->GetComponentByClass<USkyLightComponent>())
		{
			SkyComponent->SetIntensity(FMath::Lerp(DaySkyIntensity, NightSkyIntensity, Night));
			const bool bNightMoved = FMath::Abs(Night - LastRecapturedNight) > 0.1f;
			if (!bAppliedOnce || (bNightMoved && TimeSinceRecapture >= SkyRecaptureInterval))
			{
				SkyComponent->RecaptureSky();
				TimeSinceRecapture = 0.0f;
				LastRecapturedNight = Night;
			}
		}
	}

	if (HeightFog != nullptr)
	{
		if (UExponentialHeightFogComponent* FogComponent = HeightFog->GetComponentByClass<UExponentialHeightFogComponent>())
		{
			const float FogAmount = FMath::Clamp(static_cast<float>(Weather.FogDensity), 0.0f, 1.0f);
			FogComponent->SetFogDensity(FMath::Lerp(ClearFogDensity, MaxFogDensity, FogAmount));
		}
	}

	bAppliedOnce = true;
}
