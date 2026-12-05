// Host-side tests: combat rules (attacks, combos, dodge, Spider-Sense, focus, enemy vitals).

#include "CoreMinimal.h" // host shim

#include <set>
#include <vector>

#include "Sim/NPCombatModel.h"
#include "Sim/NPProgression.h"

#include "test_framework.h"

namespace NPCombatTest
{
	/** Advances the state until the current attack is in its active window. */
	void TickUntilActive(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats)
	{
		for (int32 Step = 0; Step < 200 && !FNPHeroCombat::IsAttackActive(State) && State.Phase != ENPAttackPhase::None; ++Step)
		{
			FNPHeroCombat::Tick(State, Tuning, Stats, 0.005);
		}
	}

	/** Advances the state until the current attack has finished. */
	void TickUntilIdle(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats)
	{
		for (int32 Step = 0; Step < 400 && State.Phase != ENPAttackPhase::None; ++Step)
		{
			FNPHeroCombat::Tick(State, Tuning, Stats, 0.005);
		}
	}

	FNPEnemyVitals MakeEnemy(double MaxHealth, double MaxStagger, double StaggerResistance = 0.0)
	{
		FNPEnemyVitals Vitals;
		FNPHeroCombat::InitEnemyVitals(Vitals, MaxHealth, MaxStagger, StaggerResistance);
		return Vitals;
	}
}

NP_TEST(Combat_AttackCatalogIsValid)
{
	const std::vector<FNPAttackDef>& Attacks = FNPHeroCombat::GetAttackCatalog();
	CHECK(Attacks.size() == 15);

	std::set<int32> Ids;
	for (const FNPAttackDef& Attack : Attacks)
	{
		CHECK(Ids.insert(Attack.Id).second);
		CHECK(Attack.Damage > 0.0);
		CHECK(Attack.Range > 0.0);
		CHECK(Attack.ArcDegrees > 0.0 && Attack.ArcDegrees <= 360.0);
		CHECK(Attack.StartupSeconds >= 0.0 && Attack.ActiveSeconds > 0.0 && Attack.RecoverySeconds >= 0.0);
		if (Attack.NextComboAttackId != 0)
		{
			CHECK(FNPHeroCombat::FindAttack(Attack.NextComboAttackId) != nullptr);
		}
	}
	CHECK(FNPHeroCombat::FindAttack(999) == nullptr);

	// Chains end after a bounded number of steps.
	auto ChainLength = [](int32 FirstId) -> int32
	{
		int32 Length = 0;
		int32 Current = FirstId;
		while (Current != 0 && Length < 16)
		{
			const FNPAttackDef* Attack = FNPHeroCombat::FindAttack(Current);
			if (Attack == nullptr)
			{
				return -1;
			}
			++Length;
			Current = Attack->NextComboAttackId;
		}
		return Length;
	};
	CHECK(ChainLength(1) == 4);  // light x4
	CHECK(ChainLength(5) == 2);  // heavy x2
	CHECK(ChainLength(8) == 3);  // web shot x3
	CHECK(ChainLength(13) == 1); // finisher

	const FNPAttackDef* Finisher = FNPHeroCombat::FindAttack(13);
	CHECK(Finisher != nullptr);
	if (Finisher != nullptr)
	{
		CHECK(Finisher->bIsFinisher);
		CHECK_NEAR(Finisher->FocusCost, 100.0, 1.0e-9);
	}
}

NP_TEST(Combat_AttackPhasesAdvanceInOrder)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	const FNPAttackDef* Attack = FNPHeroCombat::FindAttack(1);
	CHECK(Attack != nullptr);

	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));
	CHECK(State.Phase == ENPAttackPhase::Startup);
	CHECK(!FNPHeroCombat::IsAttackActive(State));
	CHECK_NEAR(FNPHeroCombat::GetTimeUntilActive(State, *Attack), Attack->StartupSeconds, 1.0e-9);

	FNPHeroCombat::Tick(State, Tuning, Stats, 0.05);
	CHECK(State.Phase == ENPAttackPhase::Startup);
	CHECK_NEAR(FNPHeroCombat::GetTimeUntilActive(State, *Attack), Attack->StartupSeconds - 0.05, 1.0e-9);

	FNPHeroCombat::Tick(State, Tuning, Stats, 0.06);
	CHECK(State.Phase == ENPAttackPhase::Active);
	CHECK(FNPHeroCombat::IsAttackActive(State));

	FNPHeroCombat::Tick(State, Tuning, Stats, 0.08);
	CHECK(State.Phase == ENPAttackPhase::Recovery);
	CHECK(!FNPHeroCombat::IsAttackActive(State));

	FNPHeroCombat::Tick(State, Tuning, Stats, 0.18);
	CHECK(State.Phase == ENPAttackPhase::None);
	CHECK(State.CurrentAttackId == 0);
}

