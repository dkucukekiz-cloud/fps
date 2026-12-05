// Combat rules: hero attacks and combos, dodging, Spider-Sense threat evaluation, focus and
// finishers, enemy health / stagger / stun.
// Pure rules with no world access: the game layer decides who is in range and in the arc, this
// module decides what the numbers do.

#pragma once

#include "CoreMinimal.h"
#include <string>
#include <vector>

#include "Sim/NPProgression.h"

#include "NPCombatModel.generated.h"

UENUM(BlueprintType)
enum class ENPAttackPhase : uint8
{
	None UMETA(DisplayName = "None"),
	Startup UMETA(DisplayName = "Startup"),
	Active UMETA(DisplayName = "Active"),
	Recovery UMETA(DisplayName = "Recovery")
};

/** One hero attack. Times are in seconds, distances in cm. */
struct FNPAttackDef
{
	int32 Id = 0;
	std::string Code;
	double Damage = 0.0;
	double StaggerDamage = 0.0;
	double Range = 0.0;
	/** Full width of the hit arc (degrees). */
	double ArcDegrees = 0.0;
	double StartupSeconds = 0.0;
	double ActiveSeconds = 0.0;
	double RecoverySeconds = 0.0;
	double FocusGain = 0.0;
	double FocusCost = 0.0;
	double KnockbackSpeed = 0.0;
	bool bRanged = false;
	bool bIsFinisher = false;
	bool bIsAirAttack = false;
	bool bPullsTarget = false;
	bool bUnblockable = false;
	/** Attack the combo continues with (0 = the chain ends). */
	int32 NextComboAttackId = 0;
};

/** Tuning of the hero's combat rules. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPCombatTuning
{
	GENERATED_BODY()

	/** Seconds without a hit before the combo counter resets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo", meta = (ClampMin = "0.1"))
	double ComboTimeoutSeconds = 2.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo", meta = (ClampMin = "1"))
	int32 MaxComboCount = 30;

	/** Extra damage fraction per combo hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo", meta = (ClampMin = "0.0"))
	double ComboDamageBonusPerHit = 0.02;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo", meta = (ClampMin = "0.0"))
	double MaxComboDamageBonus = 0.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.05"))
	double DodgeDurationSeconds = 0.45;

	/** Part of the dodge during which attacks miss. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.0"))
	double DodgeInvulnerableSeconds = 0.30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.0"))
	double DodgeCooldownSeconds = 0.25;

	/** A dodge started this long before the impact (or later) is a perfect dodge. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.0"))
	double PerfectDodgeWindowSeconds = 0.25;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.0"))
	double PerfectDodgeSlowMotionSeconds = 1.2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.0"))
	double PerfectDodgeFocusGain = 25.0;

	/** How long before an impact the Spider-Sense starts to react. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense", meta = (ClampMin = "0.1"))
	double ThreatNoticeSeconds = 1.2;

	/** Invulnerability after taking a hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (ClampMin = "0.0"))
	double HitInvulnerabilitySeconds = 0.35;

	/** Damage multiplier against a stunned enemy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (ClampMin = "1.0"))
	double StunnedDamageMultiplier = 1.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy", meta = (ClampMin = "0.1"))
	double StunSeconds = 3.0;

	/** Seconds without damage before health regeneration starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (ClampMin = "0.0"))
	double HealthRegenDelaySeconds = 5.0;
};

/** Runtime combat state of the hero. */
struct FNPHeroCombatState
{
	double Health = 100.0;
	double MaxHealth = 100.0;
	double Focus = 0.0;
	double MaxFocus = 100.0;

	int32 ComboCount = 0;
	double ComboTimer = 0.0;

	int32 CurrentAttackId = 0;
	ENPAttackPhase Phase = ENPAttackPhase::None;
	double PhaseTime = 0.0;

	bool bDodging = false;
	double DodgeTime = 0.0;
	double DodgeCooldown = 0.0;

	double SlowMotionTimer = 0.0;
	double InvulnerableTimer = 0.0;
	double TimeSinceLastDamage = 0.0;

	bool bAirborne = false;
	/** True while no enemy is aware of the hero. */
	bool bUndetected = false;
	bool bDefeated = false;
};

/** Health / stagger / stun of one enemy. */
struct FNPEnemyVitals
{
	double Health = 60.0;
	double MaxHealth = 60.0;
	double Stagger = 0.0;
	double MaxStagger = 40.0;
	/** Fraction of stagger damage ignored (0..1). Brutes and bosses resist. */
	double StaggerResistance = 0.0;
	double StunTimer = 0.0;
	bool bDefeated = false;
};

