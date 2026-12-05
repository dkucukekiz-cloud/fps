// Web swing component implementation.

#include "NPSwingComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Math/Axis.h"
#include "Math/RotationMatrix.h"
#include "NightPatrol.h"
#include "Sim/NPSwingAnchor.h"

#include <vector>

UNPSwingComponent::UNPSwingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UNPSwingComponent::BeginPlay()
{
	Super::BeginPlay();

	if (const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
	{
		CachedMovement = OwnerCharacter->GetCharacterMovement();
	}
}

void UNPSwingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (OwnerCharacter == nullptr)
	{
		return;
	}

	if (State.bAttached)
	{
		SimulateSwing(DeltaTime);
	}
	else
	{
		// Keep the state in sync so that anchor selection and animation always see fresh values.
		State.Position = OwnerCharacter->GetActorLocation();
		State.Velocity = CachedMovement.IsValid() ? CachedMovement->Velocity : FVector::ZeroVector;
	}
}

void UNPSwingComponent::SetControlInput(const FVector2D& InMoveInput, bool bInReelIn, float InControlYaw)
{
	MoveInput = InMoveInput;
	bReelIn = bInReelIn;
	ControlYaw = InControlYaw;
}

FVector UNPSwingComponent::GetWebDirection() const
{
	return (State.Anchor - State.Position).GetSafeNormal();
}

bool UNPSwingComponent::TryAttachWeb()
{
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = CachedMovement.Get();
	UWorld* World = GetWorld();
	if (OwnerCharacter == nullptr || Movement == nullptr || World == nullptr || State.bAttached)
	{
		return false;
	}

	const FVector HeroPosition = OwnerCharacter->GetActorLocation();

	if (!Movement->IsFalling())
	{
		// On the ground: hop first. The web is attached on a later tick, once airborne.
		const double Now = World->GetTimeSeconds();
		if (Now - LastGroundLaunchTime >= GroundLaunchCooldown)
		{
			LastGroundLaunchTime = Now;
			OwnerCharacter->LaunchCharacter(FVector(0.0, 0.0, GroundLaunchSpeed), false, true);
		}
		return false;
	}

	if (!HasEnoughAirborneHeight(HeroPosition))
	{
		return false;
	}

	std::vector<FNPSwingAnchorCandidate> Candidates;
	GatherAnchorCandidates(HeroPosition, Movement->Velocity, OwnerCharacter, Candidates);
	if (Candidates.empty())
	{
		return false;
	}

	FNPSwingAnchorQuery Query;
	Query.Position = HeroPosition;
	Query.Velocity = Movement->Velocity;
	Query.FallbackForward = FRotator(0.0f, ControlYaw, 0.0f).Vector();
	Query.LastSideSign = LastSideSign;

	const FNPSwingAnchorResult Best = FNPSwingAnchorSelector::SelectBest(Candidates, Query, Tuning);
	if (Best.Index < 0)
	{
		return false;
	}

	State.Position = HeroPosition;
	State.Velocity = Movement->Velocity;
	if (!FNPSwingSolver::Attach(State, Candidates[static_cast<size_t>(Best.Index)].Point, Tuning))
	{
		return false;
	}

	LastSideSign = Best.SideSign;

	// While swinging this component drives the capsule, so the movement component is switched off.
	Movement->StopMovementImmediately();
	Movement->DisableMovement();

	UE_LOG(LogNightPatrol, Verbose, TEXT("Web attached: rope %.0f cm, side %.0f"), State.RopeLength, LastSideSign);
	OnWebAttached.Broadcast(State.Anchor, static_cast<float>(State.RopeLength));
	return true;
}

void UNPSwingComponent::ReleaseWeb(bool bJumpBoost)
{
	if (!State.bAttached)
	{
		return;
	}

	FNPSwingSolver::Release(State, Tuning, bJumpBoost);

	if (UCharacterMovementComponent* Movement = CachedMovement.Get())
	{
		// Hand the velocity back to the movement component: momentum is preserved.
		Movement->SetMovementMode(MOVE_Falling);
		Movement->Velocity = State.Velocity;
	}

	OnWebReleased.Broadcast(bJumpBoost);
}

