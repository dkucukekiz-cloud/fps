// Combat rules. See NPCombatModel.h.

#include "Sim/NPCombatModel.h"
#include "Sim/NPProgression.h"

#include <algorithm>

namespace NPCombatPrivate
{
	FNPAttackDef Attack(
		int32 Id, const char* Code, double Damage, double StaggerDamage, double Range, double ArcDegrees,
		double Startup, double Active, double Recovery, double FocusGain, double Knockback, int32 NextCombo)
	{
		FNPAttackDef Def;
		Def.Id = Id;
		Def.Code = Code;
		Def.Damage = Damage;
		Def.StaggerDamage = StaggerDamage;
		Def.Range = Range;
		Def.ArcDegrees = ArcDegrees;
		Def.StartupSeconds = Startup;
		Def.ActiveSeconds = Active;
		Def.RecoverySeconds = Recovery;
		Def.FocusGain = FocusGain;
		Def.KnockbackSpeed = Knockback;
		Def.NextComboAttackId = NextCombo;
		return Def;
	}

	std::vector<FNPAttackDef> BuildAttackCatalog()
	{
		std::vector<FNPAttackDef> Attacks;

		// Ground combo: four light hits.
		Attacks.push_back(Attack(1, "Light1", 12.0, 10.0, 180.0, 120.0, 0.10, 0.08, 0.18, 4.0, 150.0, 2));
		Attacks.push_back(Attack(2, "Light2", 12.0, 10.0, 180.0, 120.0, 0.10, 0.08, 0.18, 4.0, 150.0, 3));
		Attacks.push_back(Attack(3, "Light3", 14.0, 12.0, 190.0, 130.0, 0.11, 0.08, 0.20, 4.0, 200.0, 4));
		Attacks.push_back(Attack(4, "Light4", 20.0, 25.0, 210.0, 140.0, 0.14, 0.10, 0.30, 6.0, 500.0, 0));

		// Heavy chain: two slow, strong hits.
		Attacks.push_back(Attack(5, "Heavy1", 28.0, 35.0, 220.0, 150.0, 0.28, 0.10, 0.40, 8.0, 300.0, 6));
		Attacks.push_back(Attack(6, "Heavy2", 34.0, 45.0, 230.0, 160.0, 0.30, 0.10, 0.45, 9.0, 900.0, 0));

		// Air and traversal attacks.
		FNPAttackDef Air = Attack(7, "AirStrike", 18.0, 20.0, 220.0, 180.0, 0.12, 0.10, 0.25, 5.0, 350.0, 0);
		Air.bIsAirAttack = true;
		Attacks.push_back(Air);

		FNPAttackDef SwingKick = Attack(15, "SwingKick", 30.0, 40.0, 280.0, 160.0, 0.10, 0.12, 0.30, 8.0, 1200.0, 0);
		SwingKick.bIsAirAttack = true;
		Attacks.push_back(SwingKick);

		// Web shots: three quick ranged hits.
		FNPAttackDef Web1 = Attack(8, "WebShot1", 6.0, 8.0, 3000.0, 20.0, 0.08, 0.05, 0.20, 3.0, 0.0, 9);
		Web1.bRanged = true;
		Attacks.push_back(Web1);
		FNPAttackDef Web2 = Attack(9, "WebShot2", 6.0, 8.0, 3000.0, 20.0, 0.08, 0.05, 0.20, 3.0, 0.0, 10);
		Web2.bRanged = true;
		Attacks.push_back(Web2);
		FNPAttackDef Web3 = Attack(10, "WebShot3", 10.0, 14.0, 3000.0, 20.0, 0.10, 0.05, 0.28, 4.0, 300.0, 0);
		Web3.bRanged = true;
		Attacks.push_back(Web3);

		// Web pull: drags the target towards the hero.
		FNPAttackDef Pull = Attack(11, "WebPull", 8.0, 12.0, 2500.0, 25.0, 0.12, 0.06, 0.30, 5.0, 0.0, 0);
		Pull.bRanged = true;
		Pull.bPullsTarget = true;
		Attacks.push_back(Pull);

		// Counter after a perfect dodge.
		Attacks.push_back(Attack(12, "DodgeCounter", 40.0, 60.0, 260.0, 180.0, 0.08, 0.10, 0.30, 12.0, 700.0, 0));

		// Finisher: costs a full focus bar.
		FNPAttackDef Finisher = Attack(13, "Finisher", 120.0, 0.0, 240.0, 180.0, 0.20, 0.15, 0.60, 0.0, 0.0, 0);
		Finisher.bIsFinisher = true;
		Finisher.bUnblockable = true;
		Finisher.FocusCost = 100.0;
		Attacks.push_back(Finisher);

		// Stealth takedown: instant against an unaware, non-boss enemy.
		FNPAttackDef Takedown = Attack(14, "StealthTakedown", 200.0, 0.0, 200.0, 180.0, 0.15, 0.10, 0.50, 10.0, 0.0, 0);
		Takedown.bUnblockable = true;
		Attacks.push_back(Takedown);

		return Attacks;
	}
}

