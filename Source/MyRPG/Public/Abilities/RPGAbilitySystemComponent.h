
#pragma once

#include "MyRPG.h"
#include "AbilitySystemComponent.h"
#include "Abilities/RPGAbilityTypes.h"
#include "GameplayTagContainer.h"
#include "RPGAbilitySystemComponent.generated.h"

class URPGGameplayAbility;
class UGameplayEffect;

UCLASS()
class MYRPG_API URPGAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	static URPGAbilitySystemComponent* GetAbilitySystemComponentFromActor(const AActor* Actor, bool bLookForComponent = false);

	UFUNCTION(BlueprintCallable, Category = "Abilities|Cooldown")
	bool ApplyTagCooldown(const FGameplayTag& CooldownTag, float Duration, TSubclassOf<UGameplayEffect> CooldownEffect = nullptr, int32 EffectLevel = 1);

	UFUNCTION(BlueprintPure, Category = "Abilities|Cooldown")
	bool IsOnTagCooldown(const FGameplayTag& CooldownTag) const;

	UFUNCTION(BlueprintPure, Category = "Abilities|Cooldown")
	float GetTagCooldownRemaining(const FGameplayTag& CooldownTag) const;

	UFUNCTION(BlueprintCallable, Category = "Abilities|Cooldown")
	void ClearCooldownsWithTag(const FGameplayTag& ParentCooldownTag);
};