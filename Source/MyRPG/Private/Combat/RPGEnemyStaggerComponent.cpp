#include "Combat/RPGEnemyStaggerComponent.h"
#include "GameplayTags.h"
#include "RPGCharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "Data/RPGDataAssets.h"
#include "MyRPG.h"

URPGEnemyStaggerComponent::URPGEnemyStaggerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool URPGEnemyStaggerComponent::IsStaggered() const
{
	if (const UAbilitySystemComponent* ASC = GetOwnerAbilitySystem())
	{
		return ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("Status.Stagger")));
	}
	return false;
}

bool URPGEnemyStaggerComponent::HasSuperArmor() const
{
	return SuperArmorSources.Num() > 0;
}

void URPGEnemyStaggerComponent::AddSuperArmorSource(FName SourceId)
{
	SuperArmorSources.Add(SourceId);
	UpdateSuperArmorTag();
}

void URPGEnemyStaggerComponent::RemoveSuperArmorSource(FName SourceId)
{
	SuperArmorSources.Remove(SourceId);
	UpdateSuperArmorTag();
}

void URPGEnemyStaggerComponent::ClearSuperArmorSources()
{
	SuperArmorSources.Reset();
	UpdateSuperArmorTag();
}

bool URPGEnemyStaggerComponent::NotifyDamaged(float DamageAmount, ARPGCharacterBase* InstigatorCharacter)
{
	UWorld* World = GetWorld();
	if (!World || HasSuperArmor())
	{
		return false;
	}

	const float Now = World->GetTimeSeconds();
	const float IdleTime = FMath::Max(0.f, Now - LastPoiseDamageTime);
	LastPoiseDamageTime = Now;
	PoiseDamage = FMath::Max(0.f, PoiseDamage - IdleTime * PoiseDecayRate);
	PoiseDamage += FMath::Max(0.f, DamageAmount);
	const bool bBreakReady = !bHasStaggerTriggered || (Now - LastStaggerTime) >= PoiseBreakCooldown;
	if (PoiseDamage >= PoiseBreakThreshold && bBreakReady)
	{
		BreakPoise(InstigatorCharacter);
		return false;
	}

	if (Now - LastHitReactTime >= HitReactMinInterval)
	{
		LastHitReactTime = Now;
		return true;
	}
	return false;
}

void URPGEnemyStaggerComponent::Reset()
{
	PoiseDamage = 0.f;
	LastPoiseDamageTime = 0.f;
	LastStaggerTime = 0.f;
	LastHitReactTime = 0.f;
	bHasStaggerTriggered = false;
}

void URPGEnemyStaggerComponent::ClearStaggerTag()
{
	if (UAbilitySystemComponent* ASC = GetOwnerAbilitySystem())
	{
		FGameplayTagContainer StaggerTags;
		StaggerTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Status.Stagger")));
		ASC->RemoveActiveEffectsWithGrantedTags(StaggerTags);
	}
}

UAbilitySystemComponent* URPGEnemyStaggerComponent::GetOwnerAbilitySystem() const
{
	const ARPGCharacterBase* Owner = GetOwner<ARPGCharacterBase>();
	return Owner ? Owner->GetAbilitySystemComponent() : nullptr;
}

void URPGEnemyStaggerComponent::UpdateSuperArmorTag()
{
	UAbilitySystemComponent* ASC = GetOwnerAbilitySystem();
	if (!ASC)
	{
		return;
	}
	if (SuperArmorSources.Num() > 0)
	{
		ASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("Status.SuperArmor")));
	}
	else
	{
		ASC->RemoveLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("Status.SuperArmor")));
	}
}

ERPGHitReactDirection URPGEnemyStaggerComponent::ResolveHitReactDirection(const ARPGCharacterBase* InstigatorCharacter) const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return ERPGHitReactDirection::Front;
	}

	FVector Direction = -Owner->GetActorForwardVector();
	if (InstigatorCharacter)
	{
		Direction = InstigatorCharacter->GetActorLocation() - Owner->GetActorLocation();
	}
	Direction.Z = 0.f;
	Direction = Direction.GetSafeNormal2D();

	const float ForwardDot = FVector::DotProduct(Owner->GetActorForwardVector(), Direction);
	if (ForwardDot >= 0.34f)
	{
		return ERPGHitReactDirection::Front;
	}
	if (ForwardDot <= -0.34f)
	{
		return ERPGHitReactDirection::Back;
	}
	if (FVector::DotProduct(Owner->GetActorRightVector(), Direction) > 0.f)
	{
		return ERPGHitReactDirection::Right;
	}
	return ERPGHitReactDirection::Left;
}

void URPGEnemyStaggerComponent::BreakPoise(ARPGCharacterBase* InstigatorCharacter)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	const float StaggerDuration = PoiseStaggerDuration;
	PoiseDamage = 0.f;
	LastStaggerTime = Now;
	bHasStaggerTriggered = true;

	if (UAbilitySystemComponent* ASC = GetOwnerAbilitySystem())
	{
		FGameplayTagContainer CancelTags;
		CancelTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy")));
		ASC->CancelAbilities(&CancelTags);

		if (StaggerDuration > 0.f)
		{
			const URPGSettings* Settings = URPGSettings::Get();
			UClass* StaggerEffect = (Settings && !Settings->DefaultStaggerEffect.IsNull()) ? Settings->DefaultStaggerEffect.LoadSynchronous() : nullptr;
			if (StaggerEffect)
			{
				FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
				EffectContext.AddSourceObject(GetOwner());
				const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(StaggerEffect, 1.f, EffectContext);
				if (SpecHandle.IsValid())
				{
					static const FGameplayTag DataStaggerDurationTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Data.StaggerDuration")), false);
					if (DataStaggerDurationTag.IsValid())
					{
						SpecHandle.Data->SetSetByCallerMagnitude(DataStaggerDurationTag, StaggerDuration);
					}
					ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
				}
			}
			else
			{
				UE_LOG(LogMyRPG, Warning, TEXT("%s: DefaultStaggerEffect is not set, stagger will not apply Status.Stagger"), *GetNameSafe(GetOwner()));
			}
		}
		else
		{
			ClearStaggerTag();
		}
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (OwnerPawn)
	{
		if (AAIController* AIController = OwnerPawn->GetController<AAIController>())
		{
			AIController->StopMovement();
		}
	}

	OnPoiseBroken.Broadcast(ResolveHitReactDirection(InstigatorCharacter), InstigatorCharacter);
}