const std::vector<FNPAttackDef>& FNPHeroCombat::GetAttackCatalog()
{
	static const std::vector<FNPAttackDef> Attacks = NPCombatPrivate::BuildAttackCatalog();
	return Attacks;
}

const FNPAttackDef* FNPHeroCombat::FindAttack(int32 AttackId)
{
	for (const FNPAttackDef& Attack : GetAttackCatalog())
	{
		if (Attack.Id == AttackId)
		{
			return &Attack;
		}
	}
	return nullptr;
}

bool FNPHeroCombat::StartAttack(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, int32 AttackId)
{
	const FNPAttackDef* Attack = FindAttack(AttackId);
	if (Attack == nullptr || State.bDefeated)
	{
		return false;
	}
	// A new attack may only start from idle or by cancelling the recovery of the previous one.
	if (State.Phase != ENPAttackPhase::None && State.Phase != ENPAttackPhase::Recovery)
	{
		return false;
	}
	if (Attack->bIsAirAttack && !State.bAirborne)
	{
		return false;
	}
	if (Attack->FocusCost > 0.0 && State.Focus < Attack->FocusCost)
	{
		return false;
	}
	if (Attack->FocusCost > 0.0)
	{
		State.Focus = FMath::Max(0.0, State.Focus - Attack->FocusCost);
	}

	State.CurrentAttackId = AttackId;
	State.Phase = ENPAttackPhase::Startup;
	State.PhaseTime = 0.0;
	(void)Tuning;
	(void)Stats;
	return true;
}

