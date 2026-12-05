// Host-side tests: enemy AI rules (archetypes, perception, decisions, tokens, bosses).

#include "CoreMinimal.h" // host shim

#include <set>
#include <vector>

#include "Sim/NPAIDirector.h"
#include "Sim/NPRandom.h"

#include "test_framework.h"

namespace NPAITest
{
	FNPPerceptionInput MakePerception(const FVector& Observer, const FVector& Forward, const FVector& Target, bool bLineOfSight)
	{
		FNPPerceptionInput Input;
		Input.ObserverPosition = Observer;
		Input.ObserverForward = Forward;
		Input.TargetPosition = Target;
		Input.bLineOfSight = bLineOfSight;
		return Input;
	}

	FNPAIDecisionInput MakeDecision(ENPEnemyArchetype Archetype)
	{
		FNPAIDecisionInput Input;
		Input.Archetype = Archetype;
		Input.Awareness = ENPAwarenessLevel::Alert;
		Input.bHasLineOfSight = true;
		Input.HealthFraction = 1.0;
		Input.bAttackReady = true;
		return Input;
	}

	/** Runs UpdateAwareness for DurationSeconds at 30 Hz and returns the level reached. */
	ENPAwarenessLevel SimulateAwareness(FNPAwarenessState& State, const FNPPerceptionInput& Input, const FNPEnemyArchetypeDef& Def, const FNPWorldConditions& Conditions, double DurationSeconds)
	{
		ENPAwarenessLevel Level = State.Level;
		const int32 Steps = FMath::RoundToInt(DurationSeconds * 30.0);
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Level = FNPAIPerception::UpdateAwareness(State, Input, Def, Conditions, 1.0 / 30.0);
		}
		return Level;
	}

	const ENPBossId AllBosses[] = { ENPBossId::Kaya, ENPBossId::Kiska, ENPBossId::Akbaba, ENPBossId::Golge, ENPBossId::Mimar };
	const ENPEnemyArchetype BossArchetypes[] = {
		ENPEnemyArchetype::BossKaya, ENPEnemyArchetype::BossKiska, ENPEnemyArchetype::BossAkbaba, ENPEnemyArchetype::BossGolge, ENPEnemyArchetype::BossMimar };
}

NP_TEST(AI_ArchetypesAreValid)
{
	const std::vector<FNPEnemyArchetypeDef>& Archetypes = FNPAIDirector::GetArchetypes();
	CHECK(Archetypes.size() == 11);

	std::set<int32> Types;
	int32 BossCount = 0;
	for (const FNPEnemyArchetypeDef& Def : Archetypes)
	{
		CHECK(Types.insert(static_cast<int32>(Def.Type)).second);
		CHECK(Def.MaxHealth > 0.0);
		CHECK(Def.MaxStagger > 0.0);
		CHECK(Def.StaggerResistance >= 0.0 && Def.StaggerResistance <= 1.0);
		CHECK(Def.MoveSpeed > 0.0);
		CHECK(Def.AttackRange > 0.0);
		CHECK(Def.PreferredRange > 0.0 && Def.PreferredRange <= Def.AttackRange);
		CHECK(Def.SightRange > 0.0);
		CHECK(Def.SightHalfAngleDegrees > 0.0 && Def.SightHalfAngleDegrees <= 180.0);
		CHECK(Def.AttackDamage > 0.0);
		CHECK(Def.AttackInterval > 0.0);
		CHECK(Def.Aggression >= 0.0 && Def.Aggression <= 1.0);
		if (Def.bIsBoss)
		{
			++BossCount;
			CHECK(Def.MaxHealth >= 500.0);
		}
	}
	CHECK(BossCount == 5);
	CHECK(FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug) != nullptr);
	CHECK(FNPAIDirector::FindArchetype(static_cast<ENPEnemyArchetype>(200)) == nullptr);
}

