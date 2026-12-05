// Data asset that holds the hero's authored input assets.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NPHeroInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

/**
 * Assign this asset on the hero Blueprint to use input assets authored in the editor.
 * When it is not assigned, ANPHeroCharacter builds an equivalent keyboard + mouse mapping in code,
 * so the game is playable without any content.
 */
UCLASS(BlueprintType)
class NIGHTPATROLHERO_API UNPHeroInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> MappingContext;

	/** 2D axis: X = right, Y = forward. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Movement")
	TObjectPtr<UInputAction> MoveAction;

	/** 2D axis: mouse look. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Movement")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Movement")
	TObjectPtr<UInputAction> JumpAction;

	/** Hold to swing, release to let go. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Traversal")
	TObjectPtr<UInputAction> SwingAction;

	/** Sprint on the ground, reel in the web while swinging. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Traversal")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Traversal")
	TObjectPtr<UInputAction> WebZipAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Combat")
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Combat")
	TObjectPtr<UInputAction> LightAttackAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Combat")
	TObjectPtr<UInputAction> HeavyAttackAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Combat")
	TObjectPtr<UInputAction> WebShotAction;

	/** Needs a full focus bar. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Combat")
	TObjectPtr<UInputAction> FinisherAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Interaction")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|System")
	TObjectPtr<UInputAction> PauseAction;
};
