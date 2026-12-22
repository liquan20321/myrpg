#include "Abilities/GA_EnemyRoar.h"

#include "AI/RPGEnemyBase.h"
#include "GameplayTags.h"
#include "RPGCharacterBase.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

UGA_EnemyRoar::UGA_EnemyRoar()
{
	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Roar")));
	SetAssetTags(AssetTags);
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Roar")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Melee")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Charge")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Status.SuperArmor")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Status.Stagger")));
	CooldownTag = FGameplayTag::RequestGameplayTag(TEXT("Cooldown.Ability.Enemy.Roar"));
	bSuperArmorDuringWindup = true;
	DefaultCooldownDuration = 12.f;
}

void UGA_EnemyRoar::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!InitializeEnemyContext() || !HasAuthority(&ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAnimSequence* Roar = RoarAnimation.LoadSynchronous();
	if (!Roar)
	{
		UE_LOG(LogMyRPG, Warning, TEXT("%s: roar animation is not set"), *GetName());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const float ScaledTelegraphTime = TelegraphTime * EnemyCharacter->GetAttackPaceScale();
	Telegraph(ScaledTelegraphTime, false);
	BeginStrike(Roar, AnimSlotName, RoarMontageTime, RoarMontageTime + 0.1f, ScaledTelegraphTime, RecoveryTime);
}

void UGA_EnemyRoar::OnStrikeStarted()
{
	ReleaseRoar();
}

void UGA_EnemyRoar::ReleaseRoar()
{
	UWorld* World = GetWorld();
	if (!World || !EnemyCharacter)
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionShape Shape = FCollisionShape::MakeSphere(RoarRadius);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RPGRoarRelease), false, EnemyCharacter);
	World->OverlapMultiByObjectType(Overlaps, EnemyCharacter->GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), Shape, Params);

	TArray<ARPGCharacterBase*> Victims;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ARPGCharacterBase* Target = Cast<ARPGCharacterBase>(Overlap.GetActor());
		if (!Target || Target->GetHealth() <= 0.f || Victims.Contains(Target) || !ARPGCharacterBase::AreHostile(EnemyCharacter, Target))
		{
			continue;
		}
		Victims.Add(Target);

		FHitResult Hit(Target, nullptr, Target->GetActorLocation(), EnemyCharacter->GetActorForwardVector());
		ApplyDamageTo(Target, RoarDamage, Hit);

		const FVector Away = (Target->GetActorLocation() - EnemyCharacter->GetActorLocation()).GetSafeNormal2D();
		Target->LaunchCharacter(FVector(Away.X, Away.Y, 0.f) * KnockBackVelocity + FVector(0.f, 0.f, KnockUpVelocity), true, true);
	}
}

void UGA_EnemyRoar::OnRecoveryFinished()
{
	StopTimelineMontage();
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
