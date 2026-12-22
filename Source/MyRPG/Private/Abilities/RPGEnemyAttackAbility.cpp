#include "Abilities/RPGEnemyAttackAbility.h"

#include "AI/RPGEnemyBase.h"
#include "Abilities/RPGAbilitySystemComponent.h"
#include "Combat/RPGWeaponTraceComponent.h"
#include "Combat/RPGEnemyStaggerComponent.h"
#include "RPGCharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "GameplayEffect.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const float PerFrameTimerRate = 1.f / 240.f;
}

URPGEnemyAttackAbility::URPGEnemyAttackAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;
	DamageEffect = TSoftClassPtr<UGameplayEffect>(FSoftObjectPath(TEXT("/Game/Ability/Effects/GE_Damage.GE_Damage_C")));
}

void URPGEnemyAttackAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	const bool bApplyCooldown = !bWasCancelled && ShouldApplyCooldownOnNormalEnd();
	const int32 AbilityLevel = GetAbilityLevel();
	URPGAbilitySystemComponent* RPGASC = Cast<URPGAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo());
	const float CooldownDuration = bApplyCooldown ? ResolveCooldownDuration() : 0.f;

	StopStrikeTimeline();
	StopTimelineMontage();
	SetSuperArmor(false);
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	if (bApplyCooldown && RPGASC && CooldownTag.IsValid() && !RPGASC->IsOnTagCooldown(CooldownTag))
	{
		const UGameplayEffect* CooldownGE = GetCooldownGameplayEffect();
		const TSubclassOf<UGameplayEffect> CooldownGEClass = CooldownGE ? TSubclassOf<UGameplayEffect>(CooldownGE->GetClass()) : nullptr;
		RPGASC->ApplyTagCooldown(CooldownTag, CooldownDuration, CooldownGEClass, AbilityLevel);
	}
}

const FGameplayTagContainer* URPGEnemyAttackAbility::GetCooldownTags() const
{
	TempCooldownTags.Reset();
	const FGameplayTagContainer* ParentTags = Super::GetCooldownTags();
	if (ParentTags)
	{
		TempCooldownTags.AppendTags(*ParentTags);
	}
	if (CooldownTag.IsValid())
	{
		TempCooldownTags.AddTag(CooldownTag);
	}
	return TempCooldownTags.Num() > 0 ? &TempCooldownTags : nullptr;
}

bool URPGEnemyAttackAbility::CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CheckCooldown(Handle, ActorInfo, OptionalRelevantTags))
	{
		return false;
	}
	if (CooldownTag.IsValid())
	{
		const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : GetAbilitySystemComponentFromActorInfo();
		if (const URPGAbilitySystemComponent* RPGASC = Cast<URPGAbilitySystemComponent>(ASC))
		{
			if (RPGASC->IsOnTagCooldown(CooldownTag))
			{
				if (OptionalRelevantTags)
				{
					OptionalRelevantTags->AddTag(CooldownTag);
				}
				return false;
			}
		}
	}
	return true;
}

void URPGEnemyAttackAbility::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (CooldownTag.IsValid() && ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		if (URPGAbilitySystemComponent* RPGASC = Cast<URPGAbilitySystemComponent>(ActorInfo->AbilitySystemComponent.Get()))
		{
			const UGameplayEffect* CooldownGE = GetCooldownGameplayEffect();
			if (CooldownGE)
			{
				const float Duration = ResolveCooldownDuration();
				RPGASC->ApplyTagCooldown(CooldownTag, Duration, TSubclassOf<UGameplayEffect>(CooldownGE->GetClass()), GetAbilityLevel(Handle, ActorInfo));
				return;
			}
		}
	}
	Super::ApplyCooldown(Handle, ActorInfo, ActivationInfo);
}

float URPGEnemyAttackAbility::ResolveCooldownDuration() const
{
	if (DefaultCooldownDuration <= 0.f)
	{
		return 0.f;
	}
	return DefaultCooldownDuration + (DefaultCooldownJitter > 0.f ? FMath::FRandRange(0.f, DefaultCooldownJitter) : 0.f);
}

bool URPGEnemyAttackAbility::InitializeEnemyContext()
{
	EnemyCharacter = Cast<ARPGEnemyBase>(GetAvatarActorFromActorInfo());
	WeaponTrace = EnemyCharacter ? EnemyCharacter->GetWeaponTraceComponent() : nullptr;
	if (!CachedDamageEffect && !DamageEffect.IsNull())
	{
		CachedDamageEffect = DamageEffect.LoadSynchronous();
	}
	return EnemyCharacter != nullptr;
}

UAnimInstance* URPGEnemyAttackAbility::GetOwnerAnimInstance() const
{
	ACharacter* Avatar = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	USkeletalMeshComponent* Mesh = Avatar ? Avatar->GetMesh() : nullptr;
	return Mesh ? Mesh->GetAnimInstance() : nullptr;
}

