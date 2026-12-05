// The playable hero: implementation.

#include "NPHeroCharacter.h"
#include "NPHeroInputConfig.h"
#include "NPSwingComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/NPGameInstance.h"
#include "Core/NPSettingsSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Math/Axis.h"
#include "Math/RotationMatrix.h"
#include "NightPatrol.h"

ANPHeroCharacter::ANPHeroCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// The camera turns freely; the body follows the movement direction.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
		Movement->JumpZVelocity = 700.0f;
		Movement->AirControl = 0.6f;
		Movement->MaxWalkSpeed = WalkSpeed;
		Movement->BrakingDecelerationWalking = 2000.0f;
		Movement->BrakingDecelerationFalling = 0.0f; // keep momentum after a web release
	}

	// The mesh and the animation blueprint are assigned in the Blueprint subclass.
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
		MeshComponent->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 420.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 60.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.0f;
	CameraBoom->bDoCollisionTest = true; // the camera never clips through walls
	CameraBoom->ProbeChannel = ECC_Camera;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = BaseFieldOfView;

	SwingComponent = CreateDefaultSubobject<UNPSwingComponent>(TEXT("SwingComponent"));
}

void ANPHeroCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UNPGameInstance* GameInstance = UNPGameInstance::Get(this))
	{
		if (UNPSettingsSubsystem* SettingsSubsystem = GameInstance->GetSettingsSubsystem())
		{
			SettingsSubsystem->OnSettingsChanged.AddDynamic(this, &ANPHeroCharacter::HandleSettingsChanged);
		}
	}
	ApplyUserSettings();
}

void ANPHeroCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (SwingComponent != nullptr)
	{
		const float ControlYaw = (Controller != nullptr) ? Controller->GetControlRotation().Yaw : GetActorRotation().Yaw;
		SwingComponent->SetControlInput(MoveInput, bSprintHeld, ControlYaw);

		// Holding the swing button keeps trying to attach until a usable anchor is found.
		if (bSwingHeld && !SwingComponent->IsSwinging())
		{
			SwingComponent->TryAttachWeb();
		}
	}

	// Speed based field of view. While swinging the swing component writes the simulated velocity
	// into the movement component, so this also reacts to web speed.
	if (FollowCamera != nullptr)
	{
		const UCharacterMovementComponent* Movement = GetCharacterMovement();
		const float Speed = (Movement != nullptr) ? static_cast<float>(Movement->Velocity.Size()) : 0.0f;
		const float Alpha = FMath::Clamp(Speed / FMath::Max(SpeedForMaxFieldOfView, 1.0f), 0.0f, 1.0f);
		const float TargetFieldOfView = FMath::Lerp(BaseFieldOfView, MaxSpeedFieldOfView, Alpha);
		FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFieldOfView, DeltaSeconds, 3.0f));
	}
}

void ANPHeroCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	EnsureInputAssets();
	ApplyMappingContext();
}

void ANPHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInput == nullptr)
	{
		UE_LOG(LogNightPatrol, Error, TEXT("Hero input requires the Enhanced Input component (DefaultInputComponentClass)."));
		return;
	}

	if (MoveAction != nullptr)
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANPHeroCharacter::Input_Move);
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Completed, this, &ANPHeroCharacter::Input_MoveCompleted);
	}
	if (LookAction != nullptr)
	{
		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANPHeroCharacter::Input_Look);
	}
	if (JumpAction != nullptr)
	{
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ANPHeroCharacter::Input_JumpStarted);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ANPHeroCharacter::Input_JumpCompleted);
	}
	if (SwingAction != nullptr)
	{
		EnhancedInput->BindAction(SwingAction, ETriggerEvent::Started, this, &ANPHeroCharacter::Input_SwingStarted);
		EnhancedInput->BindAction(SwingAction, ETriggerEvent::Completed, this, &ANPHeroCharacter::Input_SwingCompleted);
	}
	if (SprintAction != nullptr)
	{
		EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &ANPHeroCharacter::Input_SprintStarted);
		EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &ANPHeroCharacter::Input_SprintCompleted);
	}
}

