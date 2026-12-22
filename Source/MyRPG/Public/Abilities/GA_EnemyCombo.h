#pragma once

#include "CoreMinimal.h"
#include "Abilities/RPGEnemyAttackAbility.h"
#include "GA_EnemyCombo.generated.h"

class UAnimSequence;

USTRUCT(BlueprintType)
struct FRPGEnemyComboStep
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Combo")
	TSoftObjectPtr<UAnimSequence> Animation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Combo", meta = (ClampMin = "0"))
	float StrikeMontageTime = 0.185f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Combo", meta = (ClampMin = "0"))
	float ActiveMontageTime = 0.30f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Combo", meta = (ClampMin = "0"))
	float TelegraphTime = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Combo", meta = (ClampMin = "0"))
	float RecoveryTime = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Combo", meta = (ClampMin = "0"))
	float Damage = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Combo", meta = (ClampMin = "-1"))
	int32 TraceShapeIndex = -1;
};

UCLASS(Abstract)
class MYRPG_API UGA_EnemyCombo : public URPGEnemyAttackAbility
{
	GENERATED_BODY()

protected:
	UGA_EnemyCombo();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

		virtual void OnStrikeStarted() override;
		virtual void OnStrikeEnded() override;
		virtual void OnRecoveryFinished() override;
		virtual void OnTimelineInterrupted() override;

		void PlayStep();
		int32 GetMaxSteps() const;

		UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Combo")
	TArray<FRPGEnemyComboStep> ComboSteps;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Combo")
	FName TraceSlotName;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Combo", meta = (ClampMin = "0"))
	float ChainRange = 310.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Combo", meta = (ClampMin = "1"))
	int32 Phase1Steps = 2;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Combo", meta = (ClampMin = "1"))
	int32 Phase2Steps = 3;

	int32 StepIndex = 0;
	int32 ActiveTraceShape = -1;
	TWeakObjectPtr<AActor> ComboTarget;
};
