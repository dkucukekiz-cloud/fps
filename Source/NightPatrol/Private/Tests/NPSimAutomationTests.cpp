// Unreal automation tests for the simulation module.
//
// These run inside the engine (editor or commandlet) and verify that the swing physics, the anchor
// selection and the city generator behave the same way under the engine's types as they do in the
// host tests (Tests/HostSim). Run them with Scripts/RunTests.bat or the Session Frontend.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Sim/NPCityLayout.h"
#include "Sim/NPSwingAnchor.h"
#include "Sim/NPSwingSolver.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace NPSimTestPrivate
{
	FNPSwingTuning MakeNoDragTuning()
	{
		FNPSwingTuning Tuning;
		Tuning.LinearDrag = 0.0;
		Tuning.QuadraticDrag = 0.0;
		return Tuning;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNPSwingFreeFallTest, "NightPatrol.Sim.Swing.FreeFall",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNPSwingFreeFallTest::RunTest(const FString& Parameters)
{
	const FNPSwingTuning Tuning = NPSimTestPrivate::MakeNoDragTuning();
	FNPSwingState State;
	State.Position = FVector(0.0, 0.0, 10000.0);
	for (int32 Step = 0; Step < 60; ++Step)
	{
		FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 60.0);
	}
	TestNearlyEqual(TEXT("Free fall velocity after 1 s"), static_cast<float>(State.Velocity.Z), -980.0f, 0.01f);
	TestNearlyEqual(TEXT("Free fall distance after 1 s"), static_cast<float>(10000.0 - State.Position.Z), 490.0f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNPSwingPendulumTest, "NightPatrol.Sim.Swing.PendulumEnergy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNPSwingPendulumTest::RunTest(const FString& Parameters)
{
	const FNPSwingTuning Tuning = NPSimTestPrivate::MakeNoDragTuning();
	const double RopeLength = 2000.0;
	const double Angle = FMath::DegreesToRadians(45.0);

	FNPSwingState State;
	State.Anchor = FVector(0.0, 0.0, 10000.0);
	State.Position = State.Anchor + FVector(RopeLength * FMath::Sin(Angle), 0.0, -RopeLength * FMath::Cos(Angle));
	State.Velocity = FVector::ZeroVector;
	TestTrue(TEXT("Attach succeeds"), FNPSwingSolver::Attach(State, State.Anchor, Tuning));

	const double InitialEnergy = FNPSwingSolver::ComputeMechanicalEnergyPerMass(State, Tuning);
	double MaxSpeed = 0.0;
	double MaxDistance = 0.0;
	for (int32 Step = 0; Step < 360; ++Step)
	{
		FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 120.0);
		MaxSpeed = FMath::Max(MaxSpeed, State.Velocity.Size());
		MaxDistance = FMath::Max(MaxDistance, (State.Position - State.Anchor).Size());
		TestTrue(TEXT("Tension is never negative"), State.Tension >= 0.0);
	}

	const double ExpectedSpeed = FMath::Sqrt(2.0 * 980.0 * RopeLength * (1.0 - FMath::Cos(Angle)));
	TestNearlyEqual(TEXT("Peak speed at the bottom of the arc"), static_cast<float>(MaxSpeed), static_cast<float>(ExpectedSpeed), static_cast<float>(ExpectedSpeed * 0.005));
	TestTrue(TEXT("Rope never stretches"), MaxDistance <= RopeLength + 1.0e-6);
	TestNearlyEqual(TEXT("Mechanical energy is conserved"), static_cast<float>(FNPSwingSolver::ComputeMechanicalEnergyPerMass(State, Tuning)), static_cast<float>(InitialEnergy), static_cast<float>(FMath::Abs(InitialEnergy) * 1.0e-3));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNPSwingReleaseTest, "NightPatrol.Sim.Swing.ReleaseMomentum",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNPSwingReleaseTest::RunTest(const FString& Parameters)
{
	const FNPSwingTuning Tuning = NPSimTestPrivate::MakeNoDragTuning();
	FNPSwingState State;
	State.Anchor = FVector(0.0, 0.0, 10000.0);
	State.Position = FVector(1400.0, 0.0, 8600.0);
	State.Velocity = FVector::ZeroVector;
	TestTrue(TEXT("Attach succeeds"), FNPSwingSolver::Attach(State, State.Anchor, Tuning));

	for (int32 Step = 0; Step < 120; ++Step)
	{
		FNPSwingSolver::Step(State, Tuning, FVector::ZeroVector, 0.0, 1.0 / 120.0);
	}
	const FVector VelocityBefore = State.Velocity;
	FNPSwingSolver::Release(State, Tuning, false);

	TestFalse(TEXT("No longer attached after release"), State.bAttached);
	TestNearlyEqual(TEXT("Velocity is preserved by the release"), static_cast<float>((State.Velocity - VelocityBefore).Size()), 0.0f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNPAnchorSelectionTest, "NightPatrol.Sim.Anchor.Selection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNPAnchorSelectionTest::RunTest(const FString& Parameters)
{
	FNPSwingTuning Tuning;
	FNPSwingAnchorQuery Query;
	Query.Position = FVector(0.0, 0.0, 1000.0);
	Query.Velocity = FVector(2000.0, 0.0, 0.0);
	Query.LastSideSign = 1.0;

	std::vector<FNPSwingAnchorCandidate> Candidates(3);
	Candidates[0].Point = FVector(-2000.0, 0.0, 1500.0);  // behind
	Candidates[0].Normal = FVector(1.0, 0.0, 0.0);
	Candidates[1].Point = FVector(1800.0, -1200.0, 2800.0); // ahead-left
	Candidates[1].Normal = FVector(-0.7, 0.7, 0.0);
	Candidates[2].Point = FVector(1800.0, 1200.0, 2800.0);  // ahead-right
	Candidates[2].Normal = FVector(-0.7, -0.7, 0.0);

	const FNPSwingAnchorResult Result = FNPSwingAnchorSelector::SelectBest(Candidates, Query, Tuning);
	TestEqual(TEXT("The anchor on the opposite side of the last swing is chosen"), Result.Index, 1);
	TestNearlyEqual(TEXT("Side sign is left"), static_cast<float>(Result.SideSign), -1.0f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNPCityLayoutTest, "NightPatrol.Sim.City.Layout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNPCityLayoutTest::RunTest(const FString& Parameters)
{
	FNPCityConfig Config;
	FNPCityLayout Layout;
	FNPCityGenerator::Generate(Config, Layout);

	TestTrue(TEXT("At least 1500 buildings"), Layout.Buildings.size() >= 1500);
	TestTrue(TEXT("World is 3.6 km wide"), FMath::IsNearlyEqual(Layout.WorldMaxX - Layout.WorldMinX, 360000.0, 1.0));

	int32 Overlaps = 0;
	for (size_t IndexA = 0; IndexA < Layout.Buildings.size(); ++IndexA)
	{
		for (size_t IndexB = IndexA + 1; IndexB < Layout.Buildings.size(); ++IndexB)
		{
			if (Layout.Buildings[IndexA].Footprint.Intersects(Layout.Buildings[IndexB].Footprint, 1.0))
			{
				++Overlaps;
			}
		}
	}
	TestEqual(TEXT("No two buildings overlap"), Overlaps, 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
