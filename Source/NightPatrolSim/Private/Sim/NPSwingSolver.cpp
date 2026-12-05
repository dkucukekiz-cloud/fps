// Web swing physics solver. See NPSwingSolver.h for the model description.

#include "Sim/NPSwingSolver.h"

namespace NPSwingPrivate
{
	/** Tiny tolerance used when normalising vectors and comparing distances (cm). */
	static constexpr double VectorTolerance = 1.0e-8;
}

bool FNPSwingSolver::Attach(FNPSwingState& State, const FVector& Anchor, const FNPSwingTuning& Tuning)
{
	const double Distance = FVector::DotProduct(State.Position - Anchor, State.Position - Anchor);
	const double MinSq = Tuning.MinRopeLength * Tuning.MinRopeLength;
	const double MaxSq = Tuning.MaxRopeLength * Tuning.MaxRopeLength;
	if (Distance < MinSq || Distance > MaxSq)
	{
		return false;
	}

	State.bAttached = true;
	State.Anchor = Anchor;
	State.RopeLength = FMath::Sqrt(Distance);
	State.bRopeTaut = false;
	State.Tension = 0.0;
	return true;
}

void FNPSwingSolver::Release(FNPSwingState& State, const FNPSwingTuning& Tuning, bool bJumpBoost)
{
	State.bAttached = false;
	State.bRopeTaut = false;
	State.Tension = 0.0;
	State.Velocity = State.Velocity * Tuning.ReleaseSpeedScale;
	if (bJumpBoost)
	{
		State.Velocity.Z += Tuning.ReleaseJumpBoost;
	}
}

namespace NPSwingPrivate
{
	/** Non-constraint acceleration: gravity + player input - air drag. */
	FVector ComputeAcceleration(const FVector& Velocity, const FNPSwingTuning& Tuning, const FVector& ExternalAcceleration)
	{
		const double Speed = Velocity.Size();
		return Tuning.Gravity + ExternalAcceleration - Velocity * (Tuning.LinearDrag + Tuning.QuadraticDrag * Speed);
	}
}

FNPSwingStepResult FNPSwingSolver::Step(FNPSwingState& State, const FNPSwingTuning& Tuning, const FVector& ExternalAcceleration, double ReelInput, double DeltaTime)
{
	FNPSwingStepResult Result;
	if (!(DeltaTime > 0.0))
	{
		return Result;
	}

	const double MaxSubstep = FMath::Max(Tuning.MaxSubstep, 1.0e-5);
	const int32 MaxSubsteps = FMath::Max(Tuning.MaxSubsteps, 1);
	const int32 NumSubsteps = FMath::Clamp(FMath::CeilToInt(DeltaTime / MaxSubstep), 1, MaxSubsteps);
	const double H = DeltaTime / static_cast<double>(NumSubsteps);
	Result.Substeps = NumSubsteps;

	for (int32 StepIndex = 0; StepIndex < NumSubsteps; ++StepIndex)
	{
		const double OldLength = State.RopeLength;

		// --- Rope length for this sub-step --------------------------------------------------------
		double NewLength = OldLength;
		if (State.bAttached)
		{
			if (ReelInput > 0.0)
			{
				NewLength -= Tuning.ReelInSpeed * ReelInput * H;
			}
			else if (ReelInput < 0.0)
			{
				NewLength += Tuning.ReelOutSpeed * (-ReelInput) * H;
			}
			NewLength = FMath::Clamp(NewLength, Tuning.MinRopeLength, Tuning.MaxRopeLength);
		}
		const bool bReelingIn = State.bAttached && NewLength < OldLength;

		// --- First half kick (velocity Verlet / RATTLE) ---------------------------------------------
		const FVector VelocityHalf = State.Velocity + NPSwingPrivate::ComputeAcceleration(State.Velocity, Tuning, ExternalAcceleration) * (0.5 * H);

		// --- Drift ---------------------------------------------------------------------------------
		FVector NewPosition = State.Position + VelocityHalf * H;

		// --- Position constraint (SHAKE) ------------------------------------------------------------
		// The rope is an inextensible, non-pushing constraint: it only acts when the hero would leave
		// the sphere of radius NewLength around the anchor.
		bool bConstraintActive = false;
		if (State.bAttached)
		{
			const FVector ToHero = NewPosition - State.Anchor;
			const double Distance = ToHero.Size();
			if (Distance > NewLength && Distance > NPSwingPrivate::VectorTolerance)
			{
				NewPosition = State.Anchor + ToHero * (NewLength / Distance);
				bConstraintActive = true;
			}
		}

		// Velocity that is consistent with the corrected position (this is the SHAKE multiplier term).
		FVector NewVelocity = bConstraintActive ? (NewPosition - State.Position) / H : VelocityHalf;

		// --- Second half kick -------------------------------------------------------------------------
		NewVelocity = NewVelocity + NPSwingPrivate::ComputeAcceleration(NewVelocity, Tuning, ExternalAcceleration) * (0.5 * H);

		// --- Velocity constraint (RATTLE) -------------------------------------------------------------
		if (bConstraintActive)
		{
			const FVector Outward = (NewPosition - State.Anchor).GetSafeNormal(NPSwingPrivate::VectorTolerance);
			FVector Tangential = NewVelocity - Outward * FVector::DotProduct(NewVelocity, Outward);
			if (bReelingIn && NewLength > NPSwingPrivate::VectorTolerance)
			{
				// Shortening the rope conserves angular momentum about the anchor: v_t * L = const.
				Tangential = Tangential * FMath::Min(OldLength / NewLength, Tuning.MaxReelAngularGain);
			}
			NewVelocity = Tangential;
		}

		State.Position = NewPosition;
		State.Velocity = NewVelocity;
		State.RopeLength = NewLength;

		// --- Tension ----------------------------------------------------------------------------------
		if (bConstraintActive)
		{
			// Tension per unit mass for circular motion: T = v_t^2 / L + (non-rope forces) . outward.
			const FVector OutwardTaut = (State.Position - State.Anchor).GetSafeNormal(NPSwingPrivate::VectorTolerance);
			const double NonRopeRadial = FVector::DotProduct(Tuning.Gravity + ExternalAcceleration, OutwardTaut);
			const double Centripetal = State.Velocity.SizeSquared() / FMath::Max(NewLength, 1.0);
			State.Tension = FMath::Max(0.0, Centripetal + NonRopeRadial);
			State.bRopeTaut = State.Tension > 0.0;
			if (!State.bRopeTaut)
			{
				State.Tension = 0.0; // a negative tension means the rope would have to push: it goes slack
			}
		}
		else
		{
			State.bRopeTaut = false;
			State.Tension = 0.0;
		}

		// --- Safety clamp -----------------------------------------------------------------------------
		const double NewSpeed = State.Velocity.Size();
		if (NewSpeed > Tuning.MaxSpeed)
		{
			State.Velocity = State.Velocity * (Tuning.MaxSpeed / NewSpeed);
			Result.bSpeedClamped = true;
		}
	}

	Result.bRopeTaut = State.bRopeTaut;
	Result.Tension = State.Tension;
	return Result;
}

double FNPSwingSolver::ComputeMechanicalEnergyPerMass(const FNPSwingState& State, const FNPSwingTuning& Tuning)
{
	// E = 0.5 v^2 + g z with g = -Gravity.Z (positive).
	return 0.5 * State.Velocity.SizeSquared() - Tuning.Gravity.Z * State.Position.Z;
}

double FNPSwingSolver::ComputeAngularMomentumPerMass(const FNPSwingState& State)
{
	return FVector::CrossProduct(State.Position - State.Anchor, State.Velocity).Size();
}