void FNPHeroCombat::Tick(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, double DeltaSeconds)
{
	if (DeltaSeconds <= 0.0)
	{
		return;
	}

	// Attack phases.
	if (State.Phase != ENPAttackPhase::None)
	{
		const FNPAttackDef* Attack = FindAttack(State.CurrentAttackId);
		if (Attack == nullptr)
		{
			State.Phase = ENPAttackPhase::None;
			State.CurrentAttackId = 0;
			State.PhaseTime = 0.0;
		}
		else
		{
			State.PhaseTime += DeltaSeconds;
			switch (State.Phase)
			{
			case ENPAttackPhase::Startup:
				if (State.PhaseTime >= Attack->StartupSeconds)
				{
					State.Phase = ENPAttackPhase::Active;
					State.PhaseTime -= Attack->StartupSeconds;
				}
				break;
			case ENPAttackPhase::Active:
				if (State.PhaseTime >= Attack->ActiveSeconds)
				{
					State.Phase = ENPAttackPhase::Recovery;
					State.PhaseTime -= Attack->ActiveSeconds;
				}
				break;
			case ENPAttackPhase::Recovery:
				if (State.PhaseTime >= Attack->RecoverySeconds)
				{
					State.Phase = ENPAttackPhase::None;
					State.CurrentAttackId = 0;
					State.PhaseTime = 0.0;
				}
				break;
			default:
				break;
			}
		}
	}

	// Combo timeout.
	if (State.ComboCount > 0)
	{
		State.ComboTimer -= DeltaSeconds;
		if (State.ComboTimer <= 0.0)
		{
			State.ComboCount = 0;
			State.ComboTimer = 0.0;
		}
	}

	// Dodge.
	if (State.bDodging)
	{
		State.DodgeTime += DeltaSeconds;
		if (State.DodgeTime >= Tuning.DodgeDurationSeconds)
		{
			State.bDodging = false;
			State.DodgeTime = 0.0;
		}
	}
	State.DodgeCooldown = FMath::Max(0.0, State.DodgeCooldown - DeltaSeconds);
	State.SlowMotionTimer = FMath::Max(0.0, State.SlowMotionTimer - DeltaSeconds);
	State.InvulnerableTimer = FMath::Max(0.0, State.InvulnerableTimer - DeltaSeconds);

	// Health regeneration.
	State.TimeSinceLastDamage += DeltaSeconds;
	if (!State.bDefeated && Stats.HealthRegenPerSecond > 0.0 && State.TimeSinceLastDamage >= Tuning.HealthRegenDelaySeconds)
	{
		State.Health = FMath::Min(State.MaxHealth, State.Health + Stats.HealthRegenPerSecond * DeltaSeconds);
	}
}

bool FNPHeroCombat::IsAttackActive(const FNPHeroCombatState& State)
{
	return State.Phase == ENPAttackPhase::Active && State.CurrentAttackId != 0;
}

double FNPHeroCombat::GetTimeUntilActive(const FNPHeroCombatState& State, const FNPAttackDef& Attack)
{
	if (State.CurrentAttackId != Attack.Id)
	{
		return 0.0;
	}
	switch (State.Phase)
	{
	case ENPAttackPhase::Startup:
		return FMath::Max(0.0, Attack.StartupSeconds - State.PhaseTime);
	case ENPAttackPhase::Active:
	case ENPAttackPhase::Recovery:
		return 0.0;
	default:
		return 0.0;
	}
}

double FNPHeroCombat::GetComboDamageMultiplier(const FNPHeroCombatState& State, const FNPCombatTuning& Tuning)
{
	const int32 Hits = FMath::Clamp(State.ComboCount, 0, Tuning.MaxComboCount);
	const double Bonus = FMath::Min(Tuning.MaxComboDamageBonus, static_cast<double>(Hits) * Tuning.ComboDamageBonusPerHit);
	return 1.0 + Bonus;
}

double FNPHeroCombat::ComputeDamage(const FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const FNPAttackDef& Attack, const FNPEnemyVitals& Enemy, bool* OutStealthHit)
{
	double Damage = Attack.Damage * GetComboDamageMultiplier(State, Tuning) * Stats.ComboDamageScale;

	const bool bStealthHit = State.bUndetected && Attack.bUnblockable && !Attack.bIsFinisher;
	if (bStealthHit)
	{
		Damage *= Stats.StealthDamageScale;
	}
	if (Attack.bIsFinisher)
	{
		Damage *= Stats.FinisherDamageScale;
	}
	if (IsStunned(Enemy))
	{
		Damage *= Tuning.StunnedDamageMultiplier;
	}
	if (OutStealthHit != nullptr)
	{
		*OutStealthHit = bStealthHit;
	}
	return Damage;
}

bool FNPHeroCombat::ApplyAttack(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, FNPEnemyVitals& Enemy, FNPHitResult& OutResult)
{
	OutResult = FNPHitResult();
	if (!IsAttackActive(State) || Enemy.bDefeated)
	{
		return false;
	}
	const FNPAttackDef* Attack = FindAttack(State.CurrentAttackId);
	if (Attack == nullptr)
	{
		return false;
	}

	bool bStealthHit = false;
	const double Damage = ComputeDamage(State, Tuning, Stats, *Attack, Enemy, &bStealthHit);
	ApplyDamageToEnemy(Enemy, Damage, Attack->StaggerDamage, Tuning, OutResult);
	OutResult.bWasStealthHit = bStealthHit;

	RegisterHit(State, Tuning, Stats, *Attack);
	return true;
}

