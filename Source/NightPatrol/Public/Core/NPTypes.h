// Shared types of the NightPatrol core module.

#pragma once

#include "CoreMinimal.h"
#include "NPTypes.generated.h"

/** High level state of the game. UI, audio and gameplay systems react to changes. */
UENUM(BlueprintType)
enum class ENPGameFlowState : uint8
{
	MainMenu,
	Loading,
	Playing,
	Paused,
	Cinematic,
	GameOver,
	Credits
};

/** Graphics quality preset. Custom keeps the per-category scalability levels chosen by the player. */
UENUM(BlueprintType)
enum class ENPGraphicsPreset : uint8
{
	Low,
	Medium,
	High,
	Ultra,
	Custom
};

/** Weather state. Drives rendering, audio, AI visibility and traversal physics. */
UENUM(BlueprintType)
enum class ENPWeatherType : uint8
{
	Clear,
	Overcast,
	Rain,
	HeavyRain,
	Fog,
	Storm
};

/** Combat difficulty. */
UENUM(BlueprintType)
enum class ENPDifficulty : uint8
{
	Easy,
	Normal,
	Hard,
	Ultimate
};

/** Persistent state of a mission. */
UENUM(BlueprintType)
enum class ENPMissionProgressState : uint8
{
	Locked,
	Available,
	Active,
	Completed
};

/** User settings. Persisted by UNPSettingsSubsystem. */
USTRUCT(BlueprintType)
struct NIGHTPATROL_API FNPSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Graphics")
	ENPGraphicsPreset GraphicsPreset = ENPGraphicsPreset::High;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Graphics", meta = (ClampMin = "640", ClampMax = "7680"))
	int32 ResolutionX = 1920;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Graphics", meta = (ClampMin = "360", ClampMax = "4320"))
	int32 ResolutionY = 1080;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Graphics")
	bool bFullscreen = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Graphics")
	bool bVSync = true;

	/** Frame rate limit in FPS. 0 = unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Graphics", meta = (ClampMin = "0.0", ClampMax = "1000.0"))
	float FrameRateLimit = 0.0f;

	/** Internal render resolution as a percentage of the display resolution. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Graphics", meta = (ClampMin = "25.0", ClampMax = "200.0"))
	float RenderScale = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Graphics")
	bool bMotionBlur = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "60.0", ClampMax = "120.0"))
	float FieldOfView = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float MouseSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bInvertLookY = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MasterVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MusicVolume = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SFXVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AmbienceVolume = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DialogueVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gameplay")
	bool bSubtitles = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gameplay")
	ENPDifficulty Difficulty = ENPDifficulty::Normal;

	/** Language code used for localisation (for example "tr" or "en"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gameplay")
	FString Language = TEXT("tr");
};
