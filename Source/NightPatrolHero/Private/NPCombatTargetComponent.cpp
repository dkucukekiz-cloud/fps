// Enemy side of combat. See NPCombatTargetComponent.h.

#include "NPCombatTargetComponent.h"
#include "NPCombatDirector.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UNPCombatTargetComponent::UNPCombatTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void UNPCombatTargetComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this))
	{
		Director->RegisterTarget(this);
	}
}

void UNPCombatTargetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this))
	{
		Director->UnregisterTarget(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UNPCombatTargetComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	FNPHeroCombat::TickEnemyVitals(Vitals, static_cast<double>(DeltaTime));
}

void UNPCombatTargetComponent::InitializeVitals(double MaxHealth, double MaxStagger, double StaggerResistance)
{
	FNPHeroCombat::InitEnemyVitals(Vitals, MaxHealth, MaxStagger, StaggerResistance);
}

bool UNPCombatTargetComponent::ReceiveHeroAttack(const FNPAttackDef& Attack, const FNPHeroCombatState& HeroState, const FNPCombatTuning& InTuning, const FNPHeroStats& Stats, FNPHitResult& OutResult)
{
	OutResult = FNPHitResult();
	if (Vitals.bDefeated)
	{
		return false;
	}

	bool bStealthHit = false;
	const double Damage = FNPHeroCombat::ComputeDamage(HeroState, InTuning, Stats, Attack, Vitals, &bStealthHit);
	const bool bWasStunned = FNPHeroCombat::IsStunned(Vitals);
	FNPHeroCombat::ApplyDamageToEnemy(Vitals, Damage, Attack.StaggerDamage, InTuning, OutResult);
	OutResult.bWasStealthHit = bStealthHit;

	OnDamaged.Broadcast(static_cast<float>(OutResult.DamageDealt));
	if (OutResult.bTargetStunned && !bWasStunned)
	{
		OnStunned.Broadcast();
	}
	if (OutResult.bTargetDefeated)
	{
		OnDefeated.Broadcast();
	}
	return true;
}

void UNPCombatTargetComponent::ApplyScriptedDamage(double Damage, double StaggerDamage)
{
	if (Vitals.bDefeated)
	{
		return;
	}
	FNPHitResult Result;
	FNPHeroCombat::ApplyDamageToEnemy(Vitals, Damage, StaggerDamage, Tuning, Result);
	if (Result.DamageDealt > 0.0)
	{
		OnDamaged.Broadcast(static_cast<float>(Result.DamageDealt));
	}
	if (Result.bTargetStunned)
	{
		OnStunned.Broadcast();
	}
	if (Result.bTargetDefeated)
	{
		OnDefeated.Broadcast();
	}
}

void UNPCombatTargetComponent::RestoreFullHealth()
{
	Vitals.Health = Vitals.MaxHealth;
	Vitals.Stagger = 0.0;
	Vitals.StunTimer = 0.0;
	Vitals.bDefeated = false;
}

FVector UNPCombatTargetComponent::GetTargetLocation() const
{
	const AActor* Owner = GetOwner();
	return (Owner != nullptr) ? (Owner->GetActorLocation() + TargetOffset) : TargetOffset;
}
