// Host-side unit tests for the engine-independent NightPatrolSim module.
//
// These tests compile the real simulation sources (Source/NightPatrolSim) with a host compiler and
// the small API shim in Tests/HostSim/Shim. They verify the swing physics, the anchor selection and
// the city layout generator. They do NOT verify anything that needs the Unreal Engine itself
// (UObject, world, rendering, Blueprints) - that is covered by the UE automation tests.

#include "CoreMinimal.h" // host shim, not the Unreal header

#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>

#include "Sim/NPCityLayout.h"
#include "Sim/NPSwingAnchor.h"
#include "Sim/NPSwingSolver.h"

#include "test_framework.h"

namespace NPTest
{
	FNPSwingTuning MakeNoDragTuning()
	{
		FNPSwingTuning Tuning;
		Tuning.LinearDrag = 0.0;
		Tuning.QuadraticDrag = 0.0;
		return Tuning;
	}

	/**
	 * Swings a pendulum released from rest at AngleFromVerticalDeg for DurationSeconds and returns the
	 * peak speed (which occurs at the bottom of the arc). Optionally reports the largest rope
	 * extension and the smallest tension seen.
	 */
	double MeasurePendulumPeakSpeed(const FNPSwingTuning& Tuning, double RopeLength, double AngleFromVerticalDeg, double DurationSeconds, double* OutMaxDistance, double* OutMinTension)
	{
		const double Angle = FMath::DegreesToRadians(AngleFromVerticalDeg);
		FNPSwingState State;
		State.Anchor = FVector(0.0, 0.0, 10000.0);
		State.Position = State.Anchor + FVector(RopeLength * FMath::Sin(Angle), 0.0, -RopeLength * FMath::Cos(Angle));
		State.Velocity = FVector::ZeroVector;
		if (!FNPSwingSolver::Attach(State, State.Anchor, Tuning))
		{
			return -1.0;
		}

		double MaxSpeed = 0.0;
		double MaxDistance = 0.0;
		double MinTension = 1.0e30;
		const int32 NumSteps = FMath::RoundToInt(DurationSeconds * 120.0);
		for (int32 Step = 0; Step < NumSteps; ++Step)
		{
			FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 120.0);
			MaxSpeed = FMath::Max(MaxSpeed, State.Velocity.Size());
			MaxDistance = FMath::Max(MaxDistance, (State.Position - State.Anchor).Size());
			MinTension = FMath::Min(MinTension, State.Tension);
		}
		if (OutMaxDistance != nullptr)
		{
			*OutMaxDistance = MaxDistance;
		}
		if (OutMinTension != nullptr)
		{
			*OutMinTension = MinTension;
		}
		return MaxSpeed;
	}

	const FNPCityLayout& GetDefaultCity()
	{
		static FNPCityLayout Layout;
		static bool bGenerated = false;
		if (!bGenerated)
		{
			FNPCityConfig Config;
			FNPCityGenerator::Generate(Config, Layout);
			bGenerated = true;
		}
		return Layout;
	}
}

// ---------------------------------------------------------------------------------------------------
// Swing solver
// ---------------------------------------------------------------------------------------------------

NP_TEST(Swing_FreeFallMatchesAnalyticSolution)
{
	const FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	FNPSwingState State;
	State.Position = FVector(0.0, 0.0, 10000.0);
	const double DeltaTime = 1.0 / 60.0;
	FNPSwingStepResult FirstResult;
	for (int32 Step = 0; Step < 60; ++Step)
	{
		const FNPSwingStepResult Result = FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, DeltaTime);
		if (Step == 0)
		{
			FirstResult = Result;
		}
	}
	CHECK(FirstResult.Substeps >= 1);

	// Velocity Verlet is exact for constant acceleration: v = -g t, z = z0 - g t^2 / 2.
	CHECK_NEAR(State.Velocity.Z, -980.0, 1.0e-6);
	CHECK_NEAR(State.Position.Z, 10000.0 - 490.0, 1.0e-6);
	CHECK_NEAR(State.Velocity.X, 0.0, 1.0e-9);
	CHECK_NEAR(State.Velocity.Y, 0.0, 1.0e-9);
}