NP_TEST(Combat_ChainingIsOnlyAllowedFromRecovery)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;

	CHECK(!FNPHeroCombat::StartAttack(State, Tuning, Stats, 999));
	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));

	// Startup: no cancel into the next attack.
	CHECK(!FNPHeroCombat::StartAttack(State, Tuning, Stats, 2));
	NPCombatTest::TickUntilActive(State, Tuning, Stats);
	CHECK(FNPHeroCombat::IsAttackActive(State));
	CHECK(!FNPHeroCombat::StartAttack(State, Tuning, Stats, 2));

	// Recovery: the combo continues.
	while (State.Phase != ENPAttackPhase::Recovery)
	{
		FNPHeroCombat::Tick(State, Tuning, Stats, 0.005);
	}
	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 2));
	CHECK(State.CurrentAttackId == 2);
	CHECK(State.Phase == ENPAttackPhase::Startup);
}

NP_TEST(Combat_AirAttackRequiresAirborne)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	CHECK(!FNPHeroCombat::StartAttack(State, Tuning, Stats, 7));
	State.bAirborne = true;
	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 7));
}

NP_TEST(Combat_ComboTimesOut)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	FNPEnemyVitals Enemy = NPCombatTest::MakeEnemy(1000.0, 1000.0);

	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));
	NPCombatTest::TickUntilActive(State, Tuning, Stats);
	FNPHitResult Result;
	CHECK(FNPHeroCombat::ApplyAttack(State, Tuning, Stats, Enemy, Result));
	CHECK(State.ComboCount == 1);
	CHECK_NEAR(State.ComboTimer, Tuning.ComboTimeoutSeconds, 1.0e-9);

	FNPHeroCombat::Tick(State, Tuning, Stats, Tuning.ComboTimeoutSeconds - 0.1);
	CHECK(State.ComboCount == 1);
	FNPHeroCombat::Tick(State, Tuning, Stats, 0.2);
	CHECK(State.ComboCount == 0);
	CHECK_NEAR(State.ComboTimer, 0.0, 1.0e-9);
}

NP_TEST(Combat_ComboDamageMultiplierGrowsAndCaps)
{
	FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;

	State.ComboCount = 0;
	CHECK_NEAR(FNPHeroCombat::GetComboDamageMultiplier(State, Tuning), 1.0, 1.0e-9);
	State.ComboCount = 10;
	CHECK_NEAR(FNPHeroCombat::GetComboDamageMultiplier(State, Tuning), 1.2, 1.0e-9);
	State.ComboCount = 25;
	CHECK_NEAR(FNPHeroCombat::GetComboDamageMultiplier(State, Tuning), 1.5, 1.0e-9);
	State.ComboCount = 30;
	CHECK_NEAR(FNPHeroCombat::GetComboDamageMultiplier(State, Tuning), 1.5, 1.0e-9);

	Tuning.ComboDamageBonusPerHit = 0.1;
	Tuning.MaxComboDamageBonus = 1.0;
	State.ComboCount = 5;
	CHECK_NEAR(FNPHeroCombat::GetComboDamageMultiplier(State, Tuning), 1.5, 1.0e-9);
	State.ComboCount = 100;
	CHECK_NEAR(FNPHeroCombat::GetComboDamageMultiplier(State, Tuning), 2.0, 1.0e-9);
}