/** Outcome of a hero attack against one enemy. */
struct FNPHitResult
{
	double DamageDealt = 0.0;
	double StaggerDealt = 0.0;
	bool bTargetDefeated = false;
	bool bTargetStunned = false;
	bool bWasStealthHit = false;
};

/** An attack that is about to hit the hero. */
struct FNPIncomingAttack
{
	double Damage = 0.0;
	/** Seconds until the attack lands. Negative or zero = lands now. */
	double TimeToImpact = 0.0;
	bool bRanged = false;
	bool bUnblockable = false;
	/** Id of the attacker (for UI and token bookkeeping). */
	int32 SourceId = 0;
};

/** What the Spider-Sense reports. */
struct FNPSpiderSenseResult
{
	bool bHasThreat = false;
	/** 0 = barely noticeable, 1 = imminent. */
	double Intensity = 0.0;
	double TimeToImpact = 0.0;
	bool bPerfectDodgeNow = false;
	bool bRanged = false;
	bool bUnblockable = false;
	int32 SourceId = 0;
};

struct FNPIncomingHitResult
{
	bool bDodged = false;
	bool bPerfectDodge = false;
	double DamageTaken = 0.0;
	bool bHeroDefeated = false;
};

class NIGHTPATROLSIM_API FNPHeroCombat
{
public:
	static const std::vector<FNPAttackDef>& GetAttackCatalog();
	static const FNPAttackDef* FindAttack(int32 AttackId);

	/** Starts an attack. Allowed from the idle state and during recovery (combo chaining). */
	static bool StartAttack(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, int32 AttackId);

	/** Advances timers and attack phases. */
	static void Tick(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, double DeltaSeconds);

	/** True while the current attack can hit. */
	static bool IsAttackActive(const FNPHeroCombatState& State);

	/** Seconds until the current attack's active window begins (0 when it already has). */
	static double GetTimeUntilActive(const FNPHeroCombatState& State, const FNPAttackDef& Attack);

	/** Damage multiplier from the current combo count. */
	static double GetComboDamageMultiplier(const FNPHeroCombatState& State, const FNPCombatTuning& Tuning);

	/**
	 * Applies the hero's current attack to one enemy. The caller has already checked range, arc and
	 * line of sight. Returns false when the attack cannot hit (wrong phase, enemy already defeated).
	 */
	static bool ApplyAttack(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, FNPEnemyVitals& Enemy, FNPHitResult& OutResult);

	/**
	 * Books one landed attack on the hero: combo counter, combo timer, focus gain and the finisher
	 * heal. Call once per attack that connects, even when it hits several enemies at once.
	 */
	static void RegisterHit(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const FNPAttackDef& Attack);

	/** Damage of an attack against a target, without applying it. */
	static double ComputeDamage(const FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const FNPAttackDef& Attack, const FNPEnemyVitals& Enemy, bool* OutStealthHit = nullptr);

	/** Picks the most urgent threat. */
	static FNPSpiderSenseResult EvaluateThreats(const FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const std::vector<FNPIncomingAttack>& Threats);

	/** Starts a dodge. A dodge inside the perfect window grants slow motion and focus. */
	static bool StartDodge(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const FNPSpiderSenseResult& Sense);

	/** Resolves an enemy attack against the hero. */
	static FNPIncomingHitResult ReceiveAttack(FNPHeroCombatState& State, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, const FNPIncomingAttack& Attack);

	/** True when a finisher can be started right now. */
	static bool CanUseFinisher(const FNPHeroCombatState& State, const FNPHeroStats& Stats);

	/** Health restored by a finisher or a takedown (fraction of max health). */
	static double GetFinisherHealAmount(const FNPHeroStats& Stats);

	// --- Enemy vitals ---------------------------------------------------------------------------

	static void InitEnemyVitals(FNPEnemyVitals& Vitals, double MaxHealth, double MaxStagger, double StaggerResistance);
	static void ApplyDamageToEnemy(FNPEnemyVitals& Vitals, double Damage, double StaggerDamage, const FNPCombatTuning& Tuning, FNPHitResult& OutResult);
	static void TickEnemyVitals(FNPEnemyVitals& Vitals, double DeltaSeconds);
	static bool IsStunned(const FNPEnemyVitals& Vitals);
};
