// Hero side of combat. See NPCombatComponent.h.

#include "NPCombatComponent.h"
#include "NPCombatDirector.h"
#include "NPCombatTargetComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

#include <vector>

UNPCombatComponent::UNPCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UNPCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetState();
}

void UNPCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Never leave the game in slow motion.
	if (bSlowMotionApplied && GetWorld() != nullptr)
	{
		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
		bSlowMotionApplied = false;
	}
	Super::EndPlay(EndPlayReason);
}

void UNPCombatComponent::ResetState()
{
	State = FNPHeroCombatState();
	State.MaxHealth = Stats.MaxHealth;
	State.Health = Stats.MaxHealth;
	State.MaxFocus = Stats.FocusMax;
	Sense = FNPSpiderSenseResult();
	HitTargetsThisAttack.Reset();
	bHitRegistered = false;
	LastAttackId = 0;
	ChainGraceTimer = 0.0;
}

void UNPCombatComponent::SetStats(const FNPHeroStats& InStats)
{
	const double HealthFraction = (State.MaxHealth > 0.0) ? State.Health / State.MaxHealth : 1.0;
	const double FocusFraction = (State.MaxFocus > 0.0) ? State.Focus / State.MaxFocus : 0.0;
	Stats = InStats;
	State.MaxHealth = Stats.MaxHealth;
	State.MaxFocus = Stats.FocusMax;
	if (!State.bDefeated)
	{
		State.Health = FMath::Clamp(HealthFraction * Stats.MaxHealth, 1.0, Stats.MaxHealth);
	}
	State.Focus = FMath::Clamp(FocusFraction * Stats.FocusMax, 0.0, Stats.FocusMax);
}

void UNPCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (const UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this))
	{
		State.bUndetected = Director->IsHeroUndetected();
	}

	const bool bWasAttacking = State.Phase != ENPAttackPhase::None;
	FNPHeroCombat::Tick(State, Tuning, Stats, static_cast<double>(DeltaTime));
	if (bWasAttacking && State.Phase == ENPAttackPhase::None)
	{
		ChainGraceTimer = ChainGraceSeconds;
	}
	ChainGraceTimer = FMath::Max(0.0, ChainGraceTimer - static_cast<double>(DeltaTime));

	ResolveActiveAttack();
	UpdateSpiderSense();
	UpdateSlowMotion();
}

int32 UNPCombatComponent::GetNextChainAttack(int32 FirstId, int32 LastId) const
{
	const bool bCanChain = (State.Phase == ENPAttackPhase::Recovery) || (State.Phase == ENPAttackPhase::None && ChainGraceTimer > 0.0);
	if (bCanChain && LastAttackId >= FirstId && LastAttackId <= LastId)
	{
		const FNPAttackDef* Last = FNPHeroCombat::FindAttack(LastAttackId);
		if (Last != nullptr && Last->NextComboAttackId >= FirstId && Last->NextComboAttackId <= LastId)
		{
			return Last->NextComboAttackId;
		}
	}
	return FirstId;
}

bool UNPCombatComponent::TryAttack(int32 AttackId)
{
	if (!FNPHeroCombat::StartAttack(State, Tuning, Stats, AttackId))
	{
		return false;
	}
	LastAttackId = AttackId;
	HitTargetsThisAttack.Reset();
	bHitRegistered = false;
	OnAttackStarted.Broadcast(AttackId);
	return true;
}

bool UNPCombatComponent::TryLightAttack()
{
	if (State.bAirborne)
	{
		return TryAttack(bSwinging ? 15 : 7);
	}
	return TryAttack(GetNextChainAttack(1, 4));
}

bool UNPCombatComponent::TryHeavyAttack()
{
	return TryAttack(GetNextChainAttack(5, 6));
}

bool UNPCombatComponent::TryWebShot()
{
	return TryAttack(GetNextChainAttack(8, 10));
}

bool UNPCombatComponent::TryFinisher()
{
	return TryAttack(13);
}

bool UNPCombatComponent::TryDodge()
{
	return FNPHeroCombat::StartDodge(State, Tuning, Stats, Sense);
}

bool UNPCombatComponent::ReceiveEnemyAttack(double Damage, bool bRanged, bool bUnblockable, int32 SourceId)
{
	if (State.bDefeated)
	{
		return false;
	}
	FNPIncomingAttack Attack;
	Attack.Damage = Damage;
	Attack.TimeToImpact = 0.0;
	Attack.bRanged = bRanged;
	Attack.bUnblockable = bUnblockable;
	Attack.SourceId = SourceId;

	const FNPIncomingHitResult Result = FNPHeroCombat::ReceiveAttack(State, Tuning, Stats, Attack);
	if (Result.bDodged)
	{
		return false;
	}
	OnDamaged.Broadcast(static_cast<float>(Result.DamageTaken));
	if (Result.bHeroDefeated)
	{
		OnDefeated.Broadcast();
	}
	return true;
}

bool UNPCombatComponent::HasLineOfSight(const FVector& From, const FVector& To, const AActor* Ignore) const
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return true;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NPCombatLineOfSight), false);
	Params.AddIgnoredActor(GetOwner());
	if (Ignore != nullptr)
	{
		Params.AddIgnoredActor(Ignore);
	}
	FHitResult Hit;
	const bool bBlocked = World->LineTraceSingleByChannel(Hit, From, To, LineOfSightChannel, Params);
	return !bBlocked;
}