NP_TEST(AI_BossArchetypeMapping)
{
	CHECK(FNPAIDirector::FindBossArchetype(ENPBossId::None) == nullptr);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FNPEnemyArchetypeDef* Def = FNPAIDirector::FindBossArchetype(NPAITest::AllBosses[Index]);
		CHECK(Def != nullptr);
		if (Def != nullptr)
		{
			CHECK(Def->Type == NPAITest::BossArchetypes[Index]);
			CHECK(Def->bIsBoss);
		}
		const FNPBossDef* Boss = FNPBossModel::Find(NPAITest::AllBosses[Index]);
		CHECK(Boss != nullptr);
		if (Boss != nullptr)
		{
			CHECK(Boss->Archetype == NPAITest::BossArchetypes[Index]);
			CHECK(!Boss->Name.empty());
		}
	}
	CHECK(FNPBossModel::Find(ENPBossId::None) == nullptr);
}

NP_TEST(AI_SightConeAndRange)
{
	const FNPEnemyArchetypeDef* Thug = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	CHECK(Thug != nullptr);
	const FNPWorldConditions Conditions;
	const FVector Origin = FVector::ZeroVector;
	const FVector Forward = FVector(1.0, 0.0, 0.0);

	CHECK(FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, Forward, FVector(1000.0, 0.0, 0.0), true), *Thug, Conditions));
	CHECK(!FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, Forward, FVector(1000.0, 0.0, 0.0), false), *Thug, Conditions));
	CHECK(!FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, Forward, FVector(-1000.0, 0.0, 0.0), true), *Thug, Conditions));

	// 45 degrees is inside the 60 degree half angle, 75 degrees is outside.
	const double Cos45 = FMath::Cos(FMath::DegreesToRadians(45.0));
	const double Cos75 = FMath::Cos(FMath::DegreesToRadians(75.0));
	CHECK(FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, Forward, FVector(1000.0 * Cos45, 1000.0 * FMath::Sin(FMath::DegreesToRadians(45.0)), 0.0), true), *Thug, Conditions));
	CHECK(!FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, Forward, FVector(1000.0 * Cos75, 1000.0 * FMath::Sin(FMath::DegreesToRadians(75.0)), 0.0), true), *Thug, Conditions));

	// Range.
	CHECK(!FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, Forward, FVector(4000.0, 0.0, 0.0), true), *Thug, Conditions));
	CHECK(FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, Forward, FVector(3400.0, 0.0, 0.0), true), *Thug, Conditions));

	// Anything within arm's reach is noticed regardless of facing.
	CHECK(FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, Forward, FVector(-200.0, 0.0, 0.0), true), *Thug, Conditions));

	// A degenerate forward vector does not make everything visible.
	CHECK(!FNPAIPerception::CanSee(NPAITest::MakePerception(Origin, FVector::ZeroVector, FVector(1000.0, 0.0, 0.0), true), *Thug, Conditions));
}

NP_TEST(AI_VisibilityConditionsReduceRange)
{
	const FNPEnemyArchetypeDef* Thug = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	const FNPPerceptionInput Input = NPAITest::MakePerception(FVector::ZeroVector, FVector(1.0, 0.0, 0.0), FVector(3000.0, 0.0, 0.0), true);

	FNPWorldConditions Clear;
	CHECK(FNPAIPerception::CanSee(Input, *Thug, Clear));

	FNPWorldConditions Foggy;
	Foggy.VisibilityScale = 0.5;
	CHECK(!FNPAIPerception::CanSee(Input, *Thug, Foggy));
}

