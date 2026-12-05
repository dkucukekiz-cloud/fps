// Interface for systems that own persistent gameplay state.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NPSaveDataProvider.generated.h"

class UNPSaveGame;

UINTERFACE(MinimalAPI)
class UNPSaveDataProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by subsystems (missions, hero progression, world state, ...) that must be saved.
 * UNPSaveSubsystem calls the providers in registration order.
 * This is a C++ interface: implement it in a UObject-derived class and register the instance.
 */
class NIGHTPATROL_API INPSaveDataProvider
{
	GENERATED_BODY()

public:
	/** Writes this system's state into the save object. Called on the game thread. */
	virtual void WriteToSaveGame(UNPSaveGame* SaveGame) = 0;

	/** Restores this system's state from the save object. Called on the game thread. */
	virtual void ReadFromSaveGame(const UNPSaveGame* SaveGame) = 0;
};