NP_TEST(Swing_PendulumConservesEnergyAndMatchesBottomSpeed)
{
	const FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	const double RopeLength = 2000.0;
	const double Angle = FMath::DegreesToRadians(45.0);

	FNPSwingState State;
	State.Anchor = FVector(0.0, 0.0, 10000.0);
	State.Position = State.Anchor + FVector(RopeLength * FMath::Sin(Angle), 0.0, -RopeLength * FMath::Cos(Angle));
	State.Velocity = FVector::ZeroVector;
	CHECK(FNPSwingSolver::Attach(State, State.Anchor, Tuning));
	CHECK_NEAR(State.RopeLength, RopeLength, 1.0e-6);

	const double InitialEnergy = FNPSwingSolver::ComputeMechanicalEnergyPerMass(State, Tuning);
	double MaxSpeed = 0.0;
	double MaxDistance = 0.0;
	double MinTension = 1.0e30;
	bool bPassedBottom = false;
	// Quarter period is 2.24 s; three seconds cover the descent through the bottom of the arc.
	for (int32 Step = 0; Step < 360; ++Step)
	{
		FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 120.0);
		MaxSpeed = FMath::Max(MaxSpeed, State.Velocity.Size());
		MaxDistance = FMath::Max(MaxDistance, (State.Position - State.Anchor).Size());
		MinTension = FMath::Min(MinTension, State.Tension);
		bPassedBottom = bPassedBottom || (State.Position.X <= 0.0);
	}
	CHECK(bPassedBottom);

	// Energy conservation: v_bottom^2 = 2 g L (1 - cos(theta0)).
	const double ExpectedSpeed = FMath::Sqrt(2.0 * 980.0 * RopeLength * (1.0 - FMath::Cos(Angle)));
	CHECK_NEAR(MaxSpeed, ExpectedSpeed, ExpectedSpeed * 0.005); // 0.5 %: integrator dissipation

	// The rope is inextensible and can never push.
	CHECK(MaxDistance <= RopeLength + 1.0e-6);
	CHECK(MinTension >= 0.0);

	const double FinalEnergy = FNPSwingSolver::ComputeMechanicalEnergyPerMass(State, Tuning);
	CHECK_NEAR(FinalEnergy, InitialEnergy, FMath::Abs(InitialEnergy) * 1.0e-3);
}

NP_TEST(Swing_HangingAtRestCarriesGravityTension)
{
	const FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	FNPSwingState State;
	State.Anchor = FVector(0.0, 0.0, 5000.0);
	State.Position = FVector(0.0, 0.0, 3000.0);
	State.Velocity = FVector::ZeroVector;
	CHECK(FNPSwingSolver::Attach(State, State.Anchor, Tuning));

	for (int32 Step = 0; Step < 120; ++Step)
	{
		FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 120.0);
	}
	CHECK_NEAR(State.Position.Z, 3000.0, 1.0e-3);
	CHECK_NEAR(State.Velocity.Size(), 0.0, 1.0e-3);
	CHECK(State.bRopeTaut);
	CHECK_NEAR(State.Tension, 980.0, 1.0e-3);
}

NP_TEST(Swing_RopeGoesSlackAboveTheAnchor)
{
	const FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	FNPSwingState State;
	State.Anchor = FVector(0.0, 0.0, 5000.0);
	State.Position = FVector(0.0, 0.0, 7000.0); // directly above the anchor, rope at its limit
	State.Velocity = FVector::ZeroVector;
	CHECK(FNPSwingSolver::Attach(State, State.Anchor, Tuning));

	FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 60.0);
	CHECK(!State.bRopeTaut);
	CHECK_NEAR(State.Tension, 0.0, 1.0e-9);
	CHECK((State.Position - State.Anchor).Size() < 2000.0); // falling towards the anchor
}

