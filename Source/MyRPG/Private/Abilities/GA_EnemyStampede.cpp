#include "Abilities/GA_EnemyStampede.h"

#include "AI/RPGEnemyBase.h"
#include "GameplayTags.h"
#include "RPGCharacterBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "TimerManager.h"

UGA_EnemyStampede::UGA_EnemyStampede()
{
	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Charge")));
	SetAssetTags(AssetTags);
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Charge")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Melee")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Status.SuperArmor")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Status.Stagger")));
	CooldownTag = FGameplayTag::RequestGameplayTag(TEXT("Cooldown.Ability.Enemy.Charge"));
	bSuperArmorDuringWindup = true;
	DefaultCooldownDuration = 6.f;
}

void UGA_EnemyStampede::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	bDashStarted = false;
	if (!InitializeEnemyContext() || !HasAuthority(&ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UWorld* World = GetWorld();
	ACharacter* Avatar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	Movement = Avatar ? Avatar->GetCharacterMovement() : nullptr;
	UAnimSequence* Windup = WindupAnimation.LoadSynchronous();
	if (!World || !Avatar || !Movement || !Windup)
	{
		if (!Windup)
		{
			UE_LOG(LogMyRPG, Warning, TEXT("%s: windup animation is not set"), *GetName());
		}
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	HitRadius = Avatar->GetCapsuleComponent()->GetScaledCapsuleRadius() + HitReach;
	HitActors.Reset();
	DashOrigin = EnemyCharacter->GetActorLocation();
	UpdateDashPlan();

	ScaledTelegraphTime = TelegraphTime * EnemyCharacter->GetAttackPaceScale();
	SetSuperArmor(true);
	WindupMontage = PlayRuntimeMontage(Windup, AnimSlotName, MontageBlendIn, 0.15f);
	Telegraph(ScaledTelegraphTime, true);

	bWindupActive = true;
	PhaseElapsed = 0.f;
	LastTickTime = World->GetTimeSeconds();
	StartPerFrameTimer(StampedeTimerHandle, FTimerDelegate::CreateUObject(this, &UGA_EnemyStampede::TickStampede));
}

void UGA_EnemyStampede::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& Timers = World->GetTimerManager();
		Timers.ClearTimer(StampedeTimerHandle);
		Timers.ClearTimer(RecoveryTimerHandle);
	}
	RestoreMovement();

	UAnimInstance* Anim = GetOwnerAnimInstance();
	if (Anim)
	{
		for (UAnimMontage* Montage : { WindupMontage.Get(), ChargeMontage.Get(), TimelineMontage.Get() })
		{
			if (Montage && Anim->Montage_IsActive(Montage))
			{
				Anim->Montage_Stop(MontageBlendOut, Montage);
			}
		}
	}

	bWindupActive = false;
	bDashActive = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UGA_EnemyStampede::OnTelegraphLocked()
{
	DashDirection = GetTelegraphDirection();
}

bool UGA_EnemyStampede::ShouldApplyCooldownOnNormalEnd() const
{
	return bDashStarted;
}

void UGA_EnemyStampede::UpdateDashPlan()
{
	DashDirection = GetTrackingDirection();
	DashDistance = MinDashDistance;
	if (const AActor* Target = EnemyCharacter->GetCombatTarget())
	{
		DashDistance = FVector::DistXY(EnemyCharacter->GetActorLocation(), Target->GetActorLocation()) + Overshoot;
	}
	DashDistance = FMath::Clamp(DashDistance, MinDashDistance, MaxDashDistance);
}

void UGA_EnemyStampede::TickStampede()
{
	UWorld* World = GetWorld();
	ACharacter* Avatar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!World || !Avatar || !Movement || !EnemyCharacter)
	{
		FinishDash(false);
		return;
	}

	const float Now = World->GetTimeSeconds();
	const float DeltaTime = FMath::Max(0.f, Now - LastTickTime);
	LastTickTime = Now;
	PhaseElapsed += DeltaTime;

	if (bWindupActive)
	{
		UpdateWindupRotation(DeltaTime);
		if (IsTelegraphActive())
		{
			UpdateTelegraph(DeltaTime);
		}
		if (!IsTelegraphLocked())
		{
			UpdateDashPlan();
		}
		if (PhaseElapsed >= ScaledTelegraphTime)
		{
			StartDash();
		}
		return;
	}

	if (!bDashActive)
	{
		return;
	}

	Avatar->AddMovementInput(DashDirection, 1.f);

	if (ARPGCharacterBase* Target = FindDashHit())
	{
		FHitResult Hit(Target, nullptr, Target->GetActorLocation(), DashDirection);
		ApplyDamageTo(Target, HitDamage, Hit);
		Target->LaunchCharacter(FVector(DashDirection.X, DashDirection.Y, 0.f) * KnockBackVelocity + FVector(0.f, 0.f, KnockUpVelocity), true, true);
		FinishDash(true);
		return;
	}

	const float Traveled = FVector::DotProduct(EnemyCharacter->GetActorLocation() - DashOrigin, DashDirection);
	if (Traveled >= DashDistance || PhaseElapsed >= MaxDashTime)
	{
		FinishDash(false);
		return;
	}

	if (Movement->Velocity.SizeSquared2D() < FMath::Square(DashSpeed * 0.2f))
	{
		BlockedTime += DeltaTime;
		if (BlockedTime >= 0.15f)
		{
			FinishDash(false);
		}
	}
	else
	{
		BlockedTime = 0.f;
	}
}