void FNPHeroCombat::RegisterHit(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const FNPAttackDef& Attack)
{
	// Combo and focus.
	State.ComboCount = FMath::Min(Tuning.MaxComboCount, State.ComboCount + 1);
	State.ComboTimer = Tuning.ComboTimeoutSeconds;
	State.Focus = FMath::Min(State.MaxFocus, State.Focus + Attack.FocusGain * Stats.FocusGainScale);

	if (Attack.bIsFinisher)
	{
		State.Health = FMath::Min(State.MaxHealth, State.Health + GetFinisherHealAmount(Stats) * State.MaxHealth);
	}
}

void FNPHeroCombat::InitEnemyVitals(FNPEnemyVitals& Vitals, double MaxHealth, double MaxStagger, double StaggerResistance)
{
	Vitals = FNPEnemyVitals();
	Vitals.MaxHealth = FMath::Max(1.0, MaxHealth);
	Vitals.Health = Vitals.MaxHealth;
	Vitals.MaxStagger = FMath::Max(1.0, MaxStagger);
	Vitals.StaggerResistance = FMath::Clamp(StaggerResistance, 0.0, 1.0);
}

void FNPHeroCombat::ApplyDamageToEnemy(FNPEnemyVitals& Vitals, double Damage, double StaggerDamage, const FNPCombatTuning& Tuning, FNPHitResult& OutResult)
{
	OutResult = FNPHitResult();
	if (Vitals.bDefeated || Damage <= 0.0)
	{
		return;
	}

	const double Applied = FMath::Min(Vitals.Health, Damage);
	Vitals.Health -= Applied;
	OutResult.DamageDealt = Applied;

	if (StaggerDamage > 0.0 && Vitals.Health > 0.0)
	{
		const double EffectiveStagger = StaggerDamage * (1.0 - Vitals.StaggerResistance);
		Vitals.Stagger += EffectiveStagger;
		OutResult.StaggerDealt = EffectiveStagger;
		if (Vitals.Stagger >= Vitals.MaxStagger)
		{
			Vitals.Stagger = 0.0;
			Vitals.StunTimer = Tuning.StunSeconds;
			OutResult.bTargetStunned = true;
		}
	}

	if (Vitals.Health <= 0.0)
	{
		Vitals.Health = 0.0;
		Vitals.bDefeated = true;
		Vitals.StunTimer = 0.0;
		OutResult.bTargetDefeated = true;
	}
}

void FNPHeroCombat::TickEnemyVitals(FNPEnemyVitals& Vitals, double DeltaSeconds)
{
	if (Vitals.bDefeated || DeltaSeconds <= 0.0)
	{
		return;
	}
	if (Vitals.StunTimer > 0.0)
	{
		Vitals.StunTimer = FMath::Max(0.0, Vitals.StunTimer - DeltaSeconds);
	}
	else if (Vitals.Stagger > 0.0)
	{
		// Stagger bleeds off slowly when the enemy is not being hit.
		Vitals.Stagger = FMath::Max(0.0, Vitals.Stagger - 0.08 * Vitals.MaxStagger * DeltaSeconds);
	}
}

bool FNPHeroCombat::IsStunned(const FNPEnemyVitals& Vitals)
{
	return !Vitals.bDefeated && Vitals.StunTimer > 0.0;
}

