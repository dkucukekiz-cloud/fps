// Enemy AI rules. See NPAIDirector.h.

#include "Sim/NPAIDirector.h"
#include "Sim/NPRandom.h"

#include <algorithm>

namespace NPAIDirectorPrivate
{
	FNPEnemyArchetypeDef Archetype(
		ENPEnemyArchetype Type, const char* Code, double MaxHealth, double MaxStagger, double StaggerResistance,
		double MoveSpeed, double AttackRange, double PreferredRange, double SightRange, double SightHalfAngle,
		double HearingRange, double AttackDamage, double AttackInterval, double Aggression, bool bRanged, bool bFlies, bool bIsBoss)
	{
		FNPEnemyArchetypeDef Def;
		Def.Type = Type;
		Def.Code = Code;
		Def.MaxHealth = MaxHealth;
		Def.MaxStagger = MaxStagger;
		Def.StaggerResistance = StaggerResistance;
		Def.MoveSpeed = MoveSpeed;
		Def.AttackRange = AttackRange;
		Def.PreferredRange = PreferredRange;
		Def.SightRange = SightRange;
		Def.SightHalfAngleDegrees = SightHalfAngle;
		Def.HearingRange = HearingRange;
		Def.AttackDamage = AttackDamage;
		Def.AttackInterval = AttackInterval;
		Def.Aggression = Aggression;
		Def.bRanged = bRanged;
		Def.bFlies = bFlies;
		Def.bIsBoss = bIsBoss;
		return Def;
	}