UAnimMontage* URPGEnemyAttackAbility::PlayRuntimeMontage(UAnimSequence* Animation, FName SlotName, float BlendIn, float BlendOut, float PlayRate)
{
	UAnimInstance* Anim = GetOwnerAnimInstance();
	if (!Anim || !Animation || SlotName == NAME_None)
	{
		return nullptr;
	}
	return Anim->PlaySlotAnimationAsDynamicMontage(Animation, SlotName, BlendIn, BlendOut, PlayRate, 1, BlendOut, 0.f);
}

void URPGEnemyAttackAbility::BeginStrike(UAnimSequence* Animation, FName SlotName, float InStrikeMontageTime, float InActiveMontageTime, float InTelegraphTime, float InRecoveryTime)
{
	StrikeMontageTime = FMath::Max(0.f, InStrikeMontageTime);
	ActiveMontageTime = FMath::Max(StrikeMontageTime, InActiveMontageTime);
	RecoveryTime = FMath::Max(0.f, InRecoveryTime);
	bStrikeStarted = false;
	bRecoveryStarted = false;
	bTimelineActive = true;

	const float WindupRate = (StrikeMontageTime > KINDA_SMALL_NUMBER && InTelegraphTime > KINDA_SMALL_NUMBER) ? StrikeMontageTime / InTelegraphTime : 1.f;
	TimelineMontage = PlayRuntimeMontage(Animation, SlotName, MontageBlendIn, MontageBlendOut, WindupRate);

	UWorld* World = GetWorld();
	if (!TimelineMontage || !World)
	{
		bTimelineActive = false;
		UE_LOG(LogMyRPG, Warning, TEXT("%s: cannot play attack animation, check the animation and slot name on %s"), *GetNameSafe(EnemyCharacter), *GetClass()->GetPathName());
		OnTimelineInterrupted();
		return;
	}

	if (bSuperArmorDuringWindup)
	{
		SetSuperArmor(true);
	}
	StartPerFrameTimer(TimelineTimerHandle, FTimerDelegate::CreateUObject(this, &URPGEnemyAttackAbility::TickTimeline));
}

void URPGEnemyAttackAbility::StartPerFrameTimer(FTimerHandle& Handle, FTimerDelegate Delegate)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManagerTimerParameters TimerParams;
	TimerParams.bLoop = true;
	TimerParams.bMaxOncePerFrame = true;
	TimerParams.FirstDelay = 0.f;
	World->GetTimerManager().SetTimer(Handle, Delegate, PerFrameTimerRate, TimerParams);
}

void URPGEnemyAttackAbility::StopStrikeTimeline()
{
	bTimelineActive = false;
	bStrikeStarted = false;
	bRecoveryStarted = false;
	bTelegraphActive = false;
	if (UWorld* World = GetWorld())
	{
		FTimerManager& Timers = World->GetTimerManager();
		Timers.ClearTimer(TimelineTimerHandle);
		Timers.ClearTimer(RecoveryTimerHandle);
	}
}

void URPGEnemyAttackAbility::StopTimelineMontage()
{
	UAnimInstance* Anim = GetOwnerAnimInstance();
	if (Anim && TimelineMontage && Anim->Montage_IsActive(TimelineMontage))
	{
		Anim->Montage_Stop(MontageBlendOut, TimelineMontage);
	}
}

void URPGEnemyAttackAbility::TickTimeline()
{
	if (!bTimelineActive || bRecoveryStarted || !TimelineMontage)
	{
		return;
	}

	UWorld* World = GetWorld();
	UAnimInstance* Anim = GetOwnerAnimInstance();
	const bool bPlaying = Anim && Anim->Montage_IsActive(TimelineMontage);
	if (!bStrikeStarted && !bPlaying)
	{
		bTimelineActive = false;
		OnTimelineInterrupted();
		return;
	}

	const float Position = bPlaying ? Anim->Montage_GetPosition(TimelineMontage) : 0.f;
	if (!bStrikeStarted)
	{
		const float DeltaTime = World ? World->GetDeltaSeconds() : 0.f;
		UpdateWindupRotation(DeltaTime);
		if (bTelegraphActive)
		{
			UpdateTelegraph(DeltaTime);
		}
		if (Position < StrikeMontageTime)
		{
			return;
		}
		bStrikeStarted = true;
		if (bSuperArmorDuringStrike)
		{
			SetSuperArmor(true);
		}
		Anim->Montage_SetPlayRate(TimelineMontage, StrikePlayRate);
		OnStrikeStarted();
	}

	if (bPlaying && Position < ActiveMontageTime)
	{
		return;
	}

	bTelegraphActive = false;

	bRecoveryStarted = true;
	OnStrikeEnded();
	SetSuperArmor(false);
	OnRecoveryStarted();

	if (World && RecoveryTime > 0.f)
	{
		World->GetTimerManager().SetTimer(RecoveryTimerHandle, FTimerDelegate::CreateUObject(this, &URPGEnemyAttackAbility::HandleRecoveryFinished), RecoveryTime, false, RecoveryTime);
	}
	else
	{
		HandleRecoveryFinished();
	}
}

