// Web swing physics: a point mass on an inextensible, non-pushing rope under gravity and air drag.
//
// Model
//   - The hero is a point mass. Forces: gravity, linear + quadratic air drag, player input acceleration.
//   - The web is a distance constraint (inequality): |P - Anchor| <= RopeLength.
//     When the hero would leave the sphere the position is projected back and the outward radial
//     velocity is removed (inelastic rope). The rope can never push: tension is clamped at zero and
//     a rope that would have to push simply goes slack.
//   - Reeling in conserves angular momentum about the anchor (tangential speed scales with 1/L),
//     which is why a swing accelerates when the rope is shortened.
//   - Releasing the web keeps the velocity unchanged (pure momentum conservation) unless a tuning
//     value explicitly asks for a boost.
//
// Units: centimetres, seconds.
// Integration: velocity Verlet in fixed sub-steps with a position-based rope projection and a
// matching velocity projection. Properties:
//   - Unconditionally stable for the rope constraint; the rope length is exact every sub-step.
//   - Frame-rate independent: the sub-step size is fixed (MaxSubstep), only the number of
//     sub-steps changes with the frame time, so the motion is the same at 30, 60 or 144 FPS.
//   - Slightly dissipative while the rope is taut (about 0.04 % energy per quarter swing at the
//     default sub-step of 1/240 s), which is two orders of magnitude smaller than the physical
//     air drag. The error shrinks with the sub-step size (see the host tests).

#pragma once

#include "CoreMinimal.h"
#include "NPSwingSolver.generated.h"

/** Gameplay-tunable parameters of the swing simulation. Defaults are physically neutral. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPSwingTuning
{
	GENERATED_BODY()

	/** World gravity acceleration in cm/s^2. Matches the Unreal default of -980. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	FVector Gravity = FVector(0.0, 0.0, -980.0);

	/**
	 * Quadratic air drag coefficient k in a = -k * |v| * v (unit: 1/cm).
	 * With the default gravity this gives a terminal velocity of about 4400 cm/s (44 m/s).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (ClampMin = "0.0"))
	double QuadraticDrag = 0.00005;

	/** Linear damping coefficient (unit: 1/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (ClampMin = "0.0"))
	double LinearDrag = 0.015;

	/** Shortest rope the hero will attach with or reel in to (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope", meta = (ClampMin = "1.0"))
	double MinRopeLength = 250.0;

	/** Longest rope the hero can attach with (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope", meta = (ClampMin = "1.0"))
	double MaxRopeLength = 6500.0;

	/** Rope shortening speed while reeling in (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope", meta = (ClampMin = "0.0"))
	double ReelInSpeed = 1200.0;

	/** Rope lengthening speed while reeling out (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope", meta = (ClampMin = "0.0"))
	double ReelOutSpeed = 1500.0;

	/** Upper bound for the per-sub-step angular momentum gain while reeling in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope", meta = (ClampMin = "1.0"))
	double MaxReelAngularGain = 1.6;

	/** Safety clamp for the hero speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits", meta = (ClampMin = "1.0"))
	double MaxSpeed = 6000.0;

	/** Acceleration applied along the travel direction while the player pumps the swing (cm/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (ClampMin = "0.0"))
	double PumpAcceleration = 1600.0;

	/** Acceleration applied sideways while the player steers the swing (cm/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (ClampMin = "0.0"))
	double SteerAcceleration = 1800.0;

	/** Velocity multiplier applied at release. 1.0 = pure momentum conservation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Release", meta = (ClampMin = "0.0"))
	double ReleaseSpeedScale = 1.0;

	/** Extra upward velocity added when the player jumps off the web (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Release")
	double ReleaseJumpBoost = 350.0;

	/** Largest integration sub-step (s). Smaller values are more accurate and more expensive. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Integration", meta = (ClampMin = "0.0001"))
	double MaxSubstep = 1.0 / 240.0;

	/** Upper bound on sub-steps per call so that a frame hitch cannot stall the game. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Integration", meta = (ClampMin = "1"))
	int32 MaxSubsteps = 16;

	/** An anchor must be at least this far above the hero (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor", meta = (ClampMin = "0.0"))
	double MinAnchorHeightAbove = 300.0;

	/** Preferred height of an anchor above the hero (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor", meta = (ClampMin = "0.0"))
	double IdealAnchorHeightAbove = 2200.0;

	/** An anchor higher than this above the hero is ignored (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor", meta = (ClampMin = "0.0"))
	double MaxAnchorHeightAbove = 6000.0;

	/** Preferred rope elevation angle above the horizon (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	double PreferredElevationDeg = 50.0;
};

/** Complete simulation state of the swinging hero. */
struct FNPSwingState
{
	FVector Position = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	bool bAttached = false;
	FVector Anchor = FVector::ZeroVector;
	double RopeLength = 0.0;
	bool bRopeTaut = false;
	/** Rope tension per unit mass (cm/s^2). Never negative. */
	double Tension = 0.0;
};

/** Result of one simulation step. */
struct FNPSwingStepResult
{
	int32 Substeps = 0;
	bool bRopeTaut = false;
	double Tension = 0.0;
	bool bSpeedClamped = false;
};

/** Stateless solver functions. All methods are deterministic. */
class NIGHTPATROLSIM_API FNPSwingSolver
{
public:
	/**
	 * Attaches the hero to an anchor with a rope as long as the current distance.
	 * Returns false (and leaves the state untouched) when the anchor is closer than MinRopeLength
	 * or farther than MaxRopeLength.
	 */
	static bool Attach(FNPSwingState& State, const FVector& Anchor, const FNPSwingTuning& Tuning);

	/**
	 * Releases the web. Velocity is preserved (times ReleaseSpeedScale); when bJumpBoost is true
	 * ReleaseJumpBoost is added to the vertical velocity.
	 */
	static void Release(FNPSwingState& State, const FNPSwingTuning& Tuning, bool bJumpBoost = false);

	/**
	 * Advances the simulation by DeltaTime.
	 * @param ExternalAcceleration Extra acceleration from player input or game systems (cm/s^2).
	 * @param ReelInput            +1 reels in, -1 reels out, 0 holds the rope length.
	 */
	static FNPSwingStepResult Step(FNPSwingState& State, const FNPSwingTuning& Tuning, const FVector& ExternalAcceleration, double ReelInput, double DeltaTime);

	/** Mechanical energy per unit mass (kinetic + potential). Useful for tests and debug HUD. */
	static double ComputeMechanicalEnergyPerMass(const FNPSwingState& State, const FNPSwingTuning& Tuning);

	/** Angular momentum per unit mass about the anchor (cm^2/s). */
	static double ComputeAngularMomentumPerMass(const FNPSwingState& State);
};
