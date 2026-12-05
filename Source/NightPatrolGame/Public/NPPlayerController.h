// Player controller: input modes and (later) pause / menu handling.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NPPlayerController.generated.h"

UCLASS()
class NIGHTPATROLGAME_API ANPPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANPPlayerController();

	/** Game only input: mouse captured and locked to the viewport. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Input")
	void SetGameplayInputMode();

	/** UI only input: mouse cursor visible and free. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Input")
	void SetMenuInputMode();
};
