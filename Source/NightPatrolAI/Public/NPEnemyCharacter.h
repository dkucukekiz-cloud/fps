// Enemy character: an archetype with combat vitals, possessed by ANPEnemyAIController.
// Visual meshes and animation blueprints are assigned later in Content/.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Sim/NPAIDirector.h"
#include "Sim/NPMissionGraph.h"

#include "NPEnemyCharacter.generated.h"

class UNPCombatTargetComponent;

UCLASS()
class NIGHTPATROLAI_API ANPEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANPEnemyCharacter();

	virtual void BeginPlay() override;

	/** Regular enemy type. Ignored when BossId is not None. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Enemy")
	ENPEnemyArchetype Archetype = ENPEnemyArchetype::Thug;

	/** Set for the five story bosses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Enemy")
	ENPBossId BossId = ENPBossId::None;

	/** Seconds between the defeat and the removal of the actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Enemy", meta = (ClampMin = "0.0"))
	float DestroyDelaySeconds = 4.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightPatrol|Enemy")
	TObjectPtr<UNPCombatTargetComponent> CombatTarget;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Enemy")
	ENPEnemyArchetype GetArchetype() const { return Archetype; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Enemy")
	ENPBossId GetBossId() const { return BossId; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Enemy")
	bool IsBoss() const { return BossId != ENPBossId::None; }

	/** Static numbers of this enemy. Never null after BeginPlay. */
	const FNPEnemyArchetypeDef* GetArchetypeDef() const { return ArchetypeDef; }

	/** Static boss definition, or null for regular enemies. */
	const FNPBossDef* GetBossDef() const { return BossDef; }

	UFUNCTION()
	void HandleStunned();

	UFUNCTION()
	void HandleDefeated();

private:
	const FNPEnemyArchetypeDef* ArchetypeDef = nullptr;
	const FNPBossDef* BossDef = nullptr;
};
