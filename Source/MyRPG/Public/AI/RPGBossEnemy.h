#pragma once

#include "CoreMinimal.h"
#include "AI/RPGEnemyBase.h"
#include "RPGBossEnemy.generated.h"

UCLASS()
class MYRPG_API ARPGBossEnemy : public ARPGEnemyBase
{
	GENERATED_BODY()

public:
	ARPGBossEnemy();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Boss")
	FText BossTitle;

	virtual int32 GetCombatPhase() const override;

	virtual float GetAttackPaceScale() const override;

	virtual FGameplayTag GetPendingPhaseTransitionAbilityTag() const override;

	virtual bool ConsumePhaseTransitionRequest(const FGameplayTag& MatchedAbilityTag) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnEnemyCombatStarted(AActor* Target) override;
	virtual void OnEnemyCombatEnded() override;
	virtual void OnEnemyDied() override;
	virtual void UpdatePhaseStateOnDamage() override;
	virtual void ResetPhaseState() override;

private:
	int32 HighestAnnouncedPhase = 1;
	FGameplayTag PendingPhaseTransitionAbilityTag;
};
