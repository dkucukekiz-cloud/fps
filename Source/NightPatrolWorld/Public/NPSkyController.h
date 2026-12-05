// Drives the sun, sky light and fog from the world subsystem's time of day and weather.
// The actors can be assigned in the level; when they are not, the first actor of each type in the
// level is used.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "NPSkyController.generated.h"

class ADirectionalLight;
class AExponentialHeightFog;
class ASkyLight;

UCLASS()
class NIGHTPATROLWORLD_API ANPSkyController : public AActor
{
	GENERATED_BODY()

public:
	ANPSkyController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	TObjectPtr<ADirectionalLight> SunLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	TObjectPtr<ASkyLight> SkyLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	TObjectPtr<AExponentialHeightFog> HeightFog;

	/** Find the light, sky light and fog in the level when they are not assigned. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	bool bAutoFindActors = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	float DaySunIntensity = 10.0f;

	/** The sun becomes the moon at night: same light, low intensity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	float NightSunIntensity = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	float DaySkyIntensity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	float NightSkyIntensity = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	float ClearFogDensity = 0.002f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	float MaxFogDensity = 0.08f;

	/** Compass direction of the sun at noon (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky")
	float SunAzimuthDegrees = 180.0f;

	/** Minimum seconds between two sky light recaptures. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Sky", meta = (ClampMin = "0.0"))
	float SkyRecaptureInterval = 10.0f;

private:
	void FindActors();
	void Apply();

	float TimeSinceRecapture = 0.0f;
	float LastRecapturedNight = -1.0f;
	bool bAppliedOnce = false;
};
