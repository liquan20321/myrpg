#pragma once

#include "CoreMinimal.h"
#include "Abilities/RPGEnemyAttackAbility.h"
#include "GA_EnemyRoar.generated.h"

class UAnimSequence;

UCLASS(Abstract)
class MYRPG_API UGA_EnemyRoar : public URPGEnemyAttackAbility
{
	GENERATED_BODY()

protected:
	UGA_EnemyRoar();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void OnStrikeStarted() override;
	virtual void OnRecoveryFinished() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Roar")
	TSoftObjectPtr<UAnimSequence> RoarAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Roar")
	FName AnimSlotName;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Roar", meta = (ClampMin = "0"))
	float TelegraphTime = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Roar", meta = (ClampMin = "0"))
	float RoarMontageTime = 0.7f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Roar", meta = (ClampMin = "0"))
	float RoarRadius = 350.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Roar", meta = (ClampMin = "0"))
	float RoarDamage = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Roar", meta = (ClampMin = "0"))
	float KnockBackVelocity = 700.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Roar", meta = (ClampMin = "0"))
	float KnockUpVelocity = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Roar", meta = (ClampMin = "0"))
	float RecoveryTime = 1.2f;

private:
	void ReleaseRoar();
};