NP_TEST(Combat_ApplyAttackDamagesEnemyAndBuildsCombo)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	FNPEnemyVitals Enemy = NPCombatTest::MakeEnemy(100.0, 1000.0);
	FNPHitResult Result;

	// Not active yet: nothing lands.
	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));
	CHECK(!FNPHeroCombat::ApplyAttack(State, Tuning, Stats, Enemy, Result));
	CHECK_NEAR(Enemy.Health, 100.0, 1.0e-9);

	NPCombatTest::TickUntilActive(State, Tuning, Stats);
	CHECK(FNPHeroCombat::ApplyAttack(State, Tuning, Stats, Enemy, Result));
	CHECK_NEAR(Result.DamageDealt, 12.0, 1.0e-9);
	CHECK_NEAR(Enemy.Health, 88.0, 1.0e-9);
	CHECK_NEAR(Result.StaggerDealt, 10.0, 1.0e-9);
	CHECK(!Result.bTargetDefeated);
	CHECK(!Result.bTargetStunned);
	CHECK(State.ComboCount == 1);
	CHECK_NEAR(State.Focus, 4.0, 1.0e-9);
}

NP_TEST(Combat_EnemyIsDefeatedWhenHealthIsDepleted)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	FNPEnemyVitals Enemy = NPCombatTest::MakeEnemy(10.0, 1000.0);
	FNPHitResult Result;

	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));
	NPCombatTest::TickUntilActive(State, Tuning, Stats);
	CHECK(FNPHeroCombat::ApplyAttack(State, Tuning, Stats, Enemy, Result));
	CHECK(Result.bTargetDefeated);
	CHECK(Enemy.bDefeated);
	CHECK_NEAR(Enemy.Health, 0.0, 1.0e-9);
	CHECK_NEAR(Result.DamageDealt, 10.0, 1.0e-9); // never more than the remaining health
	// A defeated enemy cannot be hit again.
	CHECK(!FNPHeroCombat::ApplyAttack(State, Tuning, Stats, Enemy, Result));
}

NP_TEST(Combat_StaggerLeadsToStunAndBonusDamage)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	FNPEnemyVitals Enemy = NPCombatTest::MakeEnemy(1000.0, 30.0);
	FNPHitResult Result;
	const FNPAttackDef* Attack = FNPHeroCombat::FindAttack(1);

	// Three light hits fill a stagger meter of 30.
	int32 Hits = 0;
	while (!FNPHeroCombat::IsStunned(Enemy) && Hits < 10)
	{
		CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));
		NPCombatTest::TickUntilActive(State, Tuning, Stats);
		CHECK(FNPHeroCombat::ApplyAttack(State, Tuning, Stats, Enemy, Result));
		NPCombatTest::TickUntilIdle(State, Tuning, Stats);
		++Hits;
	}
	CHECK(Hits == 3);
	CHECK(FNPHeroCombat::IsStunned(Enemy));
	CHECK_NEAR(Enemy.StunTimer, Tuning.StunSeconds, 1.0e-9);

	// A stunned enemy takes the bonus multiplier.
	const double Expected = Attack->Damage * FNPHeroCombat::GetComboDamageMultiplier(State, Tuning) * Tuning.StunnedDamageMultiplier;
	CHECK_NEAR(FNPHeroCombat::ComputeDamage(State, Tuning, Stats, *Attack, Enemy), Expected, 1.0e-9);

	// The stun wears off.
	FNPHeroCombat::TickEnemyVitals(Enemy, Tuning.StunSeconds + 0.1);
	CHECK(!FNPHeroCombat::IsStunned(Enemy));
}

NP_TEST(Combat_StaggerResistanceAndBleedOff)
{
	const FNPCombatTuning Tuning;
	FNPHitResult Result;

	FNPEnemyVitals Resistant = NPCombatTest::MakeEnemy(1000.0, 100.0, 0.5);
	FNPHeroCombat::ApplyDamageToEnemy(Resistant, 10.0, 10.0, Tuning, Result);
	CHECK_NEAR(Result.StaggerDealt, 5.0, 1.0e-9);
	CHECK_NEAR(Resistant.Stagger, 5.0, 1.0e-9);

	FNPEnemyVitals Normal = NPCombatTest::MakeEnemy(1000.0, 100.0, 0.0);
	FNPHeroCombat::ApplyDamageToEnemy(Normal, 10.0, 20.0, Tuning, Result);
	CHECK_NEAR(Normal.Stagger, 20.0, 1.0e-9);
	FNPHeroCombat::TickEnemyVitals(Normal, 1.0);
	CHECK_NEAR(Normal.Stagger, 20.0 - 0.08 * 100.0, 1.0e-9);

	// Zero or negative damage does nothing.
	FNPHeroCombat::ApplyDamageToEnemy(Normal, 0.0, 10.0, Tuning, Result);
	CHECK_NEAR(Normal.Health, 990.0, 1.0e-9);
	FNPHeroCombat::TickEnemyVitals(Normal, 0.0);
}

