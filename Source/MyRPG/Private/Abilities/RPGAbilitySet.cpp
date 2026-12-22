
#include "Abilities/RPGAbilitySet.h"
#include "Abilities/RPGAbilitySystemComponent.h"
#include "Abilities/RPGGameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"

void URPGAbilitySet::GiveToAbilitySystem(URPGAbilitySystemComponent* ASC, int32 DefaultLevel, UObject* SourceObject, FRPGAbilitySetGrantedHandles& OutHandles) const
{
	if (!ASC)
	{
		return;
	}
	for (const FRPGAbilitySetAbility& Grant : GrantedAbilities)
	{
		if (!Grant.Ability)
		{
			continue;
		}
		const int32 Level = Grant.Level > 0 ? Grant.Level : FMath::Max(1, DefaultLevel);
		const FGameplayAbilitySpec Spec(Grant.Ability, Level, INDEX_NONE, SourceObject);
		OutHandles.AbilitySpecHandles.Add(ASC->GiveAbility(Spec));
	}
	for (const TSubclassOf<UGameplayEffect>& EffectClass : GrantedEffects)
	{
		if (!EffectClass)
		{
			continue;
		}
		FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
		Context.AddSourceObject(SourceObject);
		const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(EffectClass, FMath::Max(1, DefaultLevel), Context);
		if (SpecHandle.IsValid())
		{
			const FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			if (ActiveHandle.IsValid())
			{
				OutHandles.EffectHandles.Add(ActiveHandle);
			}
		}
	}
}

void URPGAbilitySet::TakeFromAbilitySystem(URPGAbilitySystemComponent* ASC, const FRPGAbilitySetGrantedHandles& Handles)
{
	if (!ASC)
	{
		return;
	}
	for (const FGameplayAbilitySpecHandle& SpecHandle : Handles.AbilitySpecHandles)
	{
		if (SpecHandle.IsValid())
		{
			ASC->ClearAbility(SpecHandle);
		}
	}
	for (const FActiveGameplayEffectHandle& EffectHandle : Handles.EffectHandles)
	{
		if (EffectHandle.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(EffectHandle);
		}
	}
}