bool UNPCombatComponent::WasHitThisAttack(const UNPCombatTargetComponent* Target) const
{
	for (const TWeakObjectPtr<UNPCombatTargetComponent>& WeakTarget : HitTargetsThisAttack)
	{
		if (WeakTarget.Get() == Target)
		{
			return true;
		}
	}
	return false;
}

bool UNPCombatComponent::ApplyHitTo(UNPCombatTargetComponent* Target, const FNPAttackDef& Attack)
{
	if (Target == nullptr || Target->IsDefeated())
	{
		return false;
	}
	FNPHitResult Result;
	if (!Target->ReceiveHeroAttack(Attack, State, Tuning, Stats, Result))
	{
		return false;
	}
	HitTargetsThisAttack.Add(Target);
	OnAttackHit.Broadcast(Target->GetOwner(), static_cast<float>(Result.DamageDealt));
	return true;
}

void UNPCombatComponent::ResolveActiveAttack()
{
	if (!FNPHeroCombat::IsAttackActive(State))
	{
		return;
	}
	const FNPAttackDef* Attack = FNPHeroCombat::FindAttack(State.CurrentAttackId);
	AActor* Owner = GetOwner();
	UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this);
	if (Attack == nullptr || Owner == nullptr || Director == nullptr)
	{
		return;
	}

	TArray<UNPCombatTargetComponent*> Targets;
	Director->GetTargets(Targets);

	const FVector Origin = Owner->GetActorLocation();
	const FVector Forward = Owner->GetActorForwardVector().GetSafeNormal();
	const double CosHalfArc = FMath::Cos(FMath::DegreesToRadians(Attack->ArcDegrees * 0.5));

	bool bAnyHit = false;

	if (Attack->bRanged)
	{
		// One target: the one closest to the aim direction.
		UNPCombatTargetComponent* Best = nullptr;
		double BestCos = CosHalfArc;
		for (UNPCombatTargetComponent* Target : Targets)
		{
			if (Target == nullptr || Target->IsDefeated() || WasHitThisAttack(Target))
			{
				continue;
			}
			const FVector ToTarget = Target->GetTargetLocation() - Origin;
			const double Distance = ToTarget.Size();
			if (Distance > Attack->Range || Distance <= UE_KINDA_SMALL_NUMBER)
			{
				continue;
			}
			const double CosAngle = FVector::DotProduct(Forward, ToTarget / Distance);
			if (CosAngle > BestCos && HasLineOfSight(Origin, Target->GetTargetLocation(), Target->GetOwner()))
			{
				BestCos = CosAngle;
				Best = Target;
			}
		}
		bAnyHit = ApplyHitTo(Best, *Attack);
	}
	else
	{
		for (UNPCombatTargetComponent* Target : Targets)
		{
			if (Target == nullptr || Target->IsDefeated() || WasHitThisAttack(Target))
			{
				continue;
			}
			const FVector ToTarget = Target->GetTargetLocation() - Origin;
			const double Distance = ToTarget.Size();
			if (Distance > Attack->Range)
			{
				continue;
			}
			// Anything touching the hero is in the arc.
			if (Distance > 60.0)
			{
				const double CosAngle = FVector::DotProduct(Forward, ToTarget.GetSafeNormal());
				if (CosAngle < CosHalfArc)
				{
					continue;
				}
			}
			if (!HasLineOfSight(Origin, Target->GetTargetLocation(), Target->GetOwner()))
			{
				continue;
			}
			bAnyHit = ApplyHitTo(Target, *Attack) || bAnyHit;
		}
	}

	// One landed attack is booked once, however many enemies it touched.
	if (bAnyHit && !bHitRegistered)
	{
		bHitRegistered = true;
		FNPHeroCombat::RegisterHit(State, Tuning, Stats, *Attack);
	}
}

void UNPCombatComponent::UpdateSpiderSense()
{
	std::vector<FNPIncomingAttack> Threats;
	if (const UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this))
	{
		Director->BuildThreatList(Threats);
	}

	const FNPSpiderSenseResult NewSense = FNPHeroCombat::EvaluateThreats(State, Tuning, Stats, Threats);
	const bool bChanged = (NewSense.bHasThreat != Sense.bHasThreat)
		|| (NewSense.bPerfectDodgeNow != Sense.bPerfectDodgeNow)
		|| (FMath::Abs(NewSense.Intensity - Sense.Intensity) > 0.1);
	Sense = NewSense;
	if (bChanged)
	{
		OnSpiderSenseChanged.Broadcast(static_cast<float>(Sense.Intensity), Sense.bPerfectDodgeNow);
	}
}

void UNPCombatComponent::UpdateSlowMotion()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	const bool bShouldSlow = State.SlowMotionTimer > 0.0;
	if (bShouldSlow && !bSlowMotionApplied)
	{
		UGameplayStatics::SetGlobalTimeDilation(World, PerfectDodgeTimeScale);
		bSlowMotionApplied = true;
	}
	else if (!bShouldSlow && bSlowMotionApplied)
	{
		UGameplayStatics::SetGlobalTimeDilation(World, 1.0f);
		bSlowMotionApplied = false;
	}
}