NP_TEST(AI_Hearing)
{
	const FNPEnemyArchetypeDef* Gunner = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Gunner);
	const FNPEnemyArchetypeDef* Thug = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	const FNPEnemyArchetypeDef* Drone = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Drone);
	const FNPWorldConditions Conditions;
	const FVector Forward = FVector(1.0, 0.0, 0.0);

	FNPPerceptionInput Input = NPAITest::MakePerception(FVector::ZeroVector, Forward, FVector(1000.0, 0.0, 0.0), false);
	Input.NoiseRadius = 1500.0;
	CHECK(FNPAIPerception::CanHear(Input, *Gunner, Conditions));

	Input.NoiseRadius = 500.0;
	CHECK(!FNPAIPerception::CanHear(Input, *Gunner, Conditions));

	Input.NoiseRadius = 0.0;
	CHECK(!FNPAIPerception::CanHear(Input, *Gunner, Conditions));

	// Rain masks noise.
	Input.NoiseRadius = 1500.0;
	FNPWorldConditions Rainy;
	Rainy.HearingScale = 0.5;
	CHECK(!FNPAIPerception::CanHear(Input, *Gunner, Rainy));

	// A loud event is still limited by the listener's own hearing range.
	FNPPerceptionInput Loud = NPAITest::MakePerception(FVector::ZeroVector, Forward, FVector(2000.0, 0.0, 0.0), false);
	Loud.NoiseRadius = 3000.0;
	CHECK(!FNPAIPerception::CanHear(Loud, *Thug, Conditions));
	Loud.TargetPosition = FVector(1000.0, 0.0, 0.0);
	CHECK(FNPAIPerception::CanHear(Loud, *Thug, Conditions));

	// Drones do not listen.
	CHECK(!FNPAIPerception::CanHear(Loud, *Drone, Conditions));
}

NP_TEST(AI_AwarenessRisesToSuspiciousThenAlert)
{
	const FNPEnemyArchetypeDef* Thug = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	const FNPWorldConditions Conditions;
	const FVector Target(2000.0, 0.0, 0.0);
	const FNPPerceptionInput Input = NPAITest::MakePerception(FVector::ZeroVector, FVector(1.0, 0.0, 0.0), Target, true);

	FNPAwarenessState State;
	CHECK(State.Level == ENPAwarenessLevel::Unaware);

	// Detection rate at 2000 cm is 1.5 * (1 - 0.7 * 2000/3500) = 0.9 per second.
	CHECK(NPAITest::SimulateAwareness(State, Input, *Thug, Conditions, 0.3) == ENPAwarenessLevel::Unaware);
	CHECK_NEAR(State.Meter, 0.27, 0.02);
	CHECK(NPAITest::SimulateAwareness(State, Input, *Thug, Conditions, 0.3) == ENPAwarenessLevel::Suspicious);
	CHECK(NPAITest::SimulateAwareness(State, Input, *Thug, Conditions, 0.6) == ENPAwarenessLevel::Alert);
	CHECK_NEAR(State.Meter, 1.0, 1.0e-9);
	CHECK_NEAR(State.LastKnownTargetPosition.X, Target.X, 1.0e-9);
	CHECK_NEAR(State.TimeSinceLastSeen, 0.0, 1.0e-9);

	// Zero time does not change anything.
	CHECK(FNPAIPerception::UpdateAwareness(State, Input, *Thug, Conditions, 0.0) == ENPAwarenessLevel::Alert);
}

NP_TEST(AI_AlertIsLatchedUntilReset)
{
	const FNPEnemyArchetypeDef* Thug = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	const FNPWorldConditions Conditions;
	const FVector Forward = FVector(1.0, 0.0, 0.0);
	const FNPPerceptionInput Seen = NPAITest::MakePerception(FVector::ZeroVector, Forward, FVector(1000.0, 0.0, 0.0), true);
	const FNPPerceptionInput Hidden = NPAITest::MakePerception(FVector::ZeroVector, Forward, FVector(1000.0, 0.0, 0.0), false);

	FNPAwarenessState State;
	CHECK(NPAITest::SimulateAwareness(State, Seen, *Thug, Conditions, 3.0) == ENPAwarenessLevel::Alert);
	CHECK(NPAITest::SimulateAwareness(State, Hidden, *Thug, Conditions, 10.0) == ENPAwarenessLevel::Alert);
	CHECK_NEAR(State.Meter, 1.0, 1.0e-9);
	CHECK_NEAR(State.TimeSinceLastSeen, 10.0, 0.05);

	FNPAIPerception::ResetAwareness(State);
	CHECK(State.Level == ENPAwarenessLevel::Unaware);
	CHECK_NEAR(State.Meter, 0.0, 1.0e-9);
	CHECK_NEAR(State.TimeSinceLastSeen, 0.0, 1.0e-9);
}

