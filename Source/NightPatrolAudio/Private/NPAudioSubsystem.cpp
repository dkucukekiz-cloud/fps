// Audio manager and sound library. See NPAudioSubsystem.h and NPSoundLibrary.h.

#include "NPAudioSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NightPatrol.h"
#include "Sound/SoundBase.h"

const FNPSoundEntry* UNPSoundLibrary::FindEvent(FName EventName) const
{
	for (const FNPSoundEntry& Entry : Events)
	{
		if (Entry.EventName == EventName)
		{
			return &Entry;
		}
	}
	return nullptr;
}

void UNPAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Library = nullptr;
	MusicComponent = nullptr;
	AmbienceComponent = nullptr;
	MusicState = ENPMusicState::Explore;
	CurrentAmbience = NAME_None;
}

void UNPAudioSubsystem::Deinitialize()
{
	if (MusicComponent != nullptr)
	{
		MusicComponent->Stop();
	}
	if (AmbienceComponent != nullptr)
	{
		AmbienceComponent->Stop();
	}
	MusicComponent = nullptr;
	AmbienceComponent = nullptr;
	Library = nullptr;
	Super::Deinitialize();
}

void UNPAudioSubsystem::SetSoundLibrary(UNPSoundLibrary* InLibrary)
{
	Library = InLibrary;
	// Re-apply the current state with the new library.
	const ENPMusicState State = MusicState;
	MusicState = ENPMusicState::Explore;
	SetMusicState(State);
	const FName Ambience = CurrentAmbience;
	CurrentAmbience = NAME_None;
	SetAmbience(Ambience);
}

UWorld* UNPAudioSubsystem::GetWorldFromContext(const UObject* WorldContextObject) const
{
	if (WorldContextObject == nullptr || !GEngine)
	{
		return nullptr;
	}
	return GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
}

bool UNPAudioSubsystem::PlayEventAt(FName EventName, const UObject* WorldContextObject, FVector Location)
{
	const FNPSoundEntry* Entry = (Library != nullptr) ? Library->FindEvent(EventName) : nullptr;
	UWorld* World = GetWorldFromContext(WorldContextObject);
	if (Entry == nullptr || Entry->Sound == nullptr || World == nullptr)
	{
		return false;
	}
	UGameplayStatics::PlaySoundAtLocation(World, Entry->Sound, Location, Entry->Volume, Entry->Pitch);
	return true;
}

bool UNPAudioSubsystem::PlayEvent2D(FName EventName, const UObject* WorldContextObject)
{
	const FNPSoundEntry* Entry = (Library != nullptr) ? Library->FindEvent(EventName) : nullptr;
	UWorld* World = GetWorldFromContext(WorldContextObject);
	if (Entry == nullptr || Entry->Sound == nullptr || World == nullptr)
	{
		return false;
	}
	UGameplayStatics::PlaySound2D(World, Entry->Sound, Entry->Volume, Entry->Pitch);
	return true;
}

void UNPAudioSubsystem::SetMusicState(ENPMusicState NewState)
{
	if (NewState == MusicState && MusicComponent != nullptr && MusicComponent->IsPlaying())
	{
		return;
	}
	MusicState = NewState;
	if (Library == nullptr)
	{
		return;
	}

	const TObjectPtr<USoundBase>* Track = Library->MusicLayers.Find(NewState);
	if (Track == nullptr || *Track == nullptr)
	{
		if (MusicComponent != nullptr)
		{
			MusicComponent->FadeOut(1.5f, 0.0f);
		}
		return;
	}
	if (MusicComponent == nullptr)
	{
		MusicComponent = UGameplayStatics::CreateSound2D(this, *Track, 1.0f, 1.0f, 0.0f, nullptr, false, false);
	}
	if (MusicComponent != nullptr)
	{
		MusicComponent->SetSound(*Track);
		MusicComponent->FadeIn(1.5f, 1.0f);
	}
}

void UNPAudioSubsystem::SetAmbience(FName AmbienceName)
{
	if (AmbienceName == CurrentAmbience)
	{
		return;
	}
	CurrentAmbience = AmbienceName;
	if (Library == nullptr)
	{
		return;
	}

	const TObjectPtr<USoundBase>* Loop = Library->AmbienceLoops.Find(AmbienceName);
	if (Loop == nullptr || *Loop == nullptr)
	{
		if (AmbienceComponent != nullptr)
		{
			AmbienceComponent->FadeOut(2.0f, 0.0f);
		}
		return;
	}
	if (AmbienceComponent == nullptr)
	{
		AmbienceComponent = UGameplayStatics::CreateSound2D(this, *Loop, 1.0f, 1.0f, 0.0f, nullptr, false, false);
	}
	if (AmbienceComponent != nullptr)
	{
		AmbienceComponent->SetSound(*Loop);
		AmbienceComponent->FadeIn(2.0f, 1.0f);
	}
}