void ANPHeroCharacter::EnsureInputAssets()
{
	if (ActiveMappingContext != nullptr)
	{
		return;
	}

	if (InputConfig != nullptr
		&& InputConfig->MappingContext != nullptr
		&& InputConfig->MoveAction != nullptr
		&& InputConfig->LookAction != nullptr
		&& InputConfig->JumpAction != nullptr
		&& InputConfig->SwingAction != nullptr
		&& InputConfig->SprintAction != nullptr)
	{
		ActiveMappingContext = InputConfig->MappingContext;
		MoveAction = InputConfig->MoveAction;
		LookAction = InputConfig->LookAction;
		JumpAction = InputConfig->JumpAction;
		SwingAction = InputConfig->SwingAction;
		SprintAction = InputConfig->SprintAction;
		return;
	}

	// Default keyboard + mouse bindings, created in code so that the project is playable before any
	// input asset exists. Replace them through UNPHeroInputConfig when the content is authored.
	UInputMappingContext* Context = NewObject<UInputMappingContext>(this, TEXT("IMC_HeroRuntime"));

	UInputModifierSwizzleAxis* SwizzleYXZ = NewObject<UInputModifierSwizzleAxis>(this, TEXT("SwizzleYXZ"));
	SwizzleYXZ->Order = EInputAxisSwizzle::YXZ; // key X axis -> action Y axis
	UInputModifierNegate* NegateX = NewObject<UInputModifierNegate>(this, TEXT("NegateX"));
	NegateX->bX = true;
	NegateX->bY = false;
	NegateX->bZ = false;

	MoveAction = NewObject<UInputAction>(this, TEXT("IA_HeroMove"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	// W / S and Up / Down: forward / backward on the Y axis.
	Context->MapKey(MoveAction, EKeys::W).Modifiers.Add(SwizzleYXZ);
	Context->MapKey(MoveAction, EKeys::S).Modifiers.Add(SwizzleYXZ);
	Context->MapKey(MoveAction, EKeys::S).Modifiers.Add(NegateX);
	Context->MapKey(MoveAction, EKeys::Up).Modifiers.Add(SwizzleYXZ);
	Context->MapKey(MoveAction, EKeys::Down).Modifiers.Add(SwizzleYXZ);
	Context->MapKey(MoveAction, EKeys::Down).Modifiers.Add(NegateX);
	// D / A and Right / Left: right / left on the X axis.
	Context->MapKey(MoveAction, EKeys::D);
	Context->MapKey(MoveAction, EKeys::A).Modifiers.Add(NegateX);
	Context->MapKey(MoveAction, EKeys::Right);
	Context->MapKey(MoveAction, EKeys::Left).Modifiers.Add(NegateX);

	LookAction = NewObject<UInputAction>(this, TEXT("IA_HeroLook"));
	LookAction->ValueType = EInputActionValueType::Axis2D;
	Context->MapKey(LookAction, EKeys::Mouse2D);

	JumpAction = NewObject<UInputAction>(this, TEXT("IA_HeroJump"));
	Context->MapKey(JumpAction, EKeys::SpaceBar);

	SwingAction = NewObject<UInputAction>(this, TEXT("IA_HeroSwing"));
	Context->MapKey(SwingAction, EKeys::RightMouseButton);

	SprintAction = NewObject<UInputAction>(this, TEXT("IA_HeroSprint"));
	Context->MapKey(SprintAction, EKeys::LeftShift);

	ActiveMappingContext = Context;
}

void ANPHeroCharacter::ApplyMappingContext()
{
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController == nullptr || ActiveMappingContext == nullptr)
	{
		return;
	}

	const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (LocalPlayer == nullptr)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
	{
		InputSubsystem->ClearAllMappings();
		InputSubsystem->AddMappingContext(ActiveMappingContext, 0);
	}
}

void ANPHeroCharacter::ApplyUserSettings()
{
	const UNPGameInstance* GameInstance = UNPGameInstance::Get(this);
	const UNPSettingsSubsystem* SettingsSubsystem = (GameInstance != nullptr) ? GameInstance->GetSettingsSubsystem() : nullptr;
	if (SettingsSubsystem == nullptr)
	{
		return;
	}

	const FNPSettings& Settings = SettingsSubsystem->GetSettingsRef();
	BaseFieldOfView = Settings.FieldOfView;
	LookSensitivity = Settings.MouseSensitivity;
	bInvertLookY = Settings.bInvertLookY;
}

void ANPHeroCharacter::HandleSettingsChanged(const FNPSettings& NewSettings)
{
	BaseFieldOfView = NewSettings.FieldOfView;
	LookSensitivity = NewSettings.MouseSensitivity;
	bInvertLookY = NewSettings.bInvertLookY;
}

void ANPHeroCharacter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	MoveInput = Axis;

	if (Controller != nullptr)
	{
		const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		AddMovementInput(ForwardDirection, Axis.Y);
		AddMovementInput(RightDirection, Axis.X);
	}
}

void ANPHeroCharacter::Input_MoveCompleted(const FInputActionValue& Value)
{
	MoveInput = FVector2D::ZeroVector;
}

void ANPHeroCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X * LookSensitivity);
	AddControllerPitchInput(Axis.Y * LookSensitivity * (bInvertLookY ? -1.0f : 1.0f));
}

void ANPHeroCharacter::Input_JumpStarted(const FInputActionValue& Value)
{
	if (SwingComponent != nullptr && SwingComponent->IsSwinging())
	{
		// Jumping while swinging lets go of the web with a small upward boost.
		SwingComponent->ReleaseWeb(true);
		return;
	}
	Jump();
}

void ANPHeroCharacter::Input_JumpCompleted(const FInputActionValue& Value)
{
	StopJumping();
}

void ANPHeroCharacter::Input_SwingStarted(const FInputActionValue& Value)
{
	bSwingHeld = true;
	if (SwingComponent != nullptr)
	{
		SwingComponent->TryAttachWeb();
	}
}

void ANPHeroCharacter::Input_SwingCompleted(const FInputActionValue& Value)
{
	bSwingHeld = false;
	if (SwingComponent != nullptr && SwingComponent->IsSwinging())
	{
		SwingComponent->ReleaseWeb(false);
	}
}

void ANPHeroCharacter::Input_SprintStarted(const FInputActionValue& Value)
{
	bSprintHeld = true;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = SprintSpeed;
	}
}

void ANPHeroCharacter::Input_SprintCompleted(const FInputActionValue& Value)
{
	bSprintHeld = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = WalkSpeed;
	}
}
