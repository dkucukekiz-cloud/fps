// Enemy AI controller. See NPEnemyAIController.h.

#include "NPEnemyAIController.h"
#include "NPCombatComponent.h"
#include "NPCombatDirector.h"
#include "NPCombatTargetComponent.h"
#include "NPEnemyCharacter.h"
#include "NPWorldSubsystem.h"
#include "NPHeroCharacter.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NightPatrol.h"

namespace
{
	int32 NextAgentId = 1;
}

ANPEnemyAIController::ANPEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ANPEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	Enemy = Cast<ANPEnemyCharacter>(InPawn);
	AgentId = NextAgentId++;
	Random = FNPRandom(static_cast<uint64>(AgentId) * 7919u + 13u);
	Awareness = FNPAwarenessState();
	Action = ENPAIAction::Idle;
	SpawnLocation = (InPawn != nullptr) ? InPawn->GetActorLocation() : FVector::ZeroVector;
	PatrolDestination = SpawnLocation;
	ThinkTimer = 0.0f;
	AttackCooldown = 0.0f;
	PatrolTimer = 0.0f;
	bAttackPending = false;
	BossAttackLastUsed.Reset();
}

void ANPEnemyAIController::OnUnPossess()
{
	CancelAttack();
	if (UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this))
	{
		Director->ReleaseAttackToken(AgentId);
		Director->ReportAwareness(AgentId, false);
	}
	Enemy = nullptr;
	Super::OnUnPossess();
}

UNPCombatComponent* ANPEnemyAIController::FindHeroCombat() const
{
	const UWorld* World = GetWorld();
	ACharacter* Hero = (World != nullptr) ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
	ANPHeroCharacter* NPHero = Cast<ANPHeroCharacter>(Hero);
	return (NPHero != nullptr) ? NPHero->GetCombatComponent() : nullptr;
}

bool ANPEnemyAIController::HasLineOfSightTo(const FVector& TargetLocation, const AActor* TargetActor) const
{
	const UWorld* World = GetWorld();
	const APawn* MyPawn = GetPawn();
	if (World == nullptr || MyPawn == nullptr)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NPAILineOfSight), false);
	Params.AddIgnoredActor(MyPawn);
	if (TargetActor != nullptr)
	{
		Params.AddIgnoredActor(TargetActor);
	}
	FHitResult Hit;
	const FVector Eye = MyPawn->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	return !World->LineTraceSingleByChannel(Hit, Eye, TargetLocation, ECC_Visibility, Params);
}

void ANPEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Enemy == nullptr || Enemy->GetArchetypeDef() == nullptr || Enemy->CombatTarget == nullptr)
	{
		return;
	}

	AttackCooldown = FMath::Max(0.0f, AttackCooldown - DeltaSeconds);
	ThinkTimer -= DeltaSeconds;
	if (ThinkTimer <= 0.0f)
	{
		ThinkTimer = ThinkIntervalSeconds;
		UpdatePerception(ThinkIntervalSeconds);
		if (bAttackPending)
		{
			// Committed to an attack: no new decision until it has landed or was cancelled.
			if (Enemy->CombatTarget->IsDefeated() || Enemy->CombatTarget->IsStunned())
			{
				CancelAttack();
			}
		}
		else
		{
			Decide();
		}
	}

	if (bAttackPending)
	{
		UpdateAttack(DeltaSeconds);
	}
	else
	{
		ExecuteAction(DeltaSeconds);
	}
}

