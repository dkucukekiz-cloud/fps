// Spawns a group of enemies around the actor. Used by missions and side activities.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Sim/NPAIDirector.h"

#include "NPEnemySpawnGroup.generated.h"

class ANPEnemyCharacter;

UCLASS()
class NIGHTPATROLAI_API ANPEnemySpawnGroup : public AActor
{
	GENERATED_BODY()

public:
	ANPEnemySpawnGroup();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Spawn")
	TArray<ENPEnemyArchetype> Members;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Spawn")
	bool bSpawnOnBeginPlay = true;

	/** Radius of the ring the members are placed on (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Spawn", meta = (ClampMin = "0.0"))
	float RingRadius = 300.0f;

	/** Number of members still alive. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Spawn")
	int32 GetAliveCount() const;

	/** True once every member has been defeated. */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Spawn")
	bool IsCleared() const;

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Spawn")
	TArray<ANPEnemyCharacter*> SpawnGroup();

private:
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<ANPEnemyCharacter>> Spawned;
};
