// Player controller implementation.

#include "NPPlayerController.h"

ANPPlayerController::ANPPlayerController()
{
	bShowMouseCursor = false;
}

void ANPPlayerController::SetGameplayInputMode()
{
	const FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
	bShowMouseCursor = false;
}

void ANPPlayerController::SetMenuInputMode()
{
	const FInputModeUIOnly InputMode;
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}