NP_TEST(Swing_ReleasePreservesMomentum)
{
	const FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	const double RopeLength = 2000.0;
	const double Angle = FMath::DegreesToRadians(45.0);
	FNPSwingState State;
	State.Anchor = FVector(0.0, 0.0, 10000.0);
	State.Position = State.Anchor + FVector(RopeLength * FMath::Sin(Angle), 0.0, -RopeLength * FMath::Cos(Angle));
	State.Velocity = FVector::ZeroVector;
	CHECK(FNPSwingSolver::Attach(State, State.Anchor, Tuning));

	for (int32 Step = 0; Step < 120; ++Step)
	{
		FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 120.0);
	}
	CHECK(State.bAttached);
	const FVector VelocityBefore = State.Velocity;
	CHECK(VelocityBefore.Size() > 100.0);

	FNPSwingSolver::Release(State, Tuning, false);
	CHECK(!State.bAttached);
	CHECK(!State.bRopeTaut);
	CHECK_NEAR(State.Tension, 0.0, 1.0e-9);
	CHECK_NEAR((State.Velocity - VelocityBefore).Size(), 0.0, 1.0e-9);

	// Free flight continues from exactly that velocity. Velocity Verlet is exact for constant
	// acceleration: x = x0 + v dt + g dt^2 / 2.
	const FVector PositionAtRelease = State.Position;
	const double DeltaTime = 1.0 / 120.0;
	const FNPSwingStepResult Flight = FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, DeltaTime);
	CHECK(Flight.Substeps >= 1);
	const FVector Expected = PositionAtRelease + VelocityBefore * DeltaTime + Tuning.Gravity * (DeltaTime * DeltaTime * 0.5);
	CHECK_NEAR((State.Position - Expected).Size(), 0.0, 1.0e-6);
}

NP_TEST(Swing_JumpReleaseAddsUpwardBoost)
{
	FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	Tuning.ReleaseJumpBoost = 350.0;
	FNPSwingState State;
	State.Position = FVector(0.0, 0.0, 3000.0);
	State.Velocity = FVector(1000.0, 0.0, 0.0);
	CHECK(FNPSwingSolver::Attach(State, FVector(0.0, 0.0, 5000.0), Tuning));
	FNPSwingSolver::Release(State, Tuning, true);
	CHECK_NEAR(State.Velocity.X, 1000.0, 1.0e-9);
	CHECK_NEAR(State.Velocity.Z, 350.0, 1.0e-9);
}

NP_TEST(Swing_ReelInConservesAngularMomentum)
{
	FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	Tuning.Gravity = FVector::ZeroVector; // isolate the constraint
	FNPSwingState State;
	State.Anchor = FVector(0.0, 0.0, 5000.0);
	State.Position = FVector(0.0, 0.0, 3000.0);
	State.Velocity = FVector(1000.0, 0.0, 0.0);
	CHECK(FNPSwingSolver::Attach(State, State.Anchor, Tuning));
	const double InitialAngularMomentum = FNPSwingSolver::ComputeAngularMomentumPerMass(State);

	for (int32 Step = 0; Step < 120; ++Step)
	{
		FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 1.0, 1.0 / 240.0);
	}
	CHECK_NEAR(State.RopeLength, 1400.0, 1.0e-6);
	CHECK_NEAR(State.Velocity.Size(), 1000.0 * 2000.0 / 1400.0, 1.0);
	CHECK_NEAR(FNPSwingSolver::ComputeAngularMomentumPerMass(State), InitialAngularMomentum, InitialAngularMomentum * 1.0e-3);
}

NP_TEST(Swing_DragReducesPeakSpeed)
{
	const FNPSwingTuning NoDrag = NPTest::MakeNoDragTuning();
	FNPSwingTuning WithDrag; // default drag coefficients
	const double CleanPeak = NPTest::MeasurePendulumPeakSpeed(NoDrag, 2000.0, 45.0, 3.0, nullptr, nullptr);
	double MaxDistance = 0.0;
	double MinTension = 0.0;
	const double DraggedPeak = NPTest::MeasurePendulumPeakSpeed(WithDrag, 2000.0, 45.0, 3.0, &MaxDistance, &MinTension);
	CHECK(DraggedPeak < CleanPeak * 0.999);
	CHECK(DraggedPeak > CleanPeak * 0.75);
	CHECK(MaxDistance <= 2000.0 + 1.0e-6);
	CHECK(MinTension >= 0.0);
}

