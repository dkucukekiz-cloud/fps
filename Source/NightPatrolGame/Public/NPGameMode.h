// Game mode: spawns the hero and the player controller and starts the game flow.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NPGameMode.generated.h"

/**
 * Default game mode of the project (GlobalDefaultGameMode in DefaultEngine.ini).
 * Mission, cinematic and boss flow are added on top of this class in later phases.
 */
UCLASS()
class NIGHTPATROLGAME_API ANPGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANPGameMode();

	virtual void StartPlay() override;
};
