// Audio manager: plays event sounds, switches the music layer and follows the weather ambience.
// Without a sound library asset every call does nothing, so the game runs without audio content.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NPSoundLibrary.h"

#include "NPAudioSubsystem.generated.h"

class UAudioComponent;

UCLASS()
class NIGHTPATROLAUDIO_API UNPAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Assign the sound library asset (for example from the game instance or a level blueprint). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Audio")
	void SetSoundLibrary(UNPSoundLibrary* InLibrary);

	/** Plays a one-shot sound at a world location. Returns false when the event has no sound. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Audio", meta = (WorldContext = "WorldContextObject"))
	bool PlayEventAt(FName EventName, const UObject* WorldContextObject, FVector Location);

	/** Plays a one-shot sound that is not attached to a place (UI, hero). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Audio", meta = (WorldContext = "WorldContextObject"))
	bool PlayEvent2D(FName EventName, const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Audio")
	void SetMusicState(ENPMusicState NewState);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Audio")
	ENPMusicState GetMusicState() const { return MusicState; }

	/** Name of the ambience loop for the current weather ("Weather.Rain", "Weather.Wind", ...). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Audio")
	void SetAmbience(FName AmbienceName);

private:
	UWorld* GetWorldFromContext(const UObject* WorldContextObject) const;

	UPROPERTY(Transient)
	TObjectPtr<UNPSoundLibrary> Library;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AmbienceComponent;

	ENPMusicState MusicState = ENPMusicState::Explore;
	FName CurrentAmbience = NAME_None;
};
