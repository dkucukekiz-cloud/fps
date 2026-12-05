// Web swing component: finds anchors with ray casts, runs the swing physics and moves the hero
// capsule with collision.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "Sim/NPSwingAnchor.h"
#include "Sim/NPSwingSolver.h"

#include <vector>

#include "NPSwingComponent.generated.h"

class ACharacter;
class UCharacterMovementComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNPOnWebAttached, FVector, Anchor, float, RopeLength);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnWebReleased, bool, bJumpBoost);

/**
 * Physics based web swinging.
 *  - Anchor search: a fan of ray casts around the direction of travel; FNPSwingAnchorSelector
 *    scores the hits and picks the best one (ahead, above, alternating sides, surface facing the hero).
 *  - Physics: FNPSwingSolver (gravity, drag, inextensible non-pushing rope, angular momentum
 *    conserving reel-in, momentum preserving release).
 *  - Collision: every step moves the capsule with a sweep and slides along blocking surfaces, so
 *    the hero can never pass through geometry. The solver state is corrected to the real motion.
 * The component does not draw the web. A visual component (Niagara ribbon or cable) listens to
 * OnWebAttached / OnWebReleased and reads GetWebAnchor / GetWebLength.
 */
UCLASS(ClassGroup = (NightPatrol), meta = (BlueprintSpawnableComponent))
class NIGHTPATROLHERO_API UNPSwingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNPSwingComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Physics and anchor selection parameters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Swing")
	FNPSwingTuning Tuning;

	/** Collision channel used to find anchor surfaces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Swing")
	TEnumAsByte<ECollisionChannel> AnchorTraceChannel = ECC_Visibility;

	/** When true only static geometry can hold a web (buildings, bridges). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Swing")
	bool bRequireStaticAnchor = false;

	/** Optional actor tag required on anchor actors (for example "WebAnchor"). Empty = no filter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Swing")
	FName RequiredAnchorTag = NAME_None;

	/** Minimum height above the ground before a swing can start (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Swing", meta = (ClampMin = "0.0"))
	double MinAirborneHeight = 150.0;

	/** Upward launch speed when the swing button is pressed on the ground (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Swing", meta = (ClampMin = "0.0"))
	double GroundLaunchSpeed = 650.0;

	/** Minimum time between two ground launches (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Swing", meta = (ClampMin = "0.0"))
	double GroundLaunchCooldown = 0.4;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Swing")
	FNPOnWebAttached OnWebAttached;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Swing")
	FNPOnWebReleased OnWebReleased;

	/**
	 * Looks for an anchor and attaches the web. On the ground the hero is launched upward first and
	 * the attach is retried on later ticks while the swing button is held.
	 */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Swing")
	bool TryAttachWeb();

	/** Lets go of the web. The current velocity (momentum) is preserved. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Swing")
	void ReleaseWeb(bool bJumpBoost = false);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Swing")
	bool IsSwinging() const { return State.bAttached; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Swing")
	bool IsWebTaut() const { return State.bRopeTaut; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Swing")
	FVector GetWebAnchor() const { return State.Anchor; }

	/** Unit vector from the hero towards the anchor. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Swing")
	FVector GetWebDirection() const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Swing")
	float GetWebLength() const { return static_cast<float>(State.RopeLength); }

	/** Rope tension per unit mass (cm/s^2). 980 = the hero's weight at rest. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Swing")
	float GetWebTension() const { return static_cast<float>(State.Tension); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Swing")
	float GetSpeed() const { return static_cast<float>(State.Velocity.Size()); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Swing")
	FVector GetVelocity() const { return State.Velocity; }

	/** Called by the character every frame with the current input state. */
	void SetControlInput(const FVector2D& InMoveInput, bool bInReelIn, float InControlYaw);

private:
	void SimulateSwing(float DeltaTime);
	void GatherAnchorCandidates(const FVector& HeroPosition, const FVector& HeroVelocity, const AActor* IgnoreActor, std::vector<FNPSwingAnchorCandidate>& OutCandidates) const;
	bool IsValidAnchorHit(const FHitResult& Hit) const;
	bool HasEnoughAirborneHeight(const FVector& HeroPosition) const;
	bool MoveWithCollision(const FVector& TargetPosition, FVector& OutActualPosition, bool& bOutTouchedGround);

	FNPSwingState State;
	FVector2D MoveInput = FVector2D::ZeroVector;
	bool bReelIn = false;
	float ControlYaw = 0.0f;
	double LastSideSign = 0.0;
	double LastGroundLaunchTime = -1000.0;

	TWeakObjectPtr<UCharacterMovementComponent> CachedMovement;
};