NP_TEST(Combat_SpiderSensePicksTheMostUrgentThreat)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;

	FNPSpiderSenseResult None = FNPHeroCombat::EvaluateThreats(State, Tuning, Stats, {});
	CHECK(!None.bHasThreat);
	CHECK_NEAR(None.Intensity, 0.0, 1.0e-9);

	std::vector<FNPIncomingAttack> Threats(3);
	Threats[0].Damage = 10.0; Threats[0].TimeToImpact = 1.0; Threats[0].SourceId = 1;
	Threats[1].Damage = 20.0; Threats[1].TimeToImpact = 0.2; Threats[1].SourceId = 2; Threats[1].bRanged = true;
	Threats[2].Damage = 30.0; Threats[2].TimeToImpact = -0.5; Threats[2].SourceId = 3; // already missed

	const FNPSpiderSenseResult Result = FNPHeroCombat::EvaluateThreats(State, Tuning, Stats, Threats);
	CHECK(Result.bHasThreat);
	CHECK(Result.SourceId == 2);
	CHECK(Result.bRanged);
	CHECK_NEAR(Result.TimeToImpact, 0.2, 1.0e-9);
	CHECK_NEAR(Result.Intensity, 1.0 - 0.2 / Tuning.ThreatNoticeSeconds, 1.0e-9);
	CHECK(Result.bPerfectDodgeNow);

	// Far away: noticed weakly, no perfect window.
	std::vector<FNPIncomingAttack> Far(1);
	Far[0].TimeToImpact = 1.5;
	const FNPSpiderSenseResult FarResult = FNPHeroCombat::EvaluateThreats(State, Tuning, Stats, Far);
	CHECK(FarResult.bHasThreat);
	CHECK_NEAR(FarResult.Intensity, 0.0, 1.0e-9);
	CHECK(!FarResult.bPerfectDodgeNow);

	// A wider dodge window (skill) turns the same timing into a perfect dodge.
	FNPHeroStats Skilled = Stats;
	Skilled.DodgeWindowScale = 2.0;
	Far[0].TimeToImpact = 0.45;
	CHECK(FNPHeroCombat::EvaluateThreats(State, Tuning, Skilled, Far).bPerfectDodgeNow);
}

NP_TEST(Combat_PerfectDodgeGrantsSlowMotionAndFocus)
{
	const FNPCombatTuning Tuning;
	FNPHeroStats Stats;
	FNPHeroCombatState State;
	FNPSpiderSenseResult Sense;
	Sense.bHasThreat = true;
	Sense.bPerfectDodgeNow = true;

	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));
	CHECK(FNPHeroCombat::StartDodge(State, Tuning, Stats, Sense));
	CHECK(State.bDodging);
	CHECK(State.Phase == ENPAttackPhase::None); // the attack is cancelled
	CHECK_NEAR(State.SlowMotionTimer, Tuning.PerfectDodgeSlowMotionSeconds, 1.0e-9);
	CHECK_NEAR(State.Focus, Tuning.PerfectDodgeFocusGain, 1.0e-9);

	// No second dodge while dodging.
	CHECK(!FNPHeroCombat::StartDodge(State, Tuning, Stats, Sense));

	// A late (non-perfect) dodge gives nothing extra.
	FNPHeroCombatState Late;
	FNPSpiderSenseResult LateSense;
	LateSense.bHasThreat = true;
	LateSense.bPerfectDodgeNow = false;
	CHECK(FNPHeroCombat::StartDodge(Late, Tuning, Stats, LateSense));
	CHECK_NEAR(Late.SlowMotionTimer, 0.0, 1.0e-9);
	CHECK_NEAR(Late.Focus, 0.0, 1.0e-9);

	// Skill bonus: focus gain scale and the flat bonus apply.
	FNPHeroStats Skilled = Stats;
	Skilled.FocusGainScale = 1.2;
	Skilled.PerfectDodgeFocusBonus = 15.0;
	FNPHeroCombatState Bonus;
	CHECK(FNPHeroCombat::StartDodge(Bonus, Tuning, Skilled, Sense));
	CHECK_NEAR(Bonus.Focus, (Tuning.PerfectDodgeFocusGain + 15.0) * 1.2, 1.0e-9);
}