void URPGEnemyAttackAbility::HandleRecoveryFinished()
{
	bTimelineActive = false;
	OnRecoveryFinished();
}

FVector URPGEnemyAttackAbility::GetTrackingDirection() const
{
	FVector Direction = EnemyCharacter ? EnemyCharacter->GetActorForwardVector() : FVector::ForwardVector;
	if (AActor* Target = EnemyCharacter ? EnemyCharacter->GetCombatTarget() : nullptr)
	{
		Direction = Target->GetActorLocation() - EnemyCharacter->GetActorLocation();
	}
	Direction.Z = 0.f;
	if (Direction.SizeSquared2D() < KINDA_SMALL_NUMBER && EnemyCharacter)
	{
		Direction = EnemyCharacter->GetActorForwardVector();
		Direction.Z = 0.f;
	}
	return Direction.GetSafeNormal2D();
}

void URPGEnemyAttackAbility::UpdateWindupRotation(float DeltaTime)
{
	if (DeltaTime <= 0.f || bTelegraphLocked || !EnemyCharacter)
	{
		return;
	}

	const FVector Direction = GetTrackingDirection();
	if (Direction.SizeSquared2D() < KINDA_SMALL_NUMBER)
	{
		return;
	}

	FRotator Current = EnemyCharacter->GetActorRotation();
	Current.Pitch = 0.f;
	Current.Roll = 0.f;
	const FRotator NewRotation = FMath::RInterpConstantTo(Current, Direction.Rotation(), DeltaTime, WindupTurnRate);
	EnemyCharacter->SetActorRotation(NewRotation);

	if (AAIController* AIController = EnemyCharacter->GetController<AAIController>())
	{
		AIController->SetControlRotation(NewRotation);
	}
}

void URPGEnemyAttackAbility::SetSuperArmor(bool bEnabled)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	URPGEnemyStaggerComponent* Stagger = EnemyCharacter ? EnemyCharacter->GetStaggerComponent() : nullptr;
	if (!ASC || !Stagger)
	{
		return;
	}

	if (bEnabled && !bSuperArmorActive)
	{
		Stagger->AddSuperArmorSource(GetClass()->GetFName());
		bSuperArmorActive = true;
	}
	else if (!bEnabled && bSuperArmorActive)
	{
		Stagger->RemoveSuperArmorSource(GetClass()->GetFName());
		bSuperArmorActive = false;
	}
}

void URPGEnemyAttackAbility::Telegraph(float Duration, bool bDirectional)
{
	if (!EnemyCharacter)
	{
		return;
	}

	bDirectionalTelegraph = bDirectional;
	TelegraphDuration = FMath::Max(0.f, Duration);
	TelegraphElapsed = 0.f;
	TelegraphDirection = GetTrackingDirection();
	bTelegraphActive = TelegraphDuration > 0.f;
	bTelegraphLocked = false;

	if (bDirectionalTelegraph)
	{
		if (AAIController* AIController = EnemyCharacter->GetController<AAIController>())
		{
			AIController->ClearFocus(EAIFocusPriority::Gameplay);
			AIController->ClearFocus(EAIFocusPriority::Default);
		}
	}
}

void URPGEnemyAttackAbility::UpdateTelegraph(float DeltaTime)
{
	if (!bTelegraphActive || !EnemyCharacter || DeltaTime < 0.f)
	{
		return;
	}

	TelegraphElapsed += DeltaTime;
	if (!bTelegraphLocked)
	{
		const FVector Direction = GetTrackingDirection();
		if (Direction.SizeSquared2D() >= KINDA_SMALL_NUMBER)
		{
			TelegraphDirection = Direction.GetSafeNormal2D();
		}
		if (bDirectionalTelegraph && TelegraphDuration - TelegraphElapsed <= TelegraphLockTime)
		{
			bTelegraphLocked = true;
			OnTelegraphLocked();
		}
	}

	if (TelegraphElapsed >= TelegraphDuration)
	{
		bTelegraphActive = false;
	}
}

void URPGEnemyAttackAbility::ApplyDamageTo(ARPGCharacterBase* Target, float Damage, const FHitResult& Hit)
{
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetASC = Target ? Target->GetAbilitySystemComponent() : nullptr;
	if (!CachedDamageEffect && !DamageEffect.IsNull())
	{
		CachedDamageEffect = DamageEffect.LoadSynchronous();
	}
	TSubclassOf<UGameplayEffect> EffectClass = CachedDamageEffect;
	if (!SourceASC || !TargetASC || !EffectClass || Damage <= 0.f)
	{
		return;
	}

	FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
	Context.AddSourceObject(EnemyCharacter);
	Context.AddHitResult(Hit, true);
	FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(EffectClass, GetAbilityLevel(), Context);
	if (!SpecHandle.IsValid())
	{
		return;
	}
	SpecHandle.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName(TEXT("Data.Damage"))), Damage);
	SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
}