	std::vector<FNPEnemyArchetypeDef> BuildArchetypes()
	{
		std::vector<FNPEnemyArchetypeDef> Archetypes;
		Archetypes.push_back(Archetype(ENPEnemyArchetype::Thug, "Thug", 60.0, 40.0, 0.0, 420.0, 180.0, 140.0, 3500.0, 60.0, 1500.0, 8.0, 1.6, 0.6, false, false, false));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::Gunner, "Gunner", 45.0, 30.0, 0.0, 380.0, 3000.0, 1800.0, 4500.0, 55.0, 1800.0, 10.0, 1.4, 0.4, true, false, false));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::Shield, "Shield", 90.0, 60.0, 0.3, 340.0, 200.0, 150.0, 3500.0, 60.0, 1500.0, 12.0, 2.0, 0.5, false, false, false));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::Brute, "Brute", 180.0, 120.0, 0.5, 300.0, 240.0, 180.0, 3500.0, 60.0, 1200.0, 22.0, 2.6, 0.8, false, false, false));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::Drone, "Drone", 35.0, 20.0, 0.0, 700.0, 2500.0, 1500.0, 5000.0, 70.0, 0.0, 7.0, 1.0, 0.5, true, true, false));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::Sniper, "Sniper", 40.0, 20.0, 0.0, 300.0, 8000.0, 6000.0, 9000.0, 25.0, 1000.0, 30.0, 4.0, 0.3, true, false, false));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::BossKaya, "BossKaya", 600.0, 300.0, 0.7, 360.0, 260.0, 200.0, 6000.0, 80.0, 2500.0, 26.0, 1.8, 1.0, false, false, true));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::BossKiska, "BossKiska", 800.0, 400.0, 0.7, 340.0, 700.0, 450.0, 6000.0, 80.0, 2500.0, 24.0, 2.0, 1.0, false, false, true));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::BossAkbaba, "BossAkbaba", 700.0, 350.0, 0.6, 650.0, 900.0, 700.0, 9000.0, 90.0, 2000.0, 28.0, 2.2, 1.0, true, true, true));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::BossGolge, "BossGolge", 650.0, 300.0, 0.6, 480.0, 600.0, 500.0, 6000.0, 80.0, 3000.0, 30.0, 1.6, 1.0, true, false, true));
		Archetypes.push_back(Archetype(ENPEnemyArchetype::BossMimar, "BossMimar", 1000.0, 500.0, 0.75, 380.0, 2500.0, 1200.0, 9000.0, 90.0, 2500.0, 32.0, 2.0, 1.0, true, false, true));
		return Archetypes;
	}

	FNPBossAttackDef BossAttack(int32 Id, const char* Code, const char* Name, double Damage, double Range, double Cooldown, bool bUnblockable, bool bRanged, bool bAreaEffect, int32 MinPhase)
	{
		FNPBossAttackDef Def;
		Def.Id = Id;
		Def.Code = Code;
		Def.Name = Name;
		Def.Damage = Damage;
		Def.Range = Range;
		Def.CooldownSeconds = Cooldown;
		Def.bUnblockable = bUnblockable;
		Def.bRanged = bRanged;
		Def.bAreaEffect = bAreaEffect;
		Def.MinPhase = MinPhase;
		return Def;
	}

	FNPBossPhaseDef BossPhase(int32 Index, double HealthThreshold, std::vector<int32> AttackIds, double SpeedScale, double CooldownScale, const char* Description)
	{
		FNPBossPhaseDef Def;
		Def.PhaseIndex = Index;
		Def.HealthThreshold = HealthThreshold;
		Def.AttackIds = std::move(AttackIds);
		Def.SpeedScale = SpeedScale;
		Def.CooldownScale = CooldownScale;
		Def.Description = Description;
		return Def;
	}

	std::vector<FNPBossDef> BuildBosses()
	{
		std::vector<FNPBossDef> Bosses;

		// --- Baron Kaya: heavy melee, throws objects, calls guards ------------------------------------
		{
			FNPBossDef Boss;
			Boss.BossId = ENPBossId::Kaya;
			Boss.Archetype = ENPEnemyArchetype::BossKaya;
			Boss.Code = "Kaya";
			Boss.Name = "Baron Viktor Kaya";
			Boss.Attacks.push_back(BossAttack(1, "HeavyPunch", "Ağır Yumruk", 26.0, 260.0, 2.0, false, false, false, 1));
			Boss.Attacks.push_back(BossAttack(2, "Sweep", "Süpürme", 22.0, 320.0, 4.0, false, false, true, 1));
			Boss.Attacks.push_back(BossAttack(3, "ThrowObject", "Nesne Fırlatma", 20.0, 3000.0, 3.5, false, true, false, 2));
			Boss.Attacks.push_back(BossAttack(4, "Charge", "Hücum", 34.0, 1500.0, 6.0, true, false, false, 3));
			Boss.Phases.push_back(BossPhase(1, 1.00, { 1, 2 }, 1.0, 1.0, "Yakın dövüş"));
			Boss.Phases.push_back(BossPhase(2, 0.66, { 1, 2, 3 }, 1.1, 0.9, "Nesne fırlatma eklenir"));
			Boss.Phases.push_back(BossPhase(3, 0.33, { 1, 2, 3, 4 }, 1.2, 0.75, "Hücum eklenir"));
			Bosses.push_back(Boss);
		}

		// --- Dr. Kiska: four mechanical arms ---------------------------------------------------------
		{
			FNPBossDef Boss;
			Boss.BossId = ENPBossId::Kiska;
			Boss.Archetype = ENPEnemyArchetype::BossKiska;
			Boss.Code = "Kiska";
			Boss.Name = "Dr. Selim Aksoy (Kıskaç)";
			Boss.Attacks.push_back(BossAttack(11, "ArmStrike", "Kol Darbesi", 24.0, 700.0, 1.8, false, false, false, 1));
			Boss.Attacks.push_back(BossAttack(12, "ArmSweep", "Kol Süpürmesi", 22.0, 750.0, 3.5, false, false, true, 1));
			Boss.Attacks.push_back(BossAttack(13, "ArmGrab", "Yakalama", 30.0, 650.0, 7.0, true, false, false, 2));
			Boss.Attacks.push_back(BossAttack(14, "GroundSlam", "Zemine Vuruş", 36.0, 900.0, 6.0, true, false, true, 3));
			Boss.Phases.push_back(BossPhase(1, 1.00, { 11, 12 }, 1.0, 1.0, "İki kol"));
			Boss.Phases.push_back(BossPhase(2, 0.66, { 11, 12, 13 }, 1.1, 0.9, "Yakalama eklenir"));
			Boss.Phases.push_back(BossPhase(3, 0.33, { 11, 12, 13, 14 }, 1.2, 0.75, "Dört kol"));
			Bosses.push_back(Boss);
		}

		// --- Akbaba: aerial ---------------------------------------------------------------------------
		{
			FNPBossDef Boss;
			Boss.BossId = ENPBossId::Akbaba;
			Boss.Archetype = ENPEnemyArchetype::BossAkbaba;
			Boss.Code = "Akbaba";
			Boss.Name = "Kaan Demirci (Akbaba)";
			Boss.Attacks.push_back(BossAttack(21, "Dive", "Dalış", 28.0, 900.0, 3.0, false, false, false, 1));
			Boss.Attacks.push_back(BossAttack(22, "FeatherShot", "Tüy Atışı", 18.0, 4000.0, 2.5, false, true, false, 1));
			Boss.Attacks.push_back(BossAttack(23, "Gust", "Rüzgâr", 16.0, 1200.0, 6.0, true, true, true, 2));
			Boss.Attacks.push_back(BossAttack(24, "DroneSwarm", "Dron Sürüsü", 22.0, 5000.0, 9.0, false, true, true, 3));
			Boss.Phases.push_back(BossPhase(1, 1.00, { 21, 22 }, 1.0, 1.0, "Dalış ve atış"));
			Boss.Phases.push_back(BossPhase(2, 0.66, { 21, 22, 23 }, 1.15, 0.9, "Rüzgâr eklenir"));
			Boss.Phases.push_back(BossPhase(3, 0.33, { 21, 22, 23, 24 }, 1.3, 0.75, "Dron sürüsü"));
			Bosses.push_back(Boss);
		}

		// --- Golge: stealth and sonic mines -----------------------------------------------------------
		{
			FNPBossDef Boss;
			Boss.BossId = ENPBossId::Golge;
			Boss.Archetype = ENPEnemyArchetype::BossGolge;
			Boss.Code = "Golge";
			Boss.Name = "Aaron Karaca (Gölge)";
			Boss.Attacks.push_back(BossAttack(31, "SonicShot", "Sonik Atış", 24.0, 4000.0, 2.0, false, true, false, 1));
			Boss.Attacks.push_back(BossAttack(32, "Ambush", "Pusu", 32.0, 400.0, 5.0, true, false, false, 1));
			Boss.Attacks.push_back(BossAttack(33, "Mine", "Sonik Mayın", 30.0, 2500.0, 6.0, true, false, true, 2));
			Boss.Attacks.push_back(BossAttack(34, "CloakBarrage", "Görünmez Yaylım", 26.0, 5000.0, 8.0, false, true, true, 3));
			Boss.Phases.push_back(BossPhase(1, 1.00, { 31, 32 }, 1.0, 1.0, "Görünür"));
			Boss.Phases.push_back(BossPhase(2, 0.66, { 31, 32, 33 }, 1.1, 0.9, "Mayınlar"));
			Boss.Phases.push_back(BossPhase(3, 0.33, { 31, 32, 33, 34 }, 1.25, 0.75, "Görünmez yaylım"));
			Bosses.push_back(Boss);
		}

		// --- Mimar: drones, shield generators, lightning ---------------------------------------------
		{
			FNPBossDef Boss;
			Boss.BossId = ENPBossId::Mimar;
			Boss.Archetype = ENPEnemyArchetype::BossMimar;
			Boss.Code = "Mimar";
			Boss.Name = "Haluk Erdem (Mimar)";
			Boss.Attacks.push_back(BossAttack(41, "DroneVolley", "Dron Yaylımı", 20.0, 5000.0, 2.5, false, true, false, 1));
			Boss.Attacks.push_back(BossAttack(42, "ShieldPulse", "Kalkan Darbesi", 26.0, 600.0, 4.0, true, false, true, 1));
			Boss.Attacks.push_back(BossAttack(43, "LightningRod", "Yıldırım Çubuğu", 38.0, 3000.0, 7.0, true, true, true, 2));
			Boss.Attacks.push_back(BossAttack(44, "Overload", "Aşırı Yük", 44.0, 4000.0, 10.0, true, true, true, 3));
			Boss.Attacks.push_back(BossAttack(45, "FinalBarrage", "Son Yaylım", 34.0, 6000.0, 5.0, false, true, true, 4));
			Boss.Phases.push_back(BossPhase(1, 1.00, { 41, 42 }, 1.0, 1.0, "Dronlar"));
			Boss.Phases.push_back(BossPhase(2, 0.75, { 41, 42, 43 }, 1.1, 0.9, "Yıldırım"));
			Boss.Phases.push_back(BossPhase(3, 0.50, { 41, 42, 43, 44 }, 1.2, 0.8, "Aşırı yük"));
			Boss.Phases.push_back(BossPhase(4, 0.25, { 41, 42, 43, 44, 45 }, 1.3, 0.7, "Son yaylım"));
			Bosses.push_back(Boss);
		}

		return Bosses;
	}
}