void ANPEnemyAIController::UpdatePerception(float DeltaSeconds)
{
	const FNPEnemyArchetypeDef* Def = Enemy->GetArchetypeDef();
	UWorld* World = GetWorld();
	ACharacter* Hero = (World != nullptr) ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
	UNPCombatComponent* HeroCombat = FindHeroCombat();

	FNPWorldConditions Conditions;
	if (const UNPWorldSubsystem* WorldSubsystem = UNPWorldSubsystem::Get(this))
	{
		Conditions = WorldSubsystem->GetConditionsRef();
	}

	if (Hero == nullptr || HeroCombat == nullptr || HeroCombat->IsDefeated())
	{
		// Nothing to perceive: lose the target over time.
		Awareness.TimeSinceLastSeen += DeltaSeconds;
		CachedDistanceToHero = BIG_NUMBER;
		bCachedLineOfSight = false;
		bCachedHeroAirborne = false;
		return;
	}

	CachedHeroLocation = Hero->GetActorLocation();
	CachedDistanceToHero = FVector::Dist(Enemy->GetActorLocation(), CachedHeroLocation);
	bCachedLineOfSight = HasLineOfSightTo(CachedHeroLocation, Hero);
	const UCharacterMovementComponent* HeroMovement = Hero->GetCharacterMovement();
	bCachedHeroAirborne = (HeroMovement != nullptr) && HeroMovement->IsFalling();

	// A hero nobody has noticed yet is stealthy while far away; sprinting or fighting makes noise.
	const bool bUnnoticed = HeroCombat->GetState().bUndetected;
	const double HeroSpeed = Hero->GetVelocity().Size();
	bCachedHeroStealthed = bUnnoticed && CachedDistanceToHero > StealthDistance;

	FNPPerceptionInput Input;
	Input.ObserverPosition = Enemy->GetActorLocation();
	Input.ObserverForward = Enemy->GetActorForwardVector();
	Input.TargetPosition = CachedHeroLocation;
	Input.bLineOfSight = bCachedLineOfSight;
	Input.bTargetStealthed = bCachedHeroStealthed;
	Input.NoiseRadius = bCachedHeroAirborne ? 0.0 : FMath::Min(HeroSpeed * 1.5, 2500.0);

	FNPAIPerception::UpdateAwareness(Awareness, Input, *Def, Conditions, DeltaSeconds);

	if (UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this))
	{
		Director->ReportAwareness(AgentId, Awareness.Level == ENPAwarenessLevel::Alert);
	}
}

int32 ANPEnemyAIController::PickReadyBossAttack() const
{
	const FNPBossDef* Boss = Enemy->GetBossDef();
	if (Boss == nullptr || Enemy->CombatTarget == nullptr)
	{
		return 0;
	}
	const int32 PhaseIndex = FNPBossModel::GetPhaseIndex(*Boss, Enemy->CombatTarget->GetHealthFraction());
	const std::vector<int32> Available = FNPBossModel::GetAvailableAttacks(*Boss, PhaseIndex);
	const UWorld* World = GetWorld();
	const double Now = (World != nullptr) ? World->GetTimeSeconds() : 0.0;

	int32 BestId = 0;
	double LongestWait = -1.0;
	for (int32 AttackId : Available)
	{
		const FNPBossAttackDef* Attack = FNPBossModel::FindAttack(*Boss, AttackId);
		if (Attack == nullptr || Attack->Range < CachedDistanceToHero)
		{
			continue;
		}
		const double* LastUsed = BossAttackLastUsed.Find(AttackId);
		const double Waited = (LastUsed != nullptr) ? (Now - *LastUsed) : 1.0e9;
		if (Waited >= Attack->CooldownSeconds && Waited > LongestWait)
		{
			LongestWait = Waited;
			BestId = AttackId;
		}
	}
	return BestId;
}