NP_TEST(Combat_DodgeAvoidsDamageOnlyDuringTheInvulnerableWindow)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	FNPSpiderSenseResult Sense;
	Sense.bHasThreat = true;
	Sense.bPerfectDodgeNow = true;
	FNPIncomingAttack Attack;
	Attack.Damage = 10.0;

	CHECK(FNPHeroCombat::StartDodge(State, Tuning, Stats, Sense));
	FNPIncomingHitResult Early = FNPHeroCombat::ReceiveAttack(State, Tuning, Stats, Attack);
	CHECK(Early.bDodged);
	CHECK(Early.bPerfectDodge);
	CHECK_NEAR(State.Health, 100.0, 1.0e-9);

	// Past the invulnerable part of the dodge but still dodging: the hit lands.
	FNPHeroCombat::Tick(State, Tuning, Stats, Tuning.DodgeInvulnerableSeconds + 0.01);
	CHECK(State.bDodging);
	FNPIncomingHitResult Late = FNPHeroCombat::ReceiveAttack(State, Tuning, Stats, Attack);
	CHECK(!Late.bDodged);
	CHECK_NEAR(Late.DamageTaken, 10.0, 1.0e-9);
	CHECK_NEAR(State.Health, 90.0, 1.0e-9);

	// After a hit the hero is briefly invulnerable.
	FNPIncomingHitResult FollowUp = FNPHeroCombat::ReceiveAttack(State, Tuning, Stats, Attack);
	CHECK(FollowUp.bDodged);
	CHECK_NEAR(State.Health, 90.0, 1.0e-9);

	// The dodge ends after its duration.
	FNPHeroCombat::Tick(State, Tuning, Stats, Tuning.DodgeDurationSeconds);
	CHECK(!State.bDodging);
}

NP_TEST(Combat_HitReducesHealthAndResetsCombo)
{
	const FNPCombatTuning Tuning;
	FNPHeroStats Stats;
	FNPHeroCombatState State;
	State.ComboCount = 5;
	State.ComboTimer = 2.0;
	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));

	FNPIncomingAttack Attack;
	Attack.Damage = 20.0;
	const FNPIncomingHitResult Result = FNPHeroCombat::ReceiveAttack(State, Tuning, Stats, Attack);
	CHECK(!Result.bDodged);
	CHECK_NEAR(Result.DamageTaken, 20.0, 1.0e-9);
	CHECK_NEAR(State.Health, 80.0, 1.0e-9);
	CHECK(State.ComboCount == 0);
	CHECK(State.Phase == ENPAttackPhase::None);
	CHECK_NEAR(State.TimeSinceLastDamage, 0.0, 1.0e-9);

	// Damage reduction from skills.
	Stats.DamageReduction = 0.1;
	FNPHeroCombatState Armoured;
	FNPHeroCombat::ReceiveAttack(Armoured, Tuning, Stats, Attack);
	CHECK_NEAR(Armoured.Health, 82.0, 1.0e-9);
}

NP_TEST(Combat_HeroIsDefeatedAtZeroHealth)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	State.Health = 5.0;
	FNPIncomingAttack Attack;
	Attack.Damage = 20.0;

	const FNPIncomingHitResult Result = FNPHeroCombat::ReceiveAttack(State, Tuning, Stats, Attack);
	CHECK(Result.bHeroDefeated);
	CHECK(State.bDefeated);
	CHECK_NEAR(State.Health, 0.0, 1.0e-9);

	// Nothing happens after defeat.
	const FNPIncomingHitResult After = FNPHeroCombat::ReceiveAttack(State, Tuning, Stats, Attack);
	CHECK(!After.bHeroDefeated);
	CHECK_NEAR(After.DamageTaken, 0.0, 1.0e-9);
	CHECK(!FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));
	CHECK(!FNPHeroCombat::StartDodge(State, Tuning, Stats, FNPSpiderSenseResult()));
	CHECK(!FNPHeroCombat::CanUseFinisher(State, Stats));
}