NP_TEST(AI_AwarenessDecaysWhenUnseen)
{
	const FNPEnemyArchetypeDef* Thug = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	const FNPWorldConditions Conditions;
	const FNPPerceptionInput Hidden = NPAITest::MakePerception(FVector::ZeroVector, FVector(1.0, 0.0, 0.0), FVector(1000.0, 0.0, 0.0), false);

	FNPAwarenessState State;
	State.Meter = 0.6;
	State.Level = ENPAwarenessLevel::Suspicious;
	CHECK(NPAITest::SimulateAwareness(State, Hidden, *Thug, Conditions, 1.0) == ENPAwarenessLevel::Unaware);
	CHECK_NEAR(State.Meter, 0.35, 0.01);
	CHECK_NEAR(State.TimeSinceLastSeen, 1.0, 0.05);
}

NP_TEST(AI_StealthAndDarknessSlowDetection)
{
	const FNPEnemyArchetypeDef* Thug = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	const FNPWorldConditions Conditions;
	FNPPerceptionInput Input = NPAITest::MakePerception(FVector::ZeroVector, FVector(1.0, 0.0, 0.0), FVector(2000.0, 0.0, 0.0), true);

	FNPAwarenessState Plain;
	CHECK(NPAITest::SimulateAwareness(Plain, Input, *Thug, Conditions, 0.6) == ENPAwarenessLevel::Suspicious);

	Input.bTargetStealthed = true;
	FNPAwarenessState Stealthed;
	CHECK(NPAITest::SimulateAwareness(Stealthed, Input, *Thug, Conditions, 0.6) == ENPAwarenessLevel::Unaware);
	CHECK_NEAR(Stealthed.Meter, 0.5 * Plain.Meter, 0.02);

	Input.bTargetStealthed = false;
	FNPWorldConditions Night;
	Night.VisibilityScale = 0.6;
	Night.bNight = true;
	FNPAwarenessState Dark;
	CHECK(NPAITest::SimulateAwareness(Dark, Input, *Thug, Night, 0.6) == ENPAwarenessLevel::Unaware);
	CHECK_NEAR(Dark.Meter, 0.6 * Plain.Meter, 0.02);
}

NP_TEST(AI_NoiseRaisesSuspicionButNeverAlerts)
{
	const FNPEnemyArchetypeDef* Thug = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	const FNPWorldConditions Conditions;
	FNPPerceptionInput Input = NPAITest::MakePerception(FVector::ZeroVector, FVector(1.0, 0.0, 0.0), FVector(1000.0, 0.0, 0.0), false);
	Input.NoiseRadius = 2000.0;

	FNPAwarenessState State;
	CHECK(NPAITest::SimulateAwareness(State, Input, *Thug, Conditions, 10.0) == ENPAwarenessLevel::Suspicious);
	CHECK_NEAR(State.Meter, 0.95, 1.0e-9);
	CHECK_NEAR(State.LastKnownTargetPosition.X, 1000.0, 1.0e-9);
}

NP_TEST(AI_UnawareAgentsPatrolOrIdle)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(11);
	FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::Thug);
	Input.Awareness = ENPAwarenessLevel::Unaware;

	int32 Patrols = 0;
	int32 Idles = 0;
	for (int32 Sample = 0; Sample < 200; ++Sample)
	{
		const ENPAIAction Action = FNPAIDirector::ChooseAction(Input, Tuning, Random);
		if (Action == ENPAIAction::Patrol)
		{
			++Patrols;
		}
		else if (Action == ENPAIAction::Idle)
		{
			++Idles;
		}
	}
	CHECK(Patrols > 0);
	CHECK(Idles > 0);
	CHECK(Patrols + Idles == 200);
}

NP_TEST(AI_SuspiciousAgentsInvestigate)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(3);
	FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::Thug);
	Input.Awareness = ENPAwarenessLevel::Suspicious;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Investigate);
}

NP_TEST(AI_MeleeChasesThenAttacks)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(5);
	FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::Thug);

	// Too far: close in.
	Input.DistanceToTarget = 1000.0;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Chase);

	// In range with a token: attack.
	Input.DistanceToTarget = 100.0;
	Input.bHasMeleeToken = true;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::MeleeAttack);

	// In range, attack on cooldown: circle.
	Input.bAttackReady = false;
	for (int32 Sample = 0; Sample < 50; ++Sample)
	{
		const ENPAIAction Action = FNPAIDirector::ChooseAction(Input, Tuning, Random);
		CHECK(Action == ENPAIAction::Flank || Action == ENPAIAction::Chase);
	}
}