void ANPEnemyAIController::Decide()
{
	const FNPEnemyArchetypeDef* Def = Enemy->GetArchetypeDef();
	UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this);

	FNPAIDecisionInput Input;
	Input.Archetype = Def->Type;
	Input.Awareness = Awareness.Level;
	Input.DistanceToTarget = CachedDistanceToHero;
	Input.bHasLineOfSight = bCachedLineOfSight;
	Input.bTargetAirborne = bCachedHeroAirborne;
	Input.HealthFraction = Enemy->CombatTarget->GetHealthFraction();
	Input.bStunned = Enemy->CombatTarget->IsStunned();
	Input.bDefeated = Enemy->CombatTarget->IsDefeated();
	Input.bAttackReady = (AttackCooldown <= 0.0f) && !bAttackPending;
	Input.bHasMeleeToken = (Director != nullptr) && Director->HasAttackToken(AgentId) && !Director->IsRangedToken(AgentId);
	Input.bHasRangedToken = (Director != nullptr) && Director->HasAttackToken(AgentId) && Director->IsRangedToken(AgentId);
	Input.ActiveMeleeAttackers = (Director != nullptr) ? Director->GetActiveTokenCount(false) : 0;
	Input.ActiveRangedAttackers = (Director != nullptr) ? Director->GetActiveTokenCount(true) : 0;
	Input.TimeSinceLastSeen = Awareness.TimeSinceLastSeen;
	Input.ReadyBossAttackId = (AttackCooldown <= 0.0f) ? PickReadyBossAttack() : 0;

	Action = FNPAIDirector::ChooseAction(Input, DecisionTuning, Random);

	// An attack needs a token. Without one the enemy keeps its distance instead.
	if ((Action == ENPAIAction::MeleeAttack || Action == ENPAIAction::RangedAttack || Action == ENPAIAction::BossSpecial) && Director != nullptr)
	{
		const bool bRanged = (Action == ENPAIAction::RangedAttack) || Def->bRanged;
		if (!Director->HasAttackToken(AgentId) && !Director->TryAcquireAttackToken(AgentId, bRanged))
		{
			Action = ENPAIAction::Flank;
		}
	}
}

void ANPEnemyAIController::StartAttack(int32 BossAttackId)
{
	const FNPEnemyArchetypeDef* Def = Enemy->GetArchetypeDef();
	UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this);
	if (Director == nullptr)
	{
		return;
	}

	PendingAttack = FNPIncomingAttack();
	PendingAttack.SourceId = AgentId;
	PendingAttack.TimeToImpact = AttackWindupSeconds;

	double CooldownSeconds = Def->AttackInterval;
	if (BossAttackId > 0)
	{
		if (const FNPBossDef* Boss = Enemy->GetBossDef())
		{
			if (const FNPBossAttackDef* Attack = FNPBossModel::FindAttack(*Boss, BossAttackId))
			{
				PendingAttack.Damage = Attack->Damage;
				PendingAttack.bRanged = Attack->bRanged;
				PendingAttack.bUnblockable = Attack->bUnblockable;
				CooldownSeconds = FMath::Max(0.5, Attack->CooldownSeconds);

				const int32 PhaseIndex = FNPBossModel::GetPhaseIndex(*Boss, Enemy->CombatTarget->GetHealthFraction());
				if (Boss->Phases.IsValidIndex(PhaseIndex - 1))
				{
					CooldownSeconds *= Boss->Phases[PhaseIndex - 1].CooldownScale;
				}
				if (const UWorld* World = GetWorld())
				{
					BossAttackLastUsed.Add(BossAttackId, World->GetTimeSeconds());
				}
			}
		}
	}
	else
	{
		PendingAttack.Damage = Def->AttackDamage;
		PendingAttack.bRanged = Def->bRanged;
	}

	AttackCooldown = static_cast<float>(CooldownSeconds);
	AttackWindupTimer = AttackWindupSeconds;
	bAttackPending = true;
	Director->ReportIncomingAttack(AgentId, PendingAttack.Damage, AttackWindupSeconds, PendingAttack.bRanged, PendingAttack.bUnblockable);
}

void ANPEnemyAIController::CancelAttack()
{
	if (bAttackPending)
	{
		if (UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this))
		{
			Director->CancelIncomingAttacks(AgentId);
		}
	}
	bAttackPending = false;
	AttackWindupTimer = 0.0f;
	if (UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this))
	{
		Director->ReleaseAttackToken(AgentId);
	}
}