// ---------------------------------------------------------------------------------------------------
// Archetypes
// ---------------------------------------------------------------------------------------------------

const std::vector<FNPEnemyArchetypeDef>& FNPAIDirector::GetArchetypes()
{
	static const std::vector<FNPEnemyArchetypeDef> Archetypes = NPAIDirectorPrivate::BuildArchetypes();
	return Archetypes;
}

const FNPEnemyArchetypeDef* FNPAIDirector::FindArchetype(ENPEnemyArchetype Type)
{
	for (const FNPEnemyArchetypeDef& Def : GetArchetypes())
	{
		if (Def.Type == Type)
		{
			return &Def;
		}
	}
	return nullptr;
}

const FNPEnemyArchetypeDef* FNPAIDirector::FindBossArchetype(ENPBossId BossId)
{
	switch (BossId)
	{
	case ENPBossId::Kaya: return FindArchetype(ENPEnemyArchetype::BossKaya);
	case ENPBossId::Kiska: return FindArchetype(ENPEnemyArchetype::BossKiska);
	case ENPBossId::Akbaba: return FindArchetype(ENPEnemyArchetype::BossAkbaba);
	case ENPBossId::Golge: return FindArchetype(ENPEnemyArchetype::BossGolge);
	case ENPBossId::Mimar: return FindArchetype(ENPEnemyArchetype::BossMimar);
	default: return nullptr;
	}
}