NP_TEST(Swing_IntegrationErrorShrinksWithSubstep)
{
	// The rope projection is first order: quartering the sub-step must clearly reduce the energy
	// error of a frictionless pendulum. The test fails if the error ever grows with a smaller step.
	FNPSwingTuning Coarse = NPTest::MakeNoDragTuning();
	Coarse.MaxSubstep = 1.0 / 120.0;
	FNPSwingTuning Fine = NPTest::MakeNoDragTuning();
	Fine.MaxSubstep = 1.0 / 960.0;

	auto MeasureEnergyError = [](const FNPSwingTuning& Tuning) -> double
	{
		const double RopeLength = 2000.0;
		const double Angle = FMath::DegreesToRadians(45.0);
		FNPSwingState State;
		State.Anchor = FVector(0.0, 0.0, 10000.0);
		State.Position = State.Anchor + FVector(RopeLength * FMath::Sin(Angle), 0.0, -RopeLength * FMath::Cos(Angle));
		State.Velocity = FVector::ZeroVector;
		if (!FNPSwingSolver::Attach(State, State.Anchor, Tuning))
		{
			return 1.0e30;
		}
		const double InitialEnergy = FNPSwingSolver::ComputeMechanicalEnergyPerMass(State, Tuning);
		for (int32 Step = 0; Step < 360; ++Step)
		{
			FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 120.0);
		}
		return FMath::Abs(FNPSwingSolver::ComputeMechanicalEnergyPerMass(State, Tuning) - InitialEnergy);
	};

	const double CoarseError = MeasureEnergyError(Coarse);
	const double FineError = MeasureEnergyError(Fine);
	CHECK(CoarseError > 0.0);
	CHECK(FineError > 0.0);
	CHECK(FineError < CoarseError * 0.5);
}

NP_TEST(Swing_AttachRejectsOutOfRangeAnchors)
{
	const FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	FNPSwingState State;
	State.Position = FVector(0.0, 0.0, 0.0);

	CHECK(!FNPSwingSolver::Attach(State, FVector(0.0, 0.0, 100.0), Tuning));   // closer than MinRopeLength
	CHECK(!State.bAttached);
	CHECK(!FNPSwingSolver::Attach(State, FVector(0.0, 0.0, 10000.0), Tuning)); // farther than MaxRopeLength
	CHECK(!State.bAttached);

	CHECK(FNPSwingSolver::Attach(State, FVector(0.0, 0.0, 2000.0), Tuning));
	CHECK(State.bAttached);
	CHECK_NEAR(State.RopeLength, 2000.0, 1.0e-9);
}

NP_TEST(Swing_SubstepCountAndZeroDeltaTime)
{
	const FNPSwingTuning Tuning = NPTest::MakeNoDragTuning();
	FNPSwingState State;
	State.Position = FVector(0.0, 0.0, 1000.0);

	const FNPSwingStepResult Slow = FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 30.0);
	CHECK(Slow.Substeps >= 8 && Slow.Substeps <= 9);

	const FVector PositionBefore = State.Position;
	const FNPSwingStepResult None = FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 0.0);
	CHECK(None.Substeps == 0);
	CHECK_NEAR((State.Position - PositionBefore).Size(), 0.0, 0.0);
}

NP_TEST(Swing_IsDeterministic)
{
	FNPSwingTuning Tuning;
	FNPSwingState First;
	FNPSwingState Second;
	First.Anchor = FVector(100.0, 200.0, 9000.0);
	First.Position = FVector(900.0, -300.0, 7500.0);
	First.Velocity = FVector(800.0, 300.0, -200.0);
	Second = First;
	CHECK(FNPSwingSolver::Attach(First, First.Anchor, Tuning));
	CHECK(FNPSwingSolver::Attach(Second, Second.Anchor, Tuning));
	for (int32 Step = 0; Step < 300; ++Step)
	{
		FNPSwingSolver::Step(First, Tuning, FVector(50.0, -20.0, 0.0), (Step % 60) < 30 ? 1.0 : 0.0, 1.0 / 60.0);
		FNPSwingSolver::Step(Second, Tuning, FVector(50.0, -20.0, 0.0), (Step % 60) < 30 ? 1.0 : 0.0, 1.0 / 60.0);
	}
	CHECK_NEAR((First.Position - Second.Position).Size(), 0.0, 0.0);
	CHECK_NEAR((First.Velocity - Second.Velocity).Size(), 0.0, 0.0);
	CHECK_NEAR(First.RopeLength, Second.RopeLength, 0.0);
}

// ---------------------------------------------------------------------------------------------------
// Anchor selection
// ---------------------------------------------------------------------------------------------------