NP_TEST(AI_MeleeWaitsForATurn)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(6);
	FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::Thug);
	Input.DistanceToTarget = 100.0;
	Input.bHasMeleeToken = false;
	Input.ActiveMeleeAttackers = 2;

	for (int32 Sample = 0; Sample < 100; ++Sample)
	{
		const ENPAIAction Action = FNPAIDirector::ChooseAction(Input, Tuning, Random);
		CHECK(Action != ENPAIAction::MeleeAttack);
	}

	// An airborne hero cannot be reached by ground melee while somebody else is already engaging.
	Input.DistanceToTarget = 1000.0;
	Input.bTargetAirborne = true;
	Input.ActiveMeleeAttackers = 1;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Flank);
}

NP_TEST(AI_RangedKeepsDistanceAndShoots)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(7);
	FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::Gunner);

	Input.DistanceToTarget = 2000.0;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::RangedAttack);

	// Too far: move closer.
	Input.DistanceToTarget = 5000.0;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Chase);

	// No line of sight: move closer.
	Input.DistanceToTarget = 2000.0;
	Input.bHasLineOfSight = false;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Chase);

	// Waiting for the weapon: hold the preferred distance.
	Input.bHasLineOfSight = true;
	Input.bAttackReady = false;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Flank);

	// Point blank: back off.
	Input.bAttackReady = true;
	Input.DistanceToTarget = 500.0;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Retreat);
}

NP_TEST(AI_LostTargetIsInvestigated)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(8);
	FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::Thug);
	Input.DistanceToTarget = 1000.0;
	Input.bHasLineOfSight = false;
	Input.TimeSinceLastSeen = 5.0;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Chase);

	Input.TimeSinceLastSeen = Tuning.LoseTargetSeconds + 1.0;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Investigate);
}

NP_TEST(AI_DefeatedAndStunnedAgentsDoNotAct)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(9);
	FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::Thug);
	Input.bStunned = true;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Stunned);
	Input.bDefeated = true;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Defeated);

	// An unknown archetype is handled safely.
	Input = NPAITest::MakeDecision(static_cast<ENPEnemyArchetype>(200));
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Idle);
}

NP_TEST(AI_RetreatDependsOnArchetype)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(10);

	FNPAIDecisionInput Thug = NPAITest::MakeDecision(ENPEnemyArchetype::Thug);
	Thug.HealthFraction = 0.1;
	Thug.DistanceToTarget = 100.0;
	int32 ThugRetreats = 0;
	for (int32 Sample = 0; Sample < 200; ++Sample)
	{
		if (FNPAIDirector::ChooseAction(Thug, Tuning, Random) == ENPAIAction::Retreat)
		{
			++ThugRetreats;
		}
	}
	CHECK(ThugRetreats > 0);
	CHECK(ThugRetreats < 200);

	// A healthy thug never retreats.
	Thug.HealthFraction = 1.0;
	for (int32 Sample = 0; Sample < 100; ++Sample)
	{
		CHECK(FNPAIDirector::ChooseAction(Thug, Tuning, Random) != ENPAIAction::Retreat);
	}

	// Bosses never retreat.
	FNPAIDecisionInput Boss = NPAITest::MakeDecision(ENPEnemyArchetype::BossKaya);
	Boss.HealthFraction = 0.05;
	Boss.DistanceToTarget = 1000.0;
	for (int32 Sample = 0; Sample < 100; ++Sample)
	{
		CHECK(FNPAIDirector::ChooseAction(Boss, Tuning, Random) != ENPAIAction::Retreat);
	}
}

NP_TEST(AI_BossUsesSpecialAttacks)
{
	const FNPAIDecisionTuning Tuning;
	FNPRandom Random(12);
	FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::BossKaya);
	Input.DistanceToTarget = 1000.0;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::Chase);
	Input.ReadyBossAttackId = 3;
	CHECK(FNPAIDirector::ChooseAction(Input, Tuning, Random) == ENPAIAction::BossSpecial);
}