// ---------------------------------------------------------------------------------------------------
// Perception
// ---------------------------------------------------------------------------------------------------

bool FNPAIPerception::CanSee(const FNPPerceptionInput& Input, const FNPEnemyArchetypeDef& Def, const FNPWorldConditions& Conditions)
{
	if (!Input.bLineOfSight)
	{
		return false;
	}

	const FVector ToTarget = Input.TargetPosition - Input.ObserverPosition;
	const double Distance = ToTarget.Size();
	const double EffectiveRange = Def.SightRange * Conditions.VisibilityScale;
	if (Distance > EffectiveRange)
	{
		return false;
	}

	// Anything within arm's reach is noticed regardless of facing.
	const double CloseRange = 300.0;
	if (Distance <= CloseRange)
	{
		return true;
	}

	const FVector Forward = Input.ObserverForward.GetSafeNormal();
	const FVector Direction = ToTarget.GetSafeNormal();
	if (Forward.IsNearlyZero() || Direction.IsNearlyZero())
	{
		return false;
	}
	const double CosAngle = FVector::DotProduct(Forward, Direction);
	const double CosLimit = FMath::Cos(FMath::DegreesToRadians(Def.SightHalfAngleDegrees));
	return CosAngle >= CosLimit;
}

bool FNPAIPerception::CanHear(const FNPPerceptionInput& Input, const FNPEnemyArchetypeDef& Def, const FNPWorldConditions& Conditions)
{
	if (Input.NoiseRadius <= 0.0 || Def.HearingRange <= 0.0)
	{
		return false;
	}
	const double Distance = (Input.TargetPosition - Input.ObserverPosition).Size();
	const double EffectiveNoise = Input.NoiseRadius * Conditions.HearingScale;
	return Distance <= FMath::Min(EffectiveNoise, Def.HearingRange * Conditions.HearingScale);
}