NP_TEST(Anchor_SearchDirectionGeometry)
{
	FNPSwingTuning Tuning;
	FNPSwingAnchorQuery Query;
	Query.Position = FVector::ZeroVector;
	Query.Velocity = FVector(1000.0, 0.0, 0.0);

	const FVector Ahead = FNPSwingAnchorSelector::ComputeSearchDirection(Query, Tuning, 0.0, 0.0);
	CHECK_NEAR(Ahead.X, 1.0, 1.0e-9);
	CHECK_NEAR(Ahead.Z, 0.0, 1.0e-9);

	const FVector Right = FNPSwingAnchorSelector::ComputeSearchDirection(Query, Tuning, 90.0, 0.0);
	CHECK_NEAR(Right.Y, 1.0, 1.0e-9);

	const FVector Up = FNPSwingAnchorSelector::ComputeSearchDirection(Query, Tuning, 0.0, 90.0);
	CHECK_NEAR(Up.Z, 1.0, 1.0e-9);

	const FVector Diagonal = FNPSwingAnchorSelector::ComputeSearchDirection(Query, Tuning, 0.0, 45.0);
	CHECK_NEAR(Diagonal.X, 0.70710678, 1.0e-6);
	CHECK_NEAR(Diagonal.Z, 0.70710678, 1.0e-6);

	// Stationary hero: the fallback direction is used.
	Query.Velocity = FVector::ZeroVector;
	Query.FallbackForward = FVector(0.0, 1.0, 0.0);
	const FVector Fallback = FNPSwingAnchorSelector::ComputeSearchDirection(Query, Tuning, 0.0, 0.0);
	CHECK_NEAR(Fallback.Y, 1.0, 1.0e-9);
}

NP_TEST(Anchor_PrefersForwardAndAlternatesSides)
{
	FNPSwingTuning Tuning;
	FNPSwingAnchorQuery Query;
	Query.Position = FVector(0.0, 0.0, 1000.0);
	Query.Velocity = FVector(2000.0, 0.0, 0.0);

	std::vector<FNPSwingAnchorCandidate> Candidates(4);
	Candidates[0].Point = FVector(-2000.0, 0.0, 1500.0);  // behind the hero
	Candidates[0].Normal = FVector(1.0, 0.0, 0.0);
	Candidates[1].Point = FVector(1800.0, -1200.0, 2800.0); // ahead-left
	Candidates[1].Normal = FVector(-0.7, 0.7, 0.0);
	Candidates[2].Point = FVector(1800.0, 1200.0, 2800.0);  // ahead-right
	Candidates[2].Normal = FVector(-0.7, -0.7, 0.0);
	Candidates[3].Point = FVector(0.0, 0.0, 9000.0);      // out of range
	Candidates[3].Normal = FVector(0.0, 0.0, -1.0);

	Query.LastSideSign = 1.0; // previous anchor was on the right
	FNPSwingAnchorResult Result = FNPSwingAnchorSelector::SelectBest(Candidates, Query, Tuning);
	CHECK(Result.Index == 1);
	CHECK(Result.SideSign == -1.0);
	CHECK(Result.Score > 0.0);

	Query.LastSideSign = -1.0; // previous anchor was on the left
	Result = FNPSwingAnchorSelector::SelectBest(Candidates, Query, Tuning);
	CHECK(Result.Index == 2);
	CHECK(Result.SideSign == 1.0);

	// Only the unusable candidates remain.
	std::vector<FNPSwingAnchorCandidate> Unusable;
	Unusable.push_back(Candidates[0]);
	Unusable.push_back(Candidates[3]);
	Result = FNPSwingAnchorSelector::SelectBest(Unusable, Query, Tuning);
	CHECK(Result.Index == -1);
}