void ANPEnemyAIController::UpdateAttack(float DeltaSeconds)
{
	StopMoving();
	AttackWindupTimer -= DeltaSeconds;
	if (AttackWindupTimer > 0.0f)
	{
		return;
	}
	bAttackPending = false;

	const FNPEnemyArchetypeDef* Def = Enemy->GetArchetypeDef();
	UNPCombatComponent* HeroCombat = FindHeroCombat();
	UNPCombatDirectorSubsystem* Director = UNPCombatDirectorSubsystem::Get(this);

	bool bLanded = false;
	if (HeroCombat != nullptr && Def != nullptr)
	{
		const double Reach = FMath::Max(Def->AttackRange * 1.25, 200.0);
		const bool bInReach = CachedDistanceToHero <= Reach;
		if (bInReach && (PendingAttack.bRanged || bCachedLineOfSight))
		{
			bLanded = HeroCombat->ReceiveEnemyAttack(PendingAttack.Damage, PendingAttack.bRanged, PendingAttack.bUnblockable, AgentId);
		}
	}
	if (Director != nullptr)
	{
		Director->ReleaseAttackToken(AgentId);
	}
	UE_LOG(LogNightPatrol, Verbose, TEXT("Enemy %d attack %s."), AgentId, bLanded ? TEXT("landed") : TEXT("missed"));
}

void ANPEnemyAIController::MoveTowards(const FVector& Destination, float SpeedScale)
{
	APawn* MyPawn = GetPawn();
	if (MyPawn == nullptr)
	{
		return;
	}
	FVector Direction = Destination - MyPawn->GetActorLocation();
	Direction.Z = 0.0f;
	if (Direction.SizeSquared() < FMath::Square(40.0f))
	{
		return;
	}
	Direction.Normalize();
	MyPawn->AddMovementInput(Direction, SpeedScale);
	MyPawn->SetActorRotation(Direction.Rotation());
}

void ANPEnemyAIController::StopMoving()
{
	if (APawn* MyPawn = GetPawn())
	{
		MyPawn->AddMovementInput(FVector::ZeroVector, 0.0f);
	}
}

void ANPEnemyAIController::ExecuteAction(float DeltaSeconds)
{
	const FNPEnemyArchetypeDef* Def = Enemy->GetArchetypeDef();
	if (Def == nullptr)
	{
		return;
	}

	switch (Action)
	{
	case ENPAIAction::Idle:
		StopMoving();
		break;

	case ENPAIAction::Patrol:
		PatrolTimer -= DeltaSeconds;
		if (PatrolTimer <= 0.0f)
		{
			PatrolTimer = 4.0f + static_cast<float>(Random.NextDouble()) * 4.0f;
			const double Angle = Random.Range(0.0, 6.283185307179586);
			const double Radius = Random.Range(0.0, PatrolRadius);
			PatrolDestination = SpawnLocation + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.0);
		}
		MoveTowards(PatrolDestination, 0.4f);
		break;

	case ENPAIAction::Investigate:
		MoveTowards(Awareness.LastKnownTargetPosition);
		break;

	case ENPAIAction::Chase:
		MoveTowards(CachedHeroLocation);
		break;

	case ENPAIAction::Flank:
	{
		// Circle around the hero at the preferred distance.
		const FVector FromHero = (Enemy->GetActorLocation() - CachedHeroLocation).GetSafeNormal2D();
		const FVector Side(-FromHero.Y, FromHero.X, 0.0);
		MoveTowards(CachedHeroLocation + (FromHero + Side).GetSafeNormal() * Def->PreferredRange);
		break;
	}

	case ENPAIAction::Retreat:
	{
		const FVector Away = (Enemy->GetActorLocation() - CachedHeroLocation).GetSafeNormal2D();
		MoveTowards(Enemy->GetActorLocation() + Away * 800.0f);
		break;
	}

	case ENPAIAction::MeleeAttack:
	case ENPAIAction::RangedAttack:
		if (AttackCooldown <= 0.0f && CachedDistanceToHero <= Def->AttackRange * 1.25)
		{
			StartAttack(0);
		}
		else
		{
			MoveTowards(CachedHeroLocation);
		}
		break;

	case ENPAIAction::BossSpecial:
	{
		const int32 AttackId = PickReadyBossAttack();
		if (AttackId > 0)
		{
			StartAttack(AttackId);
		}
		else
		{
			MoveTowards(CachedHeroLocation);
		}
		break;
	}

	case ENPAIAction::Stunned:
	case ENPAIAction::Defeated:
	default:
		StopMoving();
		break;
	}
}