ENPAwarenessLevel FNPAIPerception::UpdateAwareness(FNPAwarenessState& State, const FNPPerceptionInput& Input, const FNPEnemyArchetypeDef& Def, const FNPWorldConditions& Conditions, double DeltaSeconds)
{
	if (DeltaSeconds <= 0.0)
	{
		return State.Level;
	}

	const bool bSees = CanSee(Input, Def, Conditions);
	const bool bHears = CanHear(Input, Def, Conditions);

	if (bSees)
	{
		const double Distance = (Input.TargetPosition - Input.ObserverPosition).Size();
		// Closer targets are noticed faster; stealth and darkness slow detection down.
		// (CanSee has already limited the distance to the visibility-scaled range, so the
		// distance term uses the nominal sight range to avoid counting visibility twice.)
		double Rate = 1.5 * (1.0 - 0.7 * FMath::Clamp(Distance / FMath::Max(1.0, Def.SightRange), 0.0, 1.0));
		if (Input.bTargetStealthed)
		{
			Rate *= 0.5;
		}
		Rate *= FMath::Clamp(Conditions.VisibilityScale, 0.25, 1.0);
		State.Meter = FMath::Clamp(State.Meter + Rate * DeltaSeconds, 0.0, 1.0);
		State.LastKnownTargetPosition = Input.TargetPosition;
		State.TimeSinceLastSeen = 0.0;
	}
	else
	{
		State.TimeSinceLastSeen += DeltaSeconds;
		if (bHears)
		{
			// A noise raises suspicion and points the agent at the source, but does not reveal the hero.
			State.Meter = FMath::Clamp(State.Meter + 0.6 * DeltaSeconds, 0.0, 0.95);
			State.LastKnownTargetPosition = Input.TargetPosition;
		}
		else if (State.Level != ENPAwarenessLevel::Alert)
		{
			State.Meter = FMath::Clamp(State.Meter - 0.25 * DeltaSeconds, 0.0, 1.0);
		}
	}

	// Alert is latched: once the hero is fully detected the agent stays alert until it is reset.
	if (State.Meter >= 1.0)
	{
		State.Level = ENPAwarenessLevel::Alert;
	}
	else if (State.Level == ENPAwarenessLevel::Alert)
	{
		// stays Alert
	}
	else if (State.Meter >= 0.4)
	{
		State.Level = ENPAwarenessLevel::Suspicious;
	}
	else
	{
		State.Level = ENPAwarenessLevel::Unaware;
	}
	return State.Level;
}

void FNPAIPerception::ResetAwareness(FNPAwarenessState& State)
{
	State = FNPAwarenessState();
}

// ---------------------------------------------------------------------------------------------------
// Action selection
// ---------------------------------------------------------------------------------------------------

