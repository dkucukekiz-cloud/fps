// The playable hero: character, third person camera, input and traversal components.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "NPHeroCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UNPHeroInputConfig;
class UNPSwingComponent;
class USpringArmComponent;
struct FNPSettings;

/**
 * Third person hero character.
 *  - Input: Enhanced Input. Bindings come from UNPHeroInputConfig when assigned, otherwise an
 *    equivalent keyboard + mouse mapping is created at runtime.
 *  - Camera: spring arm + camera with speed based field of view.
 *  - Traversal: UNPSwingComponent (web swing). Wall movement and combat are added in later phases.
 * The character mesh, animation blueprint and all content are assigned in the Blueprint subclass.
 */
UCLASS()
class NIGHTPATROLHERO_API ANPHeroCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANPHeroCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Hero")
	UNPSwingComponent* GetSwingComponent() const { return SwingComponent; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Hero")
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	/** Optional authored input assets. When null a default keyboard + mouse mapping is built in code. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightPatrol|Input")
	TObjectPtr<UNPHeroInputConfig> InputConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Movement", meta = (ClampMin = "100.0", ClampMax = "3000.0"))
	float WalkSpeed = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Movement", meta = (ClampMin = "100.0", ClampMax = "3000.0"))
	float SprintSpeed = 950.0f;

	/** Field of view at rest. Overridden by the user setting when a settings subsystem exists. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Camera", meta = (ClampMin = "60.0", ClampMax = "120.0"))
	float BaseFieldOfView = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Camera", meta = (ClampMin = "60.0", ClampMax = "140.0"))
	float MaxSpeedFieldOfView = 108.0f;

	/** Speed (cm/s) at which the field of view reaches MaxSpeedFieldOfView. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Camera", meta = (ClampMin = "100.0"))
	float SpeedForMaxFieldOfView = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Input", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float LookSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Input")
	bool bInvertLookY = false;

protected:
	virtual void BeginPlay() override;

	void EnsureInputAssets();
	void ApplyMappingContext();
	void ApplyUserSettings();

	UFUNCTION()
	void HandleSettingsChanged(const FNPSettings& NewSettings);

	void Input_Move(const FInputActionValue& Value);
	void Input_MoveCompleted(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_JumpStarted(const FInputActionValue& Value);
	void Input_JumpCompleted(const FInputActionValue& Value);
	void Input_SwingStarted(const FInputActionValue& Value);
	void Input_SwingCompleted(const FInputActionValue& Value);
	void Input_SprintStarted(const FInputActionValue& Value);
	void Input_SprintCompleted(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightPatrol|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightPatrol|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightPatrol|Traversal")
	TObjectPtr<UNPSwingComponent> SwingComponent;

	/** Active mapping context (authored asset or runtime generated). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "NightPatrol|Input")
	TObjectPtr<UInputMappingContext> ActiveMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SwingAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;

	FVector2D MoveInput = FVector2D::ZeroVector;
	bool bSwingHeld = false;
	bool bSprintHeld = false;
};