NP_TEST(Anchor_RejectsInvalidCandidates)
{
	FNPSwingTuning Tuning;
	FNPSwingAnchorQuery Query;
	Query.Position = FVector::ZeroVector;
	Query.Velocity = FVector(2000.0, 0.0, 0.0);

	auto IsRejected = [&Query, &Tuning](const FVector& Point, const FVector& Normal) -> bool
	{
		std::vector<FNPSwingAnchorCandidate> Candidates(1);
		Candidates[0].Point = Point;
		Candidates[0].Normal = Normal;
		return FNPSwingAnchorSelector::SelectBest(Candidates, Query, Tuning).Index < 0;
	};

	const FVector FacingHero(-1.0, 0.0, 0.0);
	CHECK(IsRejected(FVector(100.0, 0.0, 100.0), FacingHero));      // too close
	CHECK(IsRejected(FVector(7000.0, 0.0, 0.0), FacingHero));       // too far
	CHECK(IsRejected(FVector(1500.0, 0.0, 100.0), FacingHero));     // too low
	CHECK(IsRejected(FVector(100.0, 0.0, 6100.0), FacingHero));     // too high
	CHECK(IsRejected(FVector(-2000.0, 0.0, 2000.0), FVector(1.0, 0.0, 0.0))); // behind
	CHECK(IsRejected(FVector(2000.0, 0.0, 2000.0), FVector(1.0, 0.0, 0.0)));  // far side of the surface

	// A good anchor is accepted.
	CHECK(!IsRejected(FVector(2000.0, 500.0, 2500.0), FacingHero));
}

NP_TEST(Anchor_IsDeterministic)
{
	FNPSwingTuning Tuning;
	FNPSwingAnchorQuery Query;
	Query.Position = FVector(0.0, 0.0, 500.0);
	Query.Velocity = FVector(1500.0, 500.0, -300.0);
	Query.LastSideSign = -1.0;

	std::vector<FNPSwingAnchorCandidate> Candidates(3);
	Candidates[0].Point = FVector(1600.0, 900.0, 2400.0);
	Candidates[0].Normal = FVector(-0.8, -0.6, 0.0);
	Candidates[1].Point = FVector(1900.0, -700.0, 2600.0);
	Candidates[1].Normal = FVector(-0.8, 0.6, 0.0);
	Candidates[2].Point = FVector(2400.0, 100.0, 3100.0);
	Candidates[2].Normal = FVector(-1.0, 0.0, 0.0);

	const FNPSwingAnchorResult First = FNPSwingAnchorSelector::SelectBest(Candidates, Query, Tuning);
	const FNPSwingAnchorResult Second = FNPSwingAnchorSelector::SelectBest(Candidates, Query, Tuning);
	CHECK(First.Index == Second.Index);
	CHECK_NEAR(First.Score, Second.Score, 0.0);
	CHECK_NEAR(First.RopeLength, Second.RopeLength, 0.0);
}

// ---------------------------------------------------------------------------------------------------
// City layout
// ---------------------------------------------------------------------------------------------------

NP_TEST(City_WorldIs3_6KmSquare)
{
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	CHECK_NEAR(Layout.WorldMaxX - Layout.WorldMinX, 360000.0, 1.0e-6);
	CHECK_NEAR(Layout.WorldMaxY - Layout.WorldMinY, 360000.0, 1.0e-6);
	CHECK(Layout.NumAvenues >= 2);
	CHECK(Layout.NumStreets >= 2);
	CHECK(Layout.Blocks.size() == static_cast<size_t>((Layout.NumAvenues - 1) * (Layout.NumStreets - 1)));
}

NP_TEST(City_HasAtLeast1500Buildings)
{
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	CHECK(Layout.Buildings.size() >= 1500);
}

NP_TEST(City_BuildingsDoNotOverlap)
{
	const std::vector<FNPCityBuilding>& Buildings = NPTest::GetDefaultCity().Buildings;
	int32 Overlaps = 0;
	for (size_t IndexA = 0; IndexA < Buildings.size(); ++IndexA)
	{
		for (size_t IndexB = IndexA + 1; IndexB < Buildings.size(); ++IndexB)
		{
			if (Buildings[IndexA].Footprint.Intersects(Buildings[IndexB].Footprint, 1.0))
			{
				++Overlaps;
			}
		}
	}
	CHECK(Overlaps == 0);
}

NP_TEST(City_BuildingsStayInsideTheirBlocks)
{
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	int32 Violations = 0;
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		const bool bValidBlock = Building.BlockId >= 0 && Building.BlockId < static_cast<int32>(Layout.Blocks.size());
		if (!bValidBlock || !Layout.Blocks[static_cast<size_t>(Building.BlockId)].Bounds.Contains(Building.Footprint, -1.0e-6))
		{
			++Violations;
		}
	}
	CHECK(Violations == 0);
}

