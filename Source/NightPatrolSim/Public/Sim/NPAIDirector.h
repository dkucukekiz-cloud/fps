// Enemy AI rules: archetypes, perception and awareness, action selection, attack tokens and the
// boss phase models. No world access: line of sight and positions are supplied by the game layer,
// this module turns them into decisions and numbers. Behaviour Trees in the game layer execute
// the chosen action.

#pragma once

#include "CoreMinimal.h"
#include <string>
#include <vector>

#include "Sim/NPMissionGraph.h"
#include "Sim/NPRandom.h"
#include "Sim/NPTimeWeather.h"

#include "NPAIDirector.generated.h"

UENUM(BlueprintType)
enum class ENPEnemyArchetype : uint8
{
	Thug UMETA(DisplayName = "Thug"),
	Gunner UMETA(DisplayName = "Gunner"),
	Shield UMETA(DisplayName = "Shield"),
	Brute UMETA(DisplayName = "Brute"),
	Drone UMETA(DisplayName = "Drone"),
	Sniper UMETA(DisplayName = "Sniper"),
	BossKaya UMETA(DisplayName = "Boss: Kaya"),
	BossKiska UMETA(DisplayName = "Boss: Kiska"),
	BossAkbaba UMETA(DisplayName = "Boss: Akbaba"),
	BossGolge UMETA(DisplayName = "Boss: Golge"),
	BossMimar UMETA(DisplayName = "Boss: Mimar")
};

UENUM(BlueprintType)
enum class ENPAwarenessLevel : uint8
{
	Unaware UMETA(DisplayName = "Unaware"),
	Suspicious UMETA(DisplayName = "Suspicious"),
	Alert UMETA(DisplayName = "Alert")
};

UENUM(BlueprintType)
enum class ENPAIAction : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	Patrol UMETA(DisplayName = "Patrol"),
	Investigate UMETA(DisplayName = "Investigate"),
	Chase UMETA(DisplayName = "Chase"),
	MeleeAttack UMETA(DisplayName = "Melee Attack"),
	RangedAttack UMETA(DisplayName = "Ranged Attack"),
	Flank UMETA(DisplayName = "Flank"),
	Retreat UMETA(DisplayName = "Retreat"),
	Stunned UMETA(DisplayName = "Stunned"),
	Defeated UMETA(DisplayName = "Defeated"),
	BossSpecial UMETA(DisplayName = "Boss Special")
};

/** Static numbers of one enemy archetype. Distances in cm, speeds in cm/s, times in seconds. */
struct FNPEnemyArchetypeDef
{
	ENPEnemyArchetype Type = ENPEnemyArchetype::Thug;
	std::string Code;
	double MaxHealth = 60.0;
	double MaxStagger = 40.0;
	double StaggerResistance = 0.0;
	double MoveSpeed = 420.0;
	double AttackRange = 180.0;
	double PreferredRange = 140.0;
	double SightRange = 3500.0;
	double SightHalfAngleDegrees = 60.0;
	double HearingRange = 1500.0;
	double AttackDamage = 8.0;
	double AttackInterval = 1.6;
	/** 0 = cowardly, 1 = never retreats. */
	double Aggression = 0.6;
	bool bRanged = false;
	bool bFlies = false;
	bool bIsBoss = false;
};

/** What one agent knows about the hero. */
struct FNPAwarenessState
{
	double Meter = 0.0;
	ENPAwarenessLevel Level = ENPAwarenessLevel::Unaware;
	FVector LastKnownTargetPosition = FVector::ZeroVector;
	double TimeSinceLastSeen = 0.0;
};

struct FNPPerceptionInput
{
	FVector ObserverPosition = FVector::ZeroVector;
	FVector ObserverForward = FVector::ForwardVector;
	FVector TargetPosition = FVector::ZeroVector;
	/** Result of the engine line trace. */
	bool bLineOfSight = false;
	/** Hero is crouching / on the ceiling / otherwise hard to notice. */
	bool bTargetStealthed = false;
	/** Loud event this frame (landing, fight). 0 = none. */
	double NoiseRadius = 0.0;
};

class NIGHTPATROLSIM_API FNPAIPerception
{
public:
	/** True when the target is inside the sight cone and range for the given conditions. */
	static bool CanSee(const FNPPerceptionInput& Input, const FNPEnemyArchetypeDef& Def, const FNPWorldConditions& Conditions);

	/** True when a noise of NoiseRadius at the target position reaches the observer. */
	static bool CanHear(const FNPPerceptionInput& Input, const FNPEnemyArchetypeDef& Def, const FNPWorldConditions& Conditions);

	/** Advances the awareness meter. Returns the new level. */
	static ENPAwarenessLevel UpdateAwareness(FNPAwarenessState& State, const FNPPerceptionInput& Input, const FNPEnemyArchetypeDef& Def, const FNPWorldConditions& Conditions, double DeltaSeconds);