void UGA_EnemyStampede::StartDash()
{
	UWorld* World = GetWorld();
	UAnimInstance* Anim = GetOwnerAnimInstance();
	UAnimSequence* Charge = ChargeAnimation.LoadSynchronous();
	if (!World || !Anim || !Charge || !Movement)
	{
		if (!Charge)
		{
			UE_LOG(LogMyRPG, Warning, TEXT("%s: charge animation is not set"), *GetName());
		}
		FinishDash(false);
		return;
	}

	bWindupActive = false;
	if (WindupMontage && Anim->Montage_IsActive(WindupMontage))
	{
		Anim->Montage_Stop(0.1f, WindupMontage);
	}
	ChargeMontage = PlayRuntimeMontage(Charge, AnimSlotName, 0.1f, MontageBlendOut);
	bDashStarted = true;

	SavedMaxWalkSpeed = Movement->MaxWalkSpeed;
	SavedMaxAcceleration = Movement->MaxAcceleration;
	SavedBrakingDeceleration = Movement->BrakingDecelerationWalking;
	Movement->MaxWalkSpeed = DashSpeed;
	Movement->MaxAcceleration = DashSpeed * 8.f;
	Movement->BrakingDecelerationWalking = DashSpeed * 8.f;
	bMovementModified = true;

	if (DashDirection.SizeSquared2D() < KINDA_SMALL_NUMBER)
	{
		DashDirection = GetTrackingDirection();
	}
	EnemyCharacter->SetActorRotation(DashDirection.Rotation());
	DashOrigin = EnemyCharacter->GetActorLocation();
	PhaseElapsed = 0.f;
	BlockedTime = 0.f;
	bDashActive = true;
}

void UGA_EnemyStampede::FinishDash(bool bHit)
{
	bDashActive = false;
	bWindupActive = false;

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(StampedeTimerHandle);
	}
	if (Movement)
	{
		Movement->StopMovementImmediately();
	}
	RestoreMovement();

	UAnimInstance* Anim = GetOwnerAnimInstance();
	if (Anim && ChargeMontage && Anim->Montage_IsActive(ChargeMontage))
	{
		Anim->Montage_Stop(0.1f, ChargeMontage);
	}
	UAnimSequence* Outro = (bHit ? ImpactAnimation : MissAnimation).LoadSynchronous();
	if (Outro)
	{
		TimelineMontage = PlayRuntimeMontage(Outro, AnimSlotName, 0.1f, MontageBlendOut);
	}

	SetSuperArmor(false);

	const float Recovery = bHit ? HitRecoveryTime : MissRecoveryTime;
	if (World && Recovery > 0.f)
	{
		World->GetTimerManager().SetTimer(RecoveryTimerHandle, FTimerDelegate::CreateUObject(this, &UGA_EnemyStampede::HandleRecoveryFinished), Recovery, false, Recovery);
	}
	else
	{
		HandleRecoveryFinished();
	}
}

void UGA_EnemyStampede::HandleRecoveryFinished()
{
	StopTimelineMontage();
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_EnemyStampede::RestoreMovement()
{
	if (!bMovementModified || !Movement)
	{
		return;
	}
	Movement->MaxWalkSpeed = SavedMaxWalkSpeed;
	Movement->MaxAcceleration = SavedMaxAcceleration;
	Movement->BrakingDecelerationWalking = SavedBrakingDeceleration;
	bMovementModified = false;
}

ARPGCharacterBase* UGA_EnemyStampede::FindDashHit()
{
	UWorld* World = GetWorld();
	if (!World || !EnemyCharacter)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionShape Shape = FCollisionShape::MakeSphere(HitRadius);
	const FVector Center = EnemyCharacter->GetActorLocation() + DashDirection * (HitRadius * 0.5f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RPGStampedeHit), false, EnemyCharacter);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), Shape, Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ARPGCharacterBase* Target = Cast<ARPGCharacterBase>(Overlap.GetActor());
		if (!Target || Target->GetHealth() <= 0.f || HitActors.Contains(Target))
		{
			continue;
		}
		if (!ARPGCharacterBase::AreHostile(EnemyCharacter, Target))
		{
			continue;
		}
		HitActors.Add(Target);
		return Target;
	}
	return nullptr;
}
