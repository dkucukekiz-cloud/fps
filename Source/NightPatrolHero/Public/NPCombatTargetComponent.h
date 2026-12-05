// Enemy side of combat: health, stagger and stun, driven by the hero's attack model (FNPHeroCombat).
// Any actor that can be hit by the hero owns one of these components.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sim/NPCombatModel.h"

#include "NPCombatTargetComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnTargetDamaged, float, Damage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNPOnTargetStunned);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNPOnTargetDefeated);

/**
 * Holds the vitals of one combat target and applies the hero's attacks to them.
 * The rules live in NightPatrolSim (FNPHeroCombat); this component only connects them to an actor
 * and broadcasts events for animation, AI and missions.
 */
UCLASS(ClassGroup = (NightPatrol), meta = (BlueprintSpawnableComponent))
class NIGHTPATROLHERO_API UNPCombatTargetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNPCombatTargetComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	void InitializeVitals(double MaxHealth, double MaxStagger, double StaggerResistance);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	double GetHealth() const { return Vitals.Health; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	double GetMaxHealth() const { return Vitals.MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	double GetHealthFraction() const { return (Vitals.MaxHealth > 0.0) ? Vitals.Health / Vitals.MaxHealth : 0.0; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	double GetStaggerFraction() const { return (Vitals.MaxStagger > 0.0) ? Vitals.Stagger / Vitals.MaxStagger : 0.0; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsDefeated() const { return Vitals.bDefeated; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsStunned() const { return FNPHeroCombat::IsStunned(Vitals); }

	/**
	 * Applies one hero attack. The hero component has already checked range, arc and line of sight.
	 * Returns true when the attack landed. Does not book the hit on the hero (see RegisterHit).
	 */
	bool ReceiveHeroAttack(const FNPAttackDef& Attack, const FNPHeroCombatState& HeroState, const FNPCombatTuning& Tuning, const FNPHeroStats& Stats, FNPHitResult& OutResult);

	/** Damage that does not come from the hero's attack model (scripted events, environment). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	void ApplyScriptedDamage(double Damage, double StaggerDamage);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	void RestoreFullHealth();

	/** World position used for range and arc tests (the owner's location). */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	FVector GetTargetLocation() const;

	/** Point the hero's attacks aim at. Defaults to the owner location; override for large targets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Combat")
	FVector TargetOffset = FVector::ZeroVector;

	/** Tuning used for stun duration and scripted damage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Combat")
	FNPCombatTuning Tuning;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Combat")
	FNPOnTargetDamaged OnDamaged;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Combat")
	FNPOnTargetStunned OnStunned;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Combat")
	FNPOnTargetDefeated OnDefeated;

	const FNPEnemyVitals& GetVitals() const { return Vitals; }

private:
	FNPEnemyVitals Vitals;
};