FNPSpiderSenseResult FNPHeroCombat::EvaluateThreats(const FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const std::vector<FNPIncomingAttack>& Threats)
{
	FNPSpiderSenseResult Result;
	if (State.bDefeated)
	{
		return Result;
	}

	const FNPIncomingAttack* MostUrgent = nullptr;
	for (const FNPIncomingAttack& Threat : Threats)
	{
		// Only attacks that are about to land matter; one that already missed is ignored.
		if (Threat.TimeToImpact < 0.0)
		{
			continue;
		}
		if (MostUrgent == nullptr || Threat.TimeToImpact < MostUrgent->TimeToImpact)
		{
			MostUrgent = &Threat;
		}
	}
	if (MostUrgent == nullptr)
	{
		return Result;
	}

	Result.bHasThreat = true;
	Result.TimeToImpact = MostUrgent->TimeToImpact;
	Result.bRanged = MostUrgent->bRanged;
	Result.bUnblockable = MostUrgent->bUnblockable;
	Result.SourceId = MostUrgent->SourceId;
	Result.Intensity = FMath::Clamp(1.0 - MostUrgent->TimeToImpact / Tuning.ThreatNoticeSeconds, 0.0, 1.0);
	Result.bPerfectDodgeNow = MostUrgent->TimeToImpact <= Tuning.PerfectDodgeWindowSeconds * Stats.DodgeWindowScale;
	return Result;
}

bool FNPHeroCombat::StartDodge(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const FNPSpiderSenseResult& Sense)
{
	if (State.bDefeated || State.bDodging || State.DodgeCooldown > 0.0)
	{
		return false;
	}

	State.bDodging = true;
	State.DodgeTime = 0.0;
	State.DodgeCooldown = Tuning.DodgeCooldownSeconds;

	// A dodge cancels the current attack.
	State.Phase = ENPAttackPhase::None;
	State.CurrentAttackId = 0;
	State.PhaseTime = 0.0;

	if (Sense.bHasThreat && Sense.bPerfectDodgeNow)
	{
		State.SlowMotionTimer = Tuning.PerfectDodgeSlowMotionSeconds;
		State.Focus = FMath::Min(State.MaxFocus, State.Focus + (Tuning.PerfectDodgeFocusGain + Stats.PerfectDodgeFocusBonus) * Stats.FocusGainScale);
	}
	return true;
}

FNPIncomingHitResult FNPHeroCombat::ReceiveAttack(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const FNPIncomingAttack& Attack)
{
	FNPIncomingHitResult Result;
	if (State.bDefeated)
	{
		return Result;
	}

	// Dodge: the first part of the dodge makes the hero untouchable.
	if (State.bDodging && State.DodgeTime <= Tuning.DodgeInvulnerableSeconds)
	{
		Result.bDodged = true;
		Result.bPerfectDodge = State.SlowMotionTimer > 0.0;
		return Result;
	}
	if (State.InvulnerableTimer > 0.0)
	{
		Result.bDodged = true;
		return Result;
	}

	const double Damage = FMath::Max(0.0, Attack.Damage * (1.0 - Stats.DamageReduction));
	const double Applied = FMath::Min(State.Health, Damage);
	State.Health -= Applied;
	State.TimeSinceLastDamage = 0.0;
	State.InvulnerableTimer = Tuning.HitInvulnerabilitySeconds;
	State.ComboCount = 0;
	State.ComboTimer = 0.0;
	State.Phase = ENPAttackPhase::None;
	State.CurrentAttackId = 0;
	State.PhaseTime = 0.0;

	Result.DamageTaken = Applied;
	if (State.Health <= 0.0)
	{
		State.Health = 0.0;
		State.bDefeated = true;
		Result.bHeroDefeated = true;
	}
	return Result;
}

bool FNPHeroCombat::CanUseFinisher(const FNPHeroCombatState& State, const FNPHeroStats& Stats)
{
	(void)Stats;
	if (State.bDefeated)
	{
		return false;
	}
	const FNPAttackDef* Finisher = FindAttack(13);
	return Finisher != nullptr && State.Focus >= Finisher->FocusCost;
}

double FNPHeroCombat::GetFinisherHealAmount(const FNPHeroStats& Stats)
{
	(void)Stats;
	return 0.10;
}
