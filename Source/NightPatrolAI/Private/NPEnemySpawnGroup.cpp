// Enemy spawn group. See NPEnemySpawnGroup.h.

#include "NPEnemySpawnGroup.h"
#include "NPCombatTargetComponent.h"
#include "NPEnemyCharacter.h"
#include "Engine/World.h"

ANPEnemySpawnGroup::ANPEnemySpawnGroup()
{
	PrimaryActorTick.bCanEverTick = false;
	Members.Add(ENPEnemyArchetype::Thug);
	Members.Add(ENPEnemyArchetype::Thug);
	Members.Add(ENPEnemyArchetype::Gunner);
}

void ANPEnemySpawnGroup::BeginPlay()
{
	Super::BeginPlay();
	if (bSpawnOnBeginPlay)
	{
		SpawnGroup();
	}
}

TArray<ANPEnemyCharacter*> ANPEnemySpawnGroup::SpawnGroup()
{
	TArray<ANPEnemyCharacter*> Result;
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return Result;
	}

	const FVector Center = GetActorLocation();
	const int32 Count = Members.Num();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const double Angle = (Count > 0) ? (6.283185307179586 * Index / Count) : 0.0;
		const FVector Location = Center + FVector(FMath::Cos(Angle) * RingRadius, FMath::Sin(Angle) * RingRadius, 100.0);
		const FTransform SpawnTransform(GetActorRotation(), Location);

		// Deferred spawn: the archetype is set before BeginPlay initialises the vitals.
		ANPEnemyCharacter* Enemy = World->SpawnActorDeferred<ANPEnemyCharacter>(
			ANPEnemyCharacter::StaticClass(), SpawnTransform, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
		if (Enemy == nullptr)
		{
			continue;
		}
		Enemy->Archetype = Members[Index];
		Enemy->FinishSpawning(SpawnTransform);

		Result.Add(Enemy);
		Spawned.Add(Enemy);
	}
	return Result;
}

int32 ANPEnemySpawnGroup::GetAliveCount() const
{
	int32 Alive = 0;
	for (const TWeakObjectPtr<ANPEnemyCharacter>& WeakEnemy : Spawned)
	{
		if (const ANPEnemyCharacter* Enemy = WeakEnemy.Get())
		{
			if (Enemy->CombatTarget != nullptr && !Enemy->CombatTarget->IsDefeated())
			{
				++Alive;
			}
		}
	}
	return Alive;
}

bool ANPEnemySpawnGroup::IsCleared() const
{
	return !Spawned.IsEmpty() && GetAliveCount() == 0;
}
