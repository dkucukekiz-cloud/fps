// AI controller of an enemy: perception, awareness, action choice, movement and attacks.
// The decision rules live in NightPatrolSim (FNPAIPerception, FNPAIDirector, FNPBossModel). This
// controller feeds them the world state and carries out the chosen action with direct steering
// (no navigation mesh is required; path finding around buildings is added later).

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Sim/NPAIDirector.h"
#include "Sim/NPCombatModel.h"
#include "Sim/NPRandom.h"

#include "NPEnemyAIController.generated.h"

class ANPEnemyCharacter;
class UNPCombatComponent;

UCLASS()
class NIGHTPATROLAI_API ANPEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	ANPEnemyAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|AI")
	FNPAIDecisionTuning DecisionTuning;

	/** Seconds between the start of an attack and its impact. The hero's Spider-Sense sees this window. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|AI", meta = (ClampMin = "0.05"))
	float AttackWindupSeconds = 0.6f;

	/** Seconds between two decisions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|AI", meta = (ClampMin = "0.02"))
	float ThinkIntervalSeconds = 0.1f;

	/** Patrol points are chosen within this radius of the place where the enemy was spawned (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|AI", meta = (ClampMin = "0.0"))
	float PatrolRadius = 1500.0f;

	/** Beyond this distance a hero who is not yet detected does not make noise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|AI", meta = (ClampMin = "0.0"))
	float StealthDistance = 1200.0f;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|AI")
	ENPAIAction GetCurrentAction() const { return Action; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|AI")
	ENPAwarenessLevel GetAwarenessLevel() const { return Awareness.Level; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|AI")
	bool IsAttackPending() const { return bAttackPending; }

private:
	void UpdatePerception(float DeltaSeconds);
	void Decide();
	void ExecuteAction(float DeltaSeconds);
	void StartAttack(int32 BossAttackId);
	void UpdateAttack(float DeltaSeconds);
	void CancelAttack();
	void MoveTowards(const FVector& Destination, float SpeedScale = 1.0f);
	void StopMoving();
	bool HasLineOfSightTo(const FVector& TargetLocation, const AActor* TargetActor) const;
	int32 PickReadyBossAttack() const;
	UNPCombatComponent* FindHeroCombat() const;

	UPROPERTY(Transient)
	TObjectPtr<ANPEnemyCharacter> Enemy;

	FNPAwarenessState Awareness;
	FNPRandom Random;
	ENPAIAction Action = ENPAIAction::Idle;

	int32 AgentId = 0;
	float ThinkTimer = 0.0f;
	float AttackCooldown = 0.0f;
	float PatrolTimer = 0.0f;
	FVector SpawnLocation = FVector::ZeroVector;
	FVector PatrolDestination = FVector::ZeroVector;
	FVector CachedHeroLocation = FVector::ZeroVector;
	float CachedDistanceToHero = 0.0f;
	bool bCachedLineOfSight = false;
	bool bCachedHeroAirborne = false;
	bool bCachedHeroStealthed = false;

	bool bAttackPending = false;
	float AttackWindupTimer = 0.0f;
	FNPIncomingAttack PendingAttack;

	/** Last time each boss attack was used (world seconds), keyed by attack id. */
	TMap<int32, double> BossAttackLastUsed;
};