void UNPSwingComponent::SimulateSwing(float DeltaTime)
{
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = CachedMovement.Get();
	if (OwnerCharacter == nullptr || Movement == nullptr)
	{
		ReleaseWeb(false);
		return;
	}

	const FVector StartPosition = OwnerCharacter->GetActorLocation();
	State.Position = StartPosition;

	// Player input: pump along the direction of travel, steer sideways relative to the camera.
	FVector ExternalAcceleration = FVector::ZeroVector;
	if (!MoveInput.IsNearlyZero())
	{
		const FVector TravelDirection = State.Velocity.GetSafeNormal();
		ExternalAcceleration += TravelDirection * (MoveInput.Y * Tuning.PumpAcceleration);

		const FRotator YawRotation(0.0f, ControlYaw, 0.0f);
		ExternalAcceleration += FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y) * (MoveInput.X * Tuning.SteerAcceleration);
	}

	FNPSwingSolver::Step(State, Tuning, ExternalAcceleration, bReelIn ? 1.0 : 0.0, DeltaTime);

	// The solver proposes a position; the sweep decides what is reachable.
	FVector ActualPosition = StartPosition;
	bool bTouchedGround = false;
	const bool bBlocked = MoveWithCollision(State.Position, ActualPosition, bTouchedGround);
	State.Position = ActualPosition;
	if (bBlocked && DeltaTime > UE_SMALL_NUMBER)
	{
		// Keep the solver consistent with the real motion after sliding along a surface.
		State.Velocity = (ActualPosition - StartPosition) / DeltaTime;
	}

	Movement->Velocity = State.Velocity; // readable by the animation blueprint

	// Face the direction of travel.
	const FVector PlanarVelocity(State.Velocity.X, State.Velocity.Y, 0.0);
	if (PlanarVelocity.SizeSquared() > FMath::Square(50.0))
	{
		OwnerCharacter->SetActorRotation(FRotator(0.0f, PlanarVelocity.Rotation().Yaw, 0.0f));
	}

	if (bTouchedGround)
	{
		// Feet reached walkable ground: end the swing and let the movement component land.
		ReleaseWeb(false);
	}
}

void UNPSwingComponent::GatherAnchorCandidates(const FVector& HeroPosition, const FVector& HeroVelocity, const AActor* IgnoreActor, std::vector<FNPSwingAnchorCandidate>& OutCandidates) const
{
	const UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	FNPSwingAnchorQuery Query;
	Query.Position = HeroPosition;
	Query.Velocity = HeroVelocity;
	Query.FallbackForward = FRotator(0.0f, ControlYaw, 0.0f).Vector();
	Query.LastSideSign = LastSideSign;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(NPWebAnchorSearch), false, IgnoreActor);

	// A fan of rays around the direction of travel: 3 elevations x 5 azimuths.
	static const double AzimuthOffsets[] = { -50.0, -25.0, 0.0, 25.0, 50.0 };
	static const double Elevations[] = { 30.0, 50.0, 70.0 };

	for (const double Elevation : Elevations)
	{
		for (const double Azimuth : AzimuthOffsets)
		{
			const FVector Direction = FNPSwingAnchorSelector::ComputeSearchDirection(Query, Tuning, Azimuth, Elevation);
			const FVector End = HeroPosition + Direction * Tuning.MaxRopeLength;

			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, HeroPosition, End, AnchorTraceChannel, QueryParams) && Hit.bBlockingHit)
			{
				if (!IsValidAnchorHit(Hit))
				{
					continue;
				}
				FNPSwingAnchorCandidate Candidate;
				Candidate.Point = Hit.ImpactPoint;
				Candidate.Normal = Hit.ImpactNormal;
				OutCandidates.push_back(Candidate);
			}
		}
	}
}

bool UNPSwingComponent::IsValidAnchorHit(const FHitResult& Hit) const
{
	const AActor* HitActor = Hit.GetActor();
	if (HitActor == nullptr || HitActor->IsA<APawn>())
	{
		return false; // never attach to characters
	}
	if (bRequireStaticAnchor)
	{
		const UPrimitiveComponent* Component = Hit.GetComponent();
		if (Component == nullptr || Component->Mobility != EComponentMobility::Static)
		{
			return false;
		}
	}
	if (!RequiredAnchorTag.IsNone() && !HitActor->ActorHasTag(RequiredAnchorTag))
	{
		return false;
	}
	return true;
}

bool UNPSwingComponent::HasEnoughAirborneHeight(const FVector& HeroPosition) const
{
	const UWorld* World = GetWorld();
	const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (World == nullptr || OwnerCharacter == nullptr || MinAirborneHeight <= 0.0)
	{
		return true;
	}

	const float CapsuleHalfHeight = OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Start = HeroPosition - FVector(0.0, 0.0, CapsuleHalfHeight);
	const FVector End = Start - FVector(0.0, 0.0, MinAirborneHeight);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(NPWebAirborneCheck), false, OwnerCharacter);
	FHitResult Hit;
	return !World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams);
}

bool UNPSwingComponent::MoveWithCollision(const FVector& TargetPosition, FVector& OutActualPosition, bool& bOutTouchedGround)
{
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (OwnerCharacter == nullptr)
	{
		OutActualPosition = TargetPosition;
		bOutTouchedGround = false;
		return false;
	}

	FVector Current = OwnerCharacter->GetActorLocation();
	FVector Remaining = TargetPosition - Current;
	bool bBlocked = false;
	bOutTouchedGround = false;

	for (int32 Iteration = 0; Iteration < 3; ++Iteration)
	{
		if (Remaining.IsNearlyZero(0.01))
		{
			break;
		}

		FHitResult Hit;
		OwnerCharacter->SetActorLocation(Current + Remaining, true, &Hit, ETeleportType::None);
		Current = OwnerCharacter->GetActorLocation();

		if (!Hit.bBlockingHit)
		{
			break;
		}

		bBlocked = true;
		if (Hit.Normal.Z > 0.7f)
		{
			bOutTouchedGround = true;
		}

		// Slide: keep only the part of the remaining motion that lies in the surface plane.
		Remaining = FVector::VectorPlaneProject(TargetPosition - Current, Hit.Normal);
	}

	OutActualPosition = Current;
	return bBlocked;
}