NP_TEST(AI_DecisionsAreDeterministic)
{
	const FNPAIDecisionTuning Tuning;
	auto Run = [](uint64 Seed, const FNPAIDecisionTuning& InTuning) -> std::vector<int32>
	{
		FNPRandom Random(Seed);
		FNPAIDecisionInput Input = NPAITest::MakeDecision(ENPEnemyArchetype::Thug);
		Input.DistanceToTarget = 100.0;
		Input.bAttackReady = false;
		std::vector<int32> Actions;
		for (int32 Sample = 0; Sample < 100; ++Sample)
		{
			Actions.push_back(static_cast<int32>(FNPAIDirector::ChooseAction(Input, InTuning, Random)));
		}
		return Actions;
	};
	CHECK(Run(77, Tuning) == Run(77, Tuning));
	CHECK(Run(77, Tuning) != Run(78, Tuning));
}

NP_TEST(AI_TokenPoolLimitsAttackers)
{
	FNPAttackTokenPool Pool(2, 2);
	CHECK(Pool.GetMaxCount(false) == 2);
	CHECK(Pool.GetMaxCount(true) == 2);

	CHECK(Pool.TryAcquire(1, false, 0.0));
	CHECK(Pool.TryAcquire(2, false, 0.0));
	CHECK(!Pool.TryAcquire(3, false, 0.0));
	CHECK(Pool.GetActiveCount(false) == 2);

	// Ranged tokens are counted separately.
	CHECK(Pool.TryAcquire(3, true, 0.0));
	CHECK(Pool.TryAcquire(4, true, 0.0));
	CHECK(!Pool.TryAcquire(5, true, 0.0));
	CHECK(Pool.GetActiveCount(true) == 2);

	CHECK(Pool.HasToken(1));
	CHECK(!Pool.HasToken(5));
	CHECK(Pool.IsRangedToken(3));
	CHECK(!Pool.IsRangedToken(1));

	// An agent that already holds a token keeps it.
	CHECK(Pool.TryAcquire(1, false, 1.0));
	CHECK(Pool.GetActiveCount(false) == 2);
	CHECK_NEAR(Pool.GetHeldSeconds(1, 3.5), 3.5, 1.0e-9);
	CHECK_NEAR(Pool.GetHeldSeconds(99, 3.5), 0.0, 1.0e-9);

	Pool.Release(1);
	CHECK(!Pool.HasToken(1));
	CHECK(Pool.GetActiveCount(false) == 1);
	CHECK(Pool.TryAcquire(5, false, 4.0));

	Pool.Reset();
	CHECK(Pool.GetActiveCount(false) == 0);
	CHECK(Pool.GetActiveCount(true) == 0);

	// A pool with no tokens never grants one.
	FNPAttackTokenPool Empty(0, 0);
	CHECK(!Empty.TryAcquire(1, false, 0.0));
}

NP_TEST(AI_TokenPoolExpiresStaleTokens)
{
	FNPAttackTokenPool Pool(2, 2);
	CHECK(Pool.TryAcquire(1, false, 0.0));
	CHECK(Pool.TryAcquire(2, false, 1.0));
	CHECK(Pool.ExpireStale(3.0, 5.0) == 0);
	CHECK(Pool.ExpireStale(5.5, 5.0) == 1);
	CHECK(!Pool.HasToken(1));
	CHECK(Pool.HasToken(2));
	CHECK(Pool.ExpireStale(7.0, 5.0) == 1);
	CHECK(Pool.GetActiveCount(false) == 0);
}

