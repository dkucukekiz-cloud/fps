// World level combat coordination. See NPCombatDirector.h.

#include "NPCombatDirector.h"
#include "NPCombatTargetComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void UNPCombatDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Targets.Empty();
	PendingAttacks.Empty();
	AlertedAgents.Empty();
	TokenPool.Reset();
}

void UNPCombatDirectorSubsystem::Deinitialize()
{
	Targets.Empty();
	PendingAttacks.Empty();
	AlertedAgents.Empty();
	TokenPool.Reset();
	Super::Deinitialize();
}

void UNPCombatDirectorSubsystem::Tick(float DeltaTime)
{
	const UWorld* World = GetWorld();
	const double Now = (World != nullptr) ? World->GetTimeSeconds() : 0.0;

	TokenPool.ExpireStale(Now, MaxTokenHoldSeconds);

	// Age the announced attacks. An attack that did not connect within 0.25 s after its impact time
	// is treated as missed and forgotten.
	for (int32 Index = PendingAttacks.Num() - 1; Index >= 0; --Index)
	{
		PendingAttacks[Index].TimeToImpact -= static_cast<double>(DeltaTime);
		if (PendingAttacks[Index].TimeToImpact < -0.25)
		{
			PendingAttacks.RemoveAt(Index);
		}
	}

	// Drop stale registrations.
	for (int32 Index = Targets.Num() - 1; Index >= 0; --Index)
	{
		if (!Targets[Index].IsValid())
		{
			Targets.RemoveAt(Index);
		}
	}
}

TStatId UNPCombatDirectorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNPCombatDirectorSubsystem, STATGROUP_Tickables);
}

UNPCombatDirectorSubsystem* UNPCombatDirectorSubsystem::Get(const UObject* WorldContextObject)
{
	if (WorldContextObject == nullptr || !GEngine)
	{
		return nullptr;
	}
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	return (World != nullptr) ? World->GetSubsystem<UNPCombatDirectorSubsystem>() : nullptr;
}

void UNPCombatDirectorSubsystem::RegisterTarget(UNPCombatTargetComponent* Target)
{
	if (Target != nullptr)
	{
		Targets.AddUnique(Target);
	}
}

void UNPCombatDirectorSubsystem::UnregisterTarget(UNPCombatTargetComponent* Target)
{
	Targets.Remove(TWeakObjectPtr<UNPCombatTargetComponent>(Target));
}

void UNPCombatDirectorSubsystem::GetTargets(TArray<UNPCombatTargetComponent*>& OutTargets) const
{
	OutTargets.Reset();
	for (const TWeakObjectPtr<UNPCombatTargetComponent>& WeakTarget : Targets)
	{
		if (UNPCombatTargetComponent* Target = WeakTarget.Get())
		{
			OutTargets.Add(Target);
		}
	}
}

bool UNPCombatDirectorSubsystem::TryAcquireAttackToken(int32 AgentId, bool bRanged)
{
	const UWorld* World = GetWorld();
	const double Now = (World != nullptr) ? World->GetTimeSeconds() : 0.0;
	return TokenPool.TryAcquire(AgentId, bRanged, Now);
}

void UNPCombatDirectorSubsystem::ReleaseAttackToken(int32 AgentId)
{
	TokenPool.Release(AgentId);
}

bool UNPCombatDirectorSubsystem::HasAttackToken(int32 AgentId) const
{
	return TokenPool.HasToken(AgentId);
}

void UNPCombatDirectorSubsystem::ReportIncomingAttack(int32 SourceId, double Damage, double DelaySeconds, bool bRanged, bool bUnblockable)
{
	FNPIncomingAttack Attack;
	Attack.SourceId = SourceId;
	Attack.Damage = Damage;
	Attack.TimeToImpact = FMath::Max(0.0, DelaySeconds);
	Attack.bRanged = bRanged;
	Attack.bUnblockable = bUnblockable;
	PendingAttacks.Add(Attack);
}

void UNPCombatDirectorSubsystem::CancelIncomingAttacks(int32 SourceId)
{
	for (int32 Index = PendingAttacks.Num() - 1; Index >= 0; --Index)
	{
		if (PendingAttacks[Index].SourceId == SourceId)
		{
			PendingAttacks.RemoveAt(Index);
		}
	}
}

void UNPCombatDirectorSubsystem::BuildThreatList(std::vector<FNPIncomingAttack>& OutThreats) const
{
	OutThreats.clear();
	OutThreats.reserve(static_cast<size_t>(PendingAttacks.Num()));
	for (const FNPIncomingAttack& Attack : PendingAttacks)
	{
		OutThreats.push_back(Attack);
	}
}

void UNPCombatDirectorSubsystem::ReportAwareness(int32 AgentId, bool bAlerted)
{
	if (bAlerted)
	{
		AlertedAgents.Add(AgentId);
	}
	else
	{
		AlertedAgents.Remove(AgentId);
	}
}