NP_TEST(Combat_FinisherRequiresFullFocusAndHeals)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	State.Health = 50.0;
	FNPEnemyVitals Enemy = NPCombatTest::MakeEnemy(1000.0, 1000.0);

	State.Focus = 50.0;
	CHECK(!FNPHeroCombat::CanUseFinisher(State, Stats));
	CHECK(!FNPHeroCombat::StartAttack(State, Tuning, Stats, 13));

	State.Focus = 100.0;
	CHECK(FNPHeroCombat::CanUseFinisher(State, Stats));
	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 13));
	CHECK_NEAR(State.Focus, 0.0, 1.0e-9);

	NPCombatTest::TickUntilActive(State, Tuning, Stats);
	FNPHitResult Result;
	CHECK(FNPHeroCombat::ApplyAttack(State, Tuning, Stats, Enemy, Result));
	CHECK_NEAR(Result.DamageDealt, 120.0, 1.0e-9);
	CHECK_NEAR(State.Health, 50.0 + 0.10 * State.MaxHealth, 1.0e-9);
}

NP_TEST(Combat_StealthTakedownBonus)
{
	const FNPCombatTuning Tuning;
	FNPHeroStats Stats;
	FNPHeroCombatState State;
	FNPEnemyVitals Enemy = NPCombatTest::MakeEnemy(1000.0, 1000.0);
	const FNPAttackDef* Takedown = FNPHeroCombat::FindAttack(14);
	const FNPAttackDef* Finisher = FNPHeroCombat::FindAttack(13);
	CHECK(Takedown != nullptr && Finisher != nullptr);

	bool bStealthHit = false;
	State.bUndetected = true;
	// Counts as a stealth hit, but without the skill the multiplier is 1.
	CHECK_NEAR(FNPHeroCombat::ComputeDamage(State, Tuning, Stats, *Takedown, Enemy, &bStealthHit), 200.0, 1.0e-9);
	CHECK(bStealthHit);

	Stats.StealthDamageScale = 1.5;
	CHECK_NEAR(FNPHeroCombat::ComputeDamage(State, Tuning, Stats, *Takedown, Enemy, &bStealthHit), 300.0, 1.0e-9);
	CHECK(bStealthHit);

	// The finisher is never a stealth hit.
	CHECK_NEAR(FNPHeroCombat::ComputeDamage(State, Tuning, Stats, *Finisher, Enemy, &bStealthHit), 120.0, 1.0e-9);
	CHECK(!bStealthHit);

	// Once the hero is detected the bonus is gone.
	State.bUndetected = false;
	CHECK_NEAR(FNPHeroCombat::ComputeDamage(State, Tuning, Stats, *Takedown, Enemy, &bStealthHit), 200.0, 1.0e-9);
	CHECK(!bStealthHit);
}

NP_TEST(Combat_HealthRegenerationAfterDelay)
{
	const FNPCombatTuning Tuning;
	FNPHeroStats Stats;
	Stats.HealthRegenPerSecond = 2.0;
	FNPHeroCombatState State;
	State.Health = 50.0;

	// Regeneration applies to the whole step in which the delay expires.
	FNPHeroCombat::Tick(State, Tuning, Stats, Tuning.HealthRegenDelaySeconds - 0.05);
	CHECK_NEAR(State.Health, 50.0, 1.0e-9);
	FNPHeroCombat::Tick(State, Tuning, Stats, 0.1);
	CHECK_NEAR(State.Health, 50.2, 1.0e-9);
	FNPHeroCombat::Tick(State, Tuning, Stats, 1.0);
	CHECK_NEAR(State.Health, 52.2, 1.0e-9);

	// Never above the maximum.
	FNPHeroCombat::Tick(State, Tuning, Stats, 100.0);
	CHECK_NEAR(State.Health, State.MaxHealth, 1.0e-9);
}

NP_TEST(Combat_ZeroDeltaTimeIsSafe)
{
	const FNPCombatTuning Tuning;
	const FNPHeroStats Stats;
	FNPHeroCombatState State;
	CHECK(FNPHeroCombat::StartAttack(State, Tuning, Stats, 1));
	FNPHeroCombat::Tick(State, Tuning, Stats, 0.0);
	FNPHeroCombat::Tick(State, Tuning, Stats, -1.0);
	CHECK(State.Phase == ENPAttackPhase::Startup);
	CHECK_NEAR(State.PhaseTime, 0.0, 1.0e-9);
	CHECK(!FNPHeroCombat::IsAttackActive(State));
}