NP_TEST(AI_BossModelsAreValid)
{
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FNPBossDef* Boss = FNPBossModel::Find(NPAITest::AllBosses[Index]);
		CHECK(Boss != nullptr);
		if (Boss == nullptr)
		{
			continue;
		}
		CHECK(!Boss->Phases.empty());
		CHECK(!Boss->Attacks.empty());

		std::set<int32> AttackIds;
		for (const FNPBossAttackDef& Attack : Boss->Attacks)
		{
			CHECK(AttackIds.insert(Attack.Id).second);
			CHECK(Attack.Damage > 0.0);
			CHECK(Attack.Range > 0.0);
			CHECK(Attack.CooldownSeconds > 0.0);
			CHECK(Attack.MinPhase >= 1);
		}

		double PreviousThreshold = 2.0;
		size_t PreviousCount = 0;
		std::set<int32> PreviousAttacks;
		for (size_t PhaseIndex = 0; PhaseIndex < Boss->Phases.size(); ++PhaseIndex)
		{
			const FNPBossPhaseDef& Phase = Boss->Phases[PhaseIndex];
			CHECK(Phase.PhaseIndex == static_cast<int32>(PhaseIndex) + 1);
			CHECK(Phase.HealthThreshold < PreviousThreshold);
			CHECK(Phase.SpeedScale >= 1.0);
			CHECK(Phase.CooldownScale <= 1.0);
			PreviousThreshold = Phase.HealthThreshold;
			CHECK(!Phase.AttackIds.empty());

			for (int32 AttackId : Phase.AttackIds)
			{
				const FNPBossAttackDef* Attack = FNPBossModel::FindAttack(*Boss, AttackId);
				CHECK(Attack != nullptr);
				if (Attack != nullptr)
				{
					CHECK(Attack->MinPhase <= Phase.PhaseIndex);
				}
			}

			// Later phases never lose an attack.
			const std::vector<int32> Available = FNPBossModel::GetAvailableAttacks(*Boss, Phase.PhaseIndex);
			CHECK(Available.size() >= PreviousCount);
			for (int32 AttackId : PreviousAttacks)
			{
				bool bStillAvailable = false;
				for (int32 Id : Available)
				{
					if (Id == AttackId)
					{
						bStillAvailable = true;
					}
				}
				CHECK(bStillAvailable);
			}
			PreviousCount = Available.size();
			PreviousAttacks.insert(Available.begin(), Available.end());
		}

		// The last phase can use every attack of the boss.
		const std::vector<int32> FinalAttacks = FNPBossModel::GetAvailableAttacks(*Boss, static_cast<int32>(Boss->Phases.size()));
		CHECK(FinalAttacks.size() == Boss->Attacks.size());
		CHECK(FNPBossModel::GetAvailableAttacks(*Boss, 99).empty());
		CHECK(FNPBossModel::FindAttack(*Boss, 9999) == nullptr);
	}
}

NP_TEST(AI_BossPhaseIndex)
{
	const FNPBossDef* Kaya = FNPBossModel::Find(ENPBossId::Kaya);
	const FNPBossDef* Mimar = FNPBossModel::Find(ENPBossId::Mimar);
	CHECK(Kaya != nullptr && Mimar != nullptr);

	CHECK(FNPBossModel::GetPhaseIndex(*Kaya, 1.0) == 1);
	CHECK(FNPBossModel::GetPhaseIndex(*Kaya, 0.7) == 1);
	CHECK(FNPBossModel::GetPhaseIndex(*Kaya, 0.66) == 2);
	CHECK(FNPBossModel::GetPhaseIndex(*Kaya, 0.4) == 2);
	CHECK(FNPBossModel::GetPhaseIndex(*Kaya, 0.33) == 3);
	CHECK(FNPBossModel::GetPhaseIndex(*Kaya, 0.0) == 3);
	// Out-of-range health is clamped.
	CHECK(FNPBossModel::GetPhaseIndex(*Kaya, 5.0) == 1);
	CHECK(FNPBossModel::GetPhaseIndex(*Kaya, -5.0) == 3);

	CHECK(Mimar->Phases.size() == 4);
	CHECK(FNPBossModel::GetPhaseIndex(*Mimar, 1.0) == 1);
	CHECK(FNPBossModel::GetPhaseIndex(*Mimar, 0.75) == 2);
	CHECK(FNPBossModel::GetPhaseIndex(*Mimar, 0.5) == 3);
	CHECK(FNPBossModel::GetPhaseIndex(*Mimar, 0.25) == 4);
	CHECK(FNPBossModel::GetPhaseIndex(*Mimar, 0.0) == 4);
}
