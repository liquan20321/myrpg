#include "Abilities/GA_EnemyCombo.h"

#include "AI/RPGEnemyBase.h"
#include "GameplayTags.h"
#include "Combat/RPGWeaponTraceComponent.h"
#include "RPGCharacterBase.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"

UGA_EnemyCombo::UGA_EnemyCombo()
{
	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Melee")));
	SetAssetTags(AssetTags);
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Melee")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Charge")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Status.SuperArmor")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Status.Stagger")));
	CooldownTag = FGameplayTag::RequestGameplayTag(TEXT("Cooldown.Ability.Enemy.Melee"));
	DefaultCooldownDuration = 1.f;
	DefaultCooldownJitter = 0.4f;
}

void UGA_EnemyCombo::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!InitializeEnemyContext() || !HasAuthority(&ActivationInfo) || ComboSteps.Num() == 0)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	StepIndex = 0;
	ComboTarget = EnemyCharacter->GetCombatTarget();
	PlayStep();
}

void UGA_EnemyCombo::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (WeaponTrace)
	{
		WeaponTrace->StopTrace();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

int32 UGA_EnemyCombo::GetMaxSteps() const
{
	return EnemyCharacter && EnemyCharacter->GetCombatPhase() >= 2 ? Phase2Steps : Phase1Steps;
}

void UGA_EnemyCombo::PlayStep()
{
	const FRPGEnemyComboStep& Step = ComboSteps[StepIndex];
	UAnimSequence* Animation = Step.Animation.LoadSynchronous();
	if (!Animation || !EnemyCharacter)
	{
		UE_LOG(LogMyRPG, Warning, TEXT("%s: combo step %d has no animation"), *GetName(), StepIndex);
		OnTimelineInterrupted();
		return;
	}

	if (WeaponTrace)
	{
		WeaponTrace->Damage = Step.Damage;
	}
	ActiveTraceShape = Step.TraceShapeIndex;

	const float TelegraphTime = Step.TelegraphTime * EnemyCharacter->GetAttackPaceScale();
	Telegraph(TelegraphTime, true);
	BeginStrike(Animation, TraceSlotName, Step.StrikeMontageTime, Step.ActiveMontageTime, TelegraphTime, Step.RecoveryTime);
}

void UGA_EnemyCombo::OnStrikeStarted()
{
	if (WeaponTrace)
	{
		WeaponTrace->StartTrace(ActiveTraceShape, true);
	}
}

void UGA_EnemyCombo::OnStrikeEnded()
{
	if (WeaponTrace)
	{
		WeaponTrace->StopTrace();
	}
}

void UGA_EnemyCombo::OnRecoveryFinished()
{
	ARPGCharacterBase* TargetCharacter = Cast<ARPGCharacterBase>(ComboTarget.Get());
	const bool bCanChain = (StepIndex + 1) < FMath::Min(GetMaxSteps(), ComboSteps.Num());
	const bool bTargetValid = IsValid(TargetCharacter) && TargetCharacter->GetHealth() > 0.f && ARPGCharacterBase::AreHostile(EnemyCharacter, TargetCharacter);
	const bool bTargetInChainRange = bTargetValid && FVector::DistXY(TargetCharacter->GetActorLocation(), EnemyCharacter->GetActorLocation()) <= ChainRange;

	if (bCanChain && bTargetInChainRange)
	{
		++StepIndex;
		PlayStep();
		return;
	}

	StopTimelineMontage();
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_EnemyCombo::OnTimelineInterrupted()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}
