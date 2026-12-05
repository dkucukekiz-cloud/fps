// Hero side of combat: attack input, hit resolution against registered targets, dodge, Spider-Sense
// and slow motion. The rules live in NightPatrolSim (FNPHeroCombat); this component connects them
// to the world.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "Sim/NPCombatModel.h"
#include "Sim/NPProgression.h"

#include "NPCombatComponent.generated.h"

class UNPCombatTargetComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnHeroAttackStarted, int32, AttackId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNPOnHeroAttackHit, AActor*, Target, float, Damage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnHeroDamaged, float, Damage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNPOnHeroDefeated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNPOnSpiderSenseChanged, float, Intensity, bool, bPerfectWindow);

/**
 * Attach to the hero character.
 *  - Attack chains: light (1-4), heavy (5-6), web shots (8-10). The next attack of a chain can be
 *    started during the recovery of the previous one or shortly after it.
 *  - Hit resolution: every tick of the active window, targets in range and inside the arc are hit
 *    once per attack. Ranged attacks hit the single target closest to the aim direction.
 *  - Spider-Sense: reads the threats announced through UNPCombatDirectorSubsystem.
 *  - Slow motion: a perfect dodge dilates time until the slow motion timer runs out.
 */
UCLASS(ClassGroup = (NightPatrol), meta = (BlueprintSpawnableComponent))
class NIGHTPATROLHERO_API UNPCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNPCombatComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Combat")
	FNPCombatTuning Tuning;

	/** Trace channel used to make sure a wall does not block an attack. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Combat")
	TEnumAsByte<ECollisionChannel> LineOfSightChannel = ECC_Visibility;

	/** Time scale during the slow motion of a perfect dodge. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Combat", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float PerfectDodgeTimeScale = 0.35f;

	/** Seconds after an attack ends during which the next attack of the chain still continues it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Combat", meta = (ClampMin = "0.0"))
	double ChainGraceSeconds = 0.6;

	// --- Input ----------------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	bool TryAttack(int32 AttackId);

	/** Light chain (attacks 1-4). In the air: air strike (7). While swinging: swing kick (15). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	bool TryLightAttack();

	/** Heavy chain (attacks 5-6). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	bool TryHeavyAttack();

	/** Web shot chain (attacks 8-10). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	bool TryWebShot();

	/** Finisher (attack 13). Needs a full focus bar. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	bool TryFinisher();

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	bool TryDodge();

	/** An enemy attack lands on the hero now. Returns true when it hit (false when dodged). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	bool ReceiveEnemyAttack(double Damage, bool bRanged, bool bUnblockable, int32 SourceId);

	// --- State ----------------------------------------------------------------------------------

	void SetStats(const FNPHeroStats& InStats);
	void SetAirborne(bool bInAirborne) { State.bAirborne = bInAirborne; }
	void SetSwinging(bool bInSwinging) { bSwinging = bInSwinging; }
	void ResetState();

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	double GetHealth() const { return State.Health; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	double GetMaxHealth() const { return State.MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	double GetFocus() const { return State.Focus; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	double GetMaxFocus() const { return State.MaxFocus; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	int32 GetComboCount() const { return State.ComboCount; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsDodging() const { return State.bDodging; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsDefeated() const { return State.bDefeated; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsAttacking() const { return State.Phase != ENPAttackPhase::None; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	int32 GetCurrentAttackId() const { return State.CurrentAttackId; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	float GetSpiderSenseIntensity() const { return static_cast<float>(Sense.Intensity); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsPerfectDodgeWindow() const { return Sense.bHasThreat && Sense.bPerfectDodgeNow; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsSlowMotionActive() const { return State.SlowMotionTimer > 0.0; }

	const FNPHeroCombatState& GetState() const { return State; }
	const FNPSpiderSenseResult& GetSpiderSense() const { return Sense; }
	const FNPHeroStats& GetStats() const { return Stats; }

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Combat")
	FNPOnHeroAttackStarted OnAttackStarted;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Combat")
	FNPOnHeroAttackHit OnAttackHit;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Combat")
	FNPOnHeroDamaged OnDamaged;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Combat")
	FNPOnHeroDefeated OnDefeated;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Combat")
	FNPOnSpiderSenseChanged OnSpiderSenseChanged;

private:
	void ResolveActiveAttack();
	bool ApplyHitTo(UNPCombatTargetComponent* Target, const FNPAttackDef& Attack);
	bool WasHitThisAttack(const UNPCombatTargetComponent* Target) const;
	int32 GetNextChainAttack(int32 FirstId, int32 LastId) const;
	void UpdateSpiderSense();
	void UpdateSlowMotion();
	bool HasLineOfSight(const FVector& From, const FVector& To, const AActor* Ignore) const;

	FNPHeroCombatState State;
	FNPHeroStats Stats;
	FNPSpiderSenseResult Sense;

	TArray<TWeakObjectPtr<UNPCombatTargetComponent>> HitTargetsThisAttack;
	bool bHitRegistered = false;
	int32 LastAttackId = 0;
	double ChainGraceTimer = 0.0;
	bool bSwinging = false;
	bool bSlowMotionApplied = false;
};
