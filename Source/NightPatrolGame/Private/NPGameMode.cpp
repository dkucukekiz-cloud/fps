// Game mode implementation.

#include "NPGameMode.h"
#include "NPPlayerController.h"
#include "Core/NPGameInstance.h"
#include "GameFramework/HUD.h"
#include "NPHeroCharacter.h"

ANPGameMode::ANPGameMode()
{
	DefaultPawnClass = ANPHeroCharacter::StaticClass();
	PlayerControllerClass = ANPPlayerController::StaticClass();
	HUDClass = AHUD::StaticClass();
}

void ANPGameMode::StartPlay()
{
	Super::StartPlay();

	if (UNPGameInstance* GameInstance = Cast<UNPGameInstance>(GetGameInstance()))
	{
		GameInstance->SetGameFlowState(ENPGameFlowState::Playing);
	}
}