	/** Drops back to unaware (after losing the hero for long enough, or on reset). */
	static void ResetAwareness(FNPAwarenessState& State);
};

/** Everything the action selection needs. Filled in by the AI controller every decision tick. */
struct FNPAIDecisionInput
{
	ENPEnemyArchetype Archetype = ENPEnemyArchetype::Thug;
	ENPAwarenessLevel Awareness = ENPAwarenessLevel::Unaware;
	double DistanceToTarget = 0.0;
	bool bHasLineOfSight = false;
	bool bTargetAirborne = false;
	double HealthFraction = 1.0;
	bool bStunned = false;
	bool bDefeated = false;
	bool bAttackReady = false;
	bool bHasMeleeToken = false;
	bool bHasRangedToken = false;
	int32 ActiveMeleeAttackers = 0;
	int32 ActiveRangedAttackers = 0;
	double TimeSinceLastSeen = 0.0;
	/** Boss only: id of a special attack that is ready (0 = none). */
	int32 ReadyBossAttackId = 0;
};

USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPAIDecisionTuning
{
	GENERATED_BODY()

	/** Random weight added to every score so that identical agents do not act in lockstep. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI", meta = (ClampMin = "0.0"))
	double DecisionNoise = 0.15;

	/** Health fraction below which a non-boss agent may retreat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	double RetreatHealthFraction = 0.2;

	/** Seconds without seeing the hero after which an alerted agent gives up the chase. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI", meta = (ClampMin = "1.0"))
	double LoseTargetSeconds = 12.0;
};

class NIGHTPATROLSIM_API FNPAIDirector
{
public:
	static const std::vector<FNPEnemyArchetypeDef>& GetArchetypes();
	static const FNPEnemyArchetypeDef* FindArchetype(ENPEnemyArchetype Type);
	/** Boss archetype for a story boss id (None -> nullptr). */
	static const FNPEnemyArchetypeDef* FindBossArchetype(ENPBossId BossId);

	/** Chooses the next action. Deterministic for a given input and random stream. */
	static ENPAIAction ChooseAction(const FNPAIDecisionInput& Input, const FNPAIDecisionTuning& Tuning, FNPRandom& Random);
};

/** Limits how many enemies may attack at the same time (the classic "attack token" pattern). */
class NIGHTPATROLSIM_API FNPAttackTokenPool
{
public:
	FNPAttackTokenPool(int32 MaxMelee = 2, int32 MaxRanged = 2);

	bool TryAcquire(int32 AgentId, bool bRanged, double NowSeconds);
	void Release(int32 AgentId);
	bool HasToken(int32 AgentId) const;
	bool IsRangedToken(int32 AgentId) const;
	int32 GetActiveCount(bool bRanged) const;
	int32 GetMaxCount(bool bRanged) const;
	double GetHeldSeconds(int32 AgentId, double NowSeconds) const;
	/** Releases tokens that have been held longer than MaxHoldSeconds. Returns how many were released. */
	int32 ExpireStale(double NowSeconds, double MaxHoldSeconds);
	void Reset();

private:
	struct FToken
	{
		int32 AgentId = 0;
		bool bRanged = false;
		double AcquiredAt = 0.0;
	};

	int32 MaxMeleeTokens = 2;
	int32 MaxRangedTokens = 2;
	std::vector<FToken> Tokens;
};

// --- Bosses ----------------------------------------------------------------------------------------

struct FNPBossAttackDef
{
	int32 Id = 0;
	std::string Code;
	std::string Name;
	double Damage = 0.0;
	double Range = 0.0;
	double CooldownSeconds = 0.0;
	bool bUnblockable = false;
	bool bRanged = false;
	bool bAreaEffect = false;
	/** First phase (1-based) in which the attack is available. */
	int32 MinPhase = 1;
};

struct FNPBossPhaseDef
{
	int32 PhaseIndex = 1;
	/** The boss enters this phase when its health fraction drops to or below this value. */
	double HealthThreshold = 1.0;
	std::vector<int32> AttackIds;
	double SpeedScale = 1.0;
	double CooldownScale = 1.0;
	std::string Description;
};

struct FNPBossDef
{
	ENPBossId BossId = ENPBossId::None;
	ENPEnemyArchetype Archetype = ENPEnemyArchetype::Thug;
	std::string Code;
	std::string Name;
	std::vector<FNPBossAttackDef> Attacks;
	std::vector<FNPBossPhaseDef> Phases;
};

class NIGHTPATROLSIM_API FNPBossModel
{
public:
	static const FNPBossDef* Find(ENPBossId BossId);
	static const FNPBossAttackDef* FindAttack(const FNPBossDef& Boss, int32 AttackId);
	/** 1-based phase index for a health fraction. */
	static int32 GetPhaseIndex(const FNPBossDef& Boss, double HealthFraction);
	/** Attacks available in a phase. */
	static std::vector<int32> GetAvailableAttacks(const FNPBossDef& Boss, int32 PhaseIndex);
};
