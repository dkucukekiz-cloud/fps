// Sound library: maps gameplay event names to sound assets and music layers.
// The asset is empty until sounds are authored; every playback call is then a no-op.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "NPSoundLibrary.generated.h"

class USoundBase;

/** Music intensity layers. The adaptive music system cross-fades between them. */
UENUM(BlueprintType)
enum class ENPMusicState : uint8
{
	Explore UMETA(DisplayName = "Explore"),
	Tension UMETA(DisplayName = "Tension"),
	Combat UMETA(DisplayName = "Combat"),
	Boss UMETA(DisplayName = "Boss"),
	Victory UMETA(DisplayName = "Victory")
};

USTRUCT(BlueprintType)
struct FNPSoundEntry
{
	GENERATED_BODY()

	/** Event name used by gameplay code, for example "Hero.WebAttach". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FName EventName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float Volume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0.1", ClampMax = "4.0"))
	float Pitch = 1.0f;
};

UCLASS(BlueprintType)
class NIGHTPATROLAUDIO_API UNPSoundLibrary : public UDataAsset
{
	GENERATED_BODY()

public:
	/** One-shot sounds by event name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TArray<FNPSoundEntry> Events;

	/** Looping music track of each intensity layer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music")
	TMap<ENPMusicState, TObjectPtr<USoundBase>> MusicLayers;

	/** Looping ambience of each weather kind (rain, wind, city). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ambience")
	TMap<FName, TObjectPtr<USoundBase>> AmbienceLoops;

	const FNPSoundEntry* FindEvent(FName EventName) const;
};