ENPAIAction FNPAIDirector::ChooseAction(const FNPAIDecisionInput& Input, const FNPAIDecisionTuning& Tuning, FNPRandom& Random)
{
	if (Input.bDefeated)
	{
		return ENPAIAction::Defeated;
	}
	if (Input.bStunned)
	{
		return ENPAIAction::Stunned;
	}

	const FNPEnemyArchetypeDef* Def = FindArchetype(Input.Archetype);
	if (Def == nullptr)
	{
		return ENPAIAction::Idle;
	}

	if (Input.Awareness == ENPAwarenessLevel::Unaware)
	{
		return Random.Chance(0.6) ? ENPAIAction::Patrol : ENPAIAction::Idle;
	}
	if (Input.Awareness == ENPAwarenessLevel::Suspicious)
	{
		return ENPAIAction::Investigate;
	}

	// --- Alert ------------------------------------------------------------------------------------
	// The hero has been lost for too long: go back to searching.
	if (!Input.bHasLineOfSight && Input.TimeSinceLastSeen > Tuning.LoseTargetSeconds)
	{
		return ENPAIAction::Investigate;
	}

	// Bosses use their special attacks when one is ready.
	if (Def->bIsBoss && Input.ReadyBossAttackId != 0)
	{
		return ENPAIAction::BossSpecial;
	}

	// Hurt and not too proud to run.
	if (!Def->bIsBoss && Input.HealthFraction < Tuning.RetreatHealthFraction && Random.NextDouble() > Def->Aggression)
	{
		return ENPAIAction::Retreat;
	}

	const double Noise = (Tuning.DecisionNoise > 0.0) ? Random.NextDouble() * Tuning.DecisionNoise : 0.0;

	if (Def->bRanged)
	{
		// Too close: back off instead of shooting point blank.
		if (Input.DistanceToTarget < Def->PreferredRange * 0.35)
		{
			return ENPAIAction::Retreat;
		}
		if (!Input.bHasLineOfSight)
		{
			return ENPAIAction::Chase;
		}
		if (Input.bAttackReady && Input.DistanceToTarget <= Def->AttackRange && (Input.bHasRangedToken || Input.ActiveRangedAttackers < 2))
		{
			return ENPAIAction::RangedAttack;
		}
		// Hold the preferred distance while waiting for a turn.
		return (Input.DistanceToTarget > Def->PreferredRange * 1.3) ? ENPAIAction::Chase : ENPAIAction::Flank;
	}

	// Melee.
	if (!Input.bHasLineOfSight || Input.DistanceToTarget > Def->AttackRange)
	{
		// Airborne heroes cannot be reached by ground melee: keep closing in, but spread out.
		if (Input.bHasLineOfSight && Input.bTargetAirborne && Input.ActiveMeleeAttackers >= 1)
		{
			return ENPAIAction::Flank;
		}
		return ENPAIAction::Chase;
	}

	if (Input.bAttackReady && (Input.bHasMeleeToken || Input.ActiveMeleeAttackers < 2))
	{
		return ENPAIAction::MeleeAttack;
	}

	// In range but waiting for a turn: circle around the hero. A little noise makes agents choose
	// differently so that they do not all move the same way.
	return (Noise > 0.5 * Tuning.DecisionNoise) ? ENPAIAction::Chase : ENPAIAction::Flank;
}

// ---------------------------------------------------------------------------------------------------
// Attack tokens
// ---------------------------------------------------------------------------------------------------

FNPAttackTokenPool::FNPAttackTokenPool(int32 MaxMelee, int32 MaxRanged)
	: MaxMeleeTokens(FMath::Max(0, MaxMelee))
	, MaxRangedTokens(FMath::Max(0, MaxRanged))
{
}

bool FNPAttackTokenPool::TryAcquire(int32 AgentId, bool bRanged, double NowSeconds)
{
	for (const FToken& Token : Tokens)
	{
		if (Token.AgentId == AgentId)
		{
			return true; // already holds one
		}
	}
	if (GetActiveCount(bRanged) >= GetMaxCount(bRanged))
	{
		return false;
	}
	FToken Token;
	Token.AgentId = AgentId;
	Token.bRanged = bRanged;
	Token.AcquiredAt = NowSeconds;
	Tokens.push_back(Token);
	return true;
}

