// Enemy character. See NPEnemyCharacter.h.

#include "NPEnemyCharacter.h"
#include "NPCombatTargetComponent.h"
#include "NPEnemyAIController.h"
#include "NPMissionSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NightPatrol.h"

ANPEnemyCharacter::ANPEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	CombatTarget = CreateDefaultSubobject<UNPCombatTargetComponent>(TEXT("CombatTarget"));

	AIControllerClass = ANPEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = false; // the AI controller turns the actor itself
	}
}

void ANPEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	BossDef = (BossId != ENPBossId::None) ? FNPBossModel::Find(BossId) : nullptr;
	ArchetypeDef = (BossDef != nullptr) ? FNPAIDirector::FindArchetype(BossDef->Archetype) : FNPAIDirector::FindArchetype(Archetype);
	if (ArchetypeDef == nullptr)
	{
		ArchetypeDef = FNPAIDirector::FindArchetype(ENPEnemyArchetype::Thug);
	}

	if (ArchetypeDef != nullptr)
	{
		CombatTarget->InitializeVitals(ArchetypeDef->MaxHealth, ArchetypeDef->MaxStagger, ArchetypeDef->StaggerResistance);
		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->MaxWalkSpeed = static_cast<float>(ArchetypeDef->MoveSpeed);
		}
	}
	CombatTarget->OnStunned.AddDynamic(this, &ANPEnemyCharacter::HandleStunned);
	CombatTarget->OnDefeated.AddDynamic(this, &ANPEnemyCharacter::HandleDefeated);
}

void ANPEnemyCharacter::HandleStunned()
{
	// The AI controller reads CombatTarget->IsStunned() every tick and stops acting.
}

void ANPEnemyCharacter::HandleDefeated()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	if (USkeletalMeshComponent* Mesh = GetMesh())
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// Story progress.
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNPMissionSubsystem* Missions = GameInstance->GetSubsystem<UNPMissionSubsystem>())
		{
			Missions->ReportEvent(IsBoss() ? ENPObjectiveKind::DefeatBoss : ENPObjectiveKind::DefeatEnemies);
		}
	}

	SetLifeSpan(DestroyDelaySeconds);
}