NP_TEST(City_BuildingsDoNotOverlapRoads)
{
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	int32 Violations = 0;
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		for (const FNPCityRoad& Road : Layout.Roads)
		{
			if (Building.Footprint.Intersects(Road.Bounds, 1.0))
			{
				++Violations;
			}
		}
	}
	CHECK(Violations == 0);
}

NP_TEST(City_StreetAndAvenueClearanceIsRespected)
{
	const FNPCityConfig Config;
	const std::vector<FNPCityBuilding>& Buildings = NPTest::GetDefaultCity().Buildings;
	int32 Violations = 0;
	for (size_t IndexA = 0; IndexA < Buildings.size(); ++IndexA)
	{
		const FNPGridRect& A = Buildings[IndexA].Footprint;
		for (size_t IndexB = IndexA + 1; IndexB < Buildings.size(); ++IndexB)
		{
			const FNPGridRect& B = Buildings[IndexB].Footprint;
			if (Buildings[IndexA].BlockId == Buildings[IndexB].BlockId)
			{
				continue; // same block: covered by the overlap test
			}
			const bool bOverlapX = A.MinX < B.MaxX - 1.0 && A.MaxX > B.MinX + 1.0;
			const bool bOverlapY = A.MinY < B.MaxY - 1.0 && A.MaxY > B.MinY + 1.0;
			if (bOverlapX)
			{
				const double GapY = FMath::Max(A.MinY - B.MaxY, B.MinY - A.MaxY);
				if (GapY < Config.StreetWidth - 1.0e-6)
				{
					++Violations;
				}
			}
			if (bOverlapY)
			{
				const double GapX = FMath::Max(A.MinX - B.MaxX, B.MinX - A.MaxX);
				if (GapX < Config.AvenueWidth - 1.0e-6)
				{
					++Violations;
				}
			}
		}
	}
	CHECK(Violations == 0);
}

NP_TEST(City_ParksContainNoBuildings)
{
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	int32 ParkBlocks = 0;
	for (const FNPCityBlock& Block : Layout.Blocks)
	{
		if (Block.bIsPark)
		{
			++ParkBlocks;
		}
	}
	CHECK(ParkBlocks > 0);

	int32 Violations = 0;
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		if (Layout.Blocks[static_cast<size_t>(Building.BlockId)].District == ENPDistrictType::Park)
		{
			++Violations;
		}
	}
	CHECK(Violations == 0);
}

NP_TEST(City_AllBuildingsInsideWorldBounds)
{
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	int32 Violations = 0;
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		const FNPGridRect& Footprint = Building.Footprint;
		if (!Footprint.IsValid()
			|| Footprint.MinX < Layout.WorldMinX || Footprint.MaxX > Layout.WorldMaxX
			|| Footprint.MinY < Layout.WorldMinY || Footprint.MaxY > Layout.WorldMaxY)
		{
			++Violations;
		}
	}
	CHECK(Violations == 0);
}

NP_TEST(City_HeightsAndFloorsAreConsistent)
{
	const FNPCityConfig Config;
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	int32 Violations = 0;
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		if (Building.Floors < 1 || Building.Height <= 0.0
			|| FMath::Abs(Building.Height - static_cast<double>(Building.Floors) * Config.FloorHeight) > 1.0e-6)
		{
			++Violations;
		}
	}
	CHECK(Violations == 0);
}

NP_TEST(City_DistrictHeightOrdering)
{
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	double SumFinancial = 0.0, SumResidential = 0.0, SumMidtown = 0.0, SumIndustrial = 0.0;
	int32 CountFinancial = 0, CountResidential = 0, CountMidtown = 0, CountIndustrial = 0;
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		switch (Building.District)
		{
		case ENPDistrictType::Financial: SumFinancial += Building.Height; ++CountFinancial; break;
		case ENPDistrictType::Residential: SumResidential += Building.Height; ++CountResidential; break;
		case ENPDistrictType::Midtown: SumMidtown += Building.Height; ++CountMidtown; break;
		case ENPDistrictType::Industrial: SumIndustrial += Building.Height; ++CountIndustrial; break;
		default: break;
		}
	}
	CHECK(CountFinancial > 0 && CountResidential > 0 && CountMidtown > 0 && CountIndustrial > 0);
	if (CountFinancial > 0 && CountResidential > 0 && CountMidtown > 0 && CountIndustrial > 0)
	{
		CHECK(SumFinancial / CountFinancial > SumResidential / CountResidential);
		CHECK(SumMidtown / CountMidtown > SumIndustrial / CountIndustrial);
	}
}

