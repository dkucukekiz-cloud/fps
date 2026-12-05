// World level combat coordination: target registry, attack tokens and the incoming attacks that
// feed the hero's Spider-Sense. Lives in the hero module so that enemies (NightPatrolAI) can use
// it without the hero module depending on the AI module.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Sim/NPAIDirector.h"
#include "Sim/NPCombatModel.h"

#include <vector>

#include "NPCombatDirector.generated.h"

class UNPCombatTargetComponent;

/**
 * One per world.
 *  - Targets: every UNPCombatTargetComponent registers here so that the hero can find them without
 *    iterating over all actors.
 *  - Attack tokens: limits how many enemies attack at the same time.
 *  - Threats: enemies report attacks that are about to land; the hero's Spider-Sense reads them.
 *  - Awareness: AI controllers report whether they are alerted, which drives the hero's stealth state.
 */
UCLASS()
class NIGHTPATROLHERO_API UNPCombatDirectorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat", meta = (WorldContext = "WorldContextObject"))
	static UNPCombatDirectorSubsystem* Get(const UObject* WorldContextObject);

	// --- Targets --------------------------------------------------------------------------------

	void RegisterTarget(UNPCombatTargetComponent* Target);
	void UnregisterTarget(UNPCombatTargetComponent* Target);
	void GetTargets(TArray<UNPCombatTargetComponent*>& OutTargets) const;

	// --- Attack tokens --------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	bool TryAcquireAttackToken(int32 AgentId, bool bRanged);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	void ReleaseAttackToken(int32 AgentId);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool HasAttackToken(int32 AgentId) const;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	int32 GetActiveTokenCount(bool bRanged) const { return TokenPool.GetActiveCount(bRanged); }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsRangedToken(int32 AgentId) const { return TokenPool.IsRangedToken(AgentId); }

	/** Tokens held longer than this are released (an enemy that died or got interrupted). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|Combat", meta = (ClampMin = "0.5"))
	double MaxTokenHoldSeconds = 6.0;

	// --- Threats (Spider-Sense) -----------------------------------------------------------------

	/** An enemy announces an attack that lands after DelaySeconds. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	void ReportIncomingAttack(int32 SourceId, double Damage, double DelaySeconds, bool bRanged, bool bUnblockable);

	/** Cancels every pending attack of one source (the enemy was interrupted, stunned or killed). */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	void CancelIncomingAttacks(int32 SourceId);

	void BuildThreatList(std::vector<FNPIncomingAttack>& OutThreats) const;

	// --- Awareness ------------------------------------------------------------------------------

	/** AI controllers report their alert state. The hero counts as undetected while none is alerted. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Combat")
	void ReportAwareness(int32 AgentId, bool bAlerted);

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	bool IsHeroUndetected() const { return AlertedAgents.Num() == 0; }

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Combat")
	int32 GetAlertedAgentCount() const { return AlertedAgents.Num(); }

private:
	TArray<TWeakObjectPtr<UNPCombatTargetComponent>> Targets;
	TArray<FNPIncomingAttack> PendingAttacks;
	TSet<int32> AlertedAgents;
	FNPAttackTokenPool TokenPool;
};