void FNPAttackTokenPool::Release(int32 AgentId)
{
	for (size_t Index = 0; Index < Tokens.size(); ++Index)
	{
		if (Tokens[Index].AgentId == AgentId)
		{
			Tokens.erase(Tokens.begin() + static_cast<std::ptrdiff_t>(Index));
			return;
		}
	}
}

bool FNPAttackTokenPool::HasToken(int32 AgentId) const
{
	for (const FToken& Token : Tokens)
	{
		if (Token.AgentId == AgentId)
		{
			return true;
		}
	}
	return false;
}

bool FNPAttackTokenPool::IsRangedToken(int32 AgentId) const
{
	for (const FToken& Token : Tokens)
	{
		if (Token.AgentId == AgentId)
		{
			return Token.bRanged;
		}
	}
	return false;
}

int32 FNPAttackTokenPool::GetActiveCount(bool bRanged) const
{
	int32 Count = 0;
	for (const FToken& Token : Tokens)
	{
		if (Token.bRanged == bRanged)
		{
			++Count;
		}
	}
	return Count;
}

int32 FNPAttackTokenPool::GetMaxCount(bool bRanged) const
{
	return bRanged ? MaxRangedTokens : MaxMeleeTokens;
}

double FNPAttackTokenPool::GetHeldSeconds(int32 AgentId, double NowSeconds) const
{
	for (const FToken& Token : Tokens)
	{
		if (Token.AgentId == AgentId)
		{
			return FMath::Max(0.0, NowSeconds - Token.AcquiredAt);
		}
	}
	return 0.0;
}

int32 FNPAttackTokenPool::ExpireStale(double NowSeconds, double MaxHoldSeconds)
{
	int32 Released = 0;
	for (size_t Index = 0; Index < Tokens.size();)
	{
		if (NowSeconds - Tokens[Index].AcquiredAt > MaxHoldSeconds)
		{
			Tokens.erase(Tokens.begin() + static_cast<std::ptrdiff_t>(Index));
			++Released;
		}
		else
		{
			++Index;
		}
	}
	return Released;
}

void FNPAttackTokenPool::Reset()
{
	Tokens.clear();
}

// ---------------------------------------------------------------------------------------------------
// Bosses
// ---------------------------------------------------------------------------------------------------

const FNPBossDef* FNPBossModel::Find(ENPBossId BossId)
{
	static const std::vector<FNPBossDef> Bosses = NPAIDirectorPrivate::BuildBosses();
	for (const FNPBossDef& Boss : Bosses)
	{
		if (Boss.BossId == BossId)
		{
			return &Boss;
		}
	}
	return nullptr;
}

const FNPBossAttackDef* FNPBossModel::FindAttack(const FNPBossDef& Boss, int32 AttackId)
{
	for (const FNPBossAttackDef& Attack : Boss.Attacks)
	{
		if (Attack.Id == AttackId)
		{
			return &Attack;
		}
	}
	return nullptr;
}

int32 FNPBossModel::GetPhaseIndex(const FNPBossDef& Boss, double HealthFraction)
{
	if (Boss.Phases.empty())
	{
		return 0;
	}
	const double Health = FMath::Clamp(HealthFraction, 0.0, 1.0);
	int32 Phase = 1;
	for (const FNPBossPhaseDef& Def : Boss.Phases)
	{
		if (Health <= Def.HealthThreshold)
		{
			Phase = Def.PhaseIndex;
		}
	}
	return Phase;
}

std::vector<int32> FNPBossModel::GetAvailableAttacks(const FNPBossDef& Boss, int32 PhaseIndex)
{
	std::vector<int32> Result;
	for (const FNPBossPhaseDef& Phase : Boss.Phases)
	{
		if (Phase.PhaseIndex != PhaseIndex)
		{
			continue;
		}
		for (int32 AttackId : Phase.AttackIds)
		{
			const FNPBossAttackDef* Attack = FindAttack(Boss, AttackId);
			if (Attack != nullptr && Attack->MinPhase <= PhaseIndex)
			{
				Result.push_back(AttackId);
			}
		}
	}
	return Result;
}