NP_TEST(City_ContainsAllDistrictTypesAndLandmarks)
{
	const FNPCityLayout& Layout = NPTest::GetDefaultCity();
	std::set<int32> Districts;
	for (const FNPCityBlock& Block : Layout.Blocks)
	{
		Districts.insert(static_cast<int32>(Block.District));
	}
	CHECK(Districts.size() == 9); // every ENPDistrictType value is present

	std::set<int32> Landmarks;
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		if (Building.LandmarkType != 0)
		{
			Landmarks.insert(Building.LandmarkType);
		}
	}
	CHECK(Landmarks.size() == 7); // one building for each landmark slot
}

NP_TEST(City_IsDeterministic)
{
	FNPCityConfig Config;
	FNPCityLayout First;
	FNPCityLayout Second;
	FNPCityGenerator::Generate(Config, First);
	FNPCityGenerator::Generate(Config, Second);
	CHECK(First.Buildings.size() == Second.Buildings.size());
	CHECK(First.Roads.size() == Second.Roads.size());
	if (First.Buildings.size() == Second.Buildings.size())
	{
		int32 Differences = 0;
		for (size_t Index = 0; Index < First.Buildings.size(); ++Index)
		{
			const FNPCityBuilding& A = First.Buildings[Index];
			const FNPCityBuilding& B = Second.Buildings[Index];
			if (A.Footprint.MinX != B.Footprint.MinX || A.Footprint.MaxY != B.Footprint.MaxY
				|| A.Height != B.Height || A.Seed != B.Seed || A.BlockId != B.BlockId)
			{
				++Differences;
			}
		}
		CHECK(Differences == 0);
	}
}

NP_TEST(City_DifferentSeedsProduceDifferentCities)
{
	FNPCityConfig ConfigA;
	ConfigA.Seed = 1;
	FNPCityConfig ConfigB;
	ConfigB.Seed = 2;
	FNPCityLayout LayoutA;
	FNPCityLayout LayoutB;
	FNPCityGenerator::Generate(ConfigA, LayoutA);
	FNPCityGenerator::Generate(ConfigB, LayoutB);

	int32 Differences = 0;
	const size_t Count = FMath::Min(LayoutA.Buildings.size(), LayoutB.Buildings.size());
	for (size_t Index = 0; Index < Count; ++Index)
	{
		if (LayoutA.Buildings[Index].Footprint.MinX != LayoutB.Buildings[Index].Footprint.MinX
			|| LayoutA.Buildings[Index].Height != LayoutB.Buildings[Index].Height)
		{
			++Differences;
		}
	}
	CHECK(Differences > 0 || LayoutA.Buildings.size() != LayoutB.Buildings.size());
}

// ---------------------------------------------------------------------------------------------------

int main(int argc, char** argv)
{
	const char* Filter = (argc > 1) ? argv[1] : nullptr;
	int32 Run = 0;
	int32 Failed = 0;

	for (const NPTest::FTestCase& Test : NPTest::GetRegistry())
	{
		if (Filter != nullptr && std::strstr(Test.Name, Filter) == nullptr)
		{
			continue;
		}
		const int32 FailuresBefore = NPTest::GFailedChecks;
		const int32 ChecksBefore = NPTest::GTotalChecks;
		Test.Function();
		const bool bPassed = (NPTest::GFailedChecks == FailuresBefore);
		++Run;
		if (!bPassed)
		{
			++Failed;
		}
		std::printf("[%s] %s (%d checks)\n", bPassed ? "PASS" : "FAIL", Test.Name, NPTest::GTotalChecks - ChecksBefore);
	}

	std::printf("\nHost simulation tests: %d run, %d failed, %d checks, %d failed checks\n",
		Run, Failed, NPTest::GTotalChecks, NPTest::GFailedChecks);
	return (Failed == 0 && Run > 0) ? 0 : 1;
}
