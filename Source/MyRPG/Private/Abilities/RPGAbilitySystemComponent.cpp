
#include "Abilities/RPGAbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffect.h"
#include "Engine/World.h"
#include "Data/RPGDataAssets.h"


URPGAbilitySystemComponent* URPGAbilitySystemComponent::GetAbilitySystemComponentFromActor(const AActor* Actor, bool bLookForComponent)
{
	return Cast<URPGAbilitySystemComponent>(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor, bLookForComponent));
}//UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor, LookForComponent)是UE的abilitysystem的接口，根据传入的actor获取他的abilitysystem

bool URPGAbilitySystemComponent::ApplyTagCooldown(const FGameplayTag& CooldownTag, float Duration, TSubclassOf<UGameplayEffect> CooldownEffect, int32 EffectLevel)
{
	if (!CooldownTag.IsValid() || Duration <= 0.f)
	{
		return false;
	}

	if (!CooldownEffect)
	{
		const URPGSettings* Settings = URPGSettings::Get();
		if (Settings && !Settings->DefaultCooldownEffect.IsNull())
		{
			CooldownEffect = Settings->DefaultCooldownEffect.LoadSynchronous();
		}
	}

	if (!CooldownEffect)
	{
		UE_LOG(LogMyRPG, Warning, TEXT("ApplyTagCooldown: no cooldown effect for %s, assign DefaultCooldownEffect in RPG Settings"), *CooldownTag.ToString());
		return false;
	}

	FGameplayEffectContextHandle EffectContext = MakeEffectContext();
	EffectContext.AddSourceObject(GetAvatarActor());
	const FGameplayEffectSpecHandle SpecHandle = MakeOutgoingSpec(CooldownEffect, EffectLevel, EffectContext);
	if (!SpecHandle.IsValid())
	{
		return false;
	}
	static const FGameplayTag DataCooldownTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Data.Cooldown")), false);
	if (DataCooldownTag.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(DataCooldownTag, Duration);
	}
	SpecHandle.Data->DynamicGrantedTags.AddTag(CooldownTag);
	const FActiveGameplayEffectHandle ActiveHandle = ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	return ActiveHandle.IsValid();
}

bool URPGAbilitySystemComponent::IsOnTagCooldown(const FGameplayTag& CooldownTag) const
{
	if (!CooldownTag.IsValid())
	{
		return false;
	}
	return HasMatchingGameplayTag(CooldownTag);
}

float URPGAbilitySystemComponent::GetTagCooldownRemaining(const FGameplayTag& CooldownTag) const
{
	if (!CooldownTag.IsValid())
	{
		return 0.f;
	}

	const UWorld* World = GetWorld();
	const double Now = World ? static_cast<double>(World->GetTimeSeconds()) : 0.0;
	double MaxRemaining = 0.0;

	for (auto It = ActiveGameplayEffects.CreateConstIterator(); It; ++It)
	{
		const FActiveGameplayEffect& ActiveGE = *It;
		if (ActiveGE.bIsInhibited)
		{
			continue;
		}
		FGameplayTagContainer GrantedTags;
		ActiveGE.Spec.GetAllGrantedTags(GrantedTags);
		if (GrantedTags.HasTag(CooldownTag))
		{
			const double Remaining = static_cast<double>(ActiveGE.GetTimeRemaining(static_cast<float>(Now)));
			MaxRemaining = FMath::Max(MaxRemaining, Remaining);
		}
	}

	return MaxRemaining > 0.0 ? static_cast<float>(MaxRemaining) : 0.f;
}

void URPGAbilitySystemComponent::ClearCooldownsWithTag(const FGameplayTag& ParentCooldownTag)
{
	if (!ParentCooldownTag.IsValid())
	{
		return;
	}

	FGameplayTagContainer QueryTags;
	QueryTags.AddTag(ParentCooldownTag);
	RemoveActiveEffectsWithGrantedTags(QueryTags);
}
