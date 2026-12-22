#include "RPGCombatFeelComponent.h"

#include "RPGCharacterBase.h"
#include "RPGPresentationSettings.h"
#include "Abilities/RPGAttributeSet.h"
#include "UI/RPGDamageNumberWidgetBase.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Camera/CameraShakeBase.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"

URPGCombatFeelComponent::URPGCombatFeelComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void URPGCombatFeelComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ARPGCharacterBase>(GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	if (URPGAttributeSet* Attributes = OwnerCharacter->GetAttributeSet())
	{
		Attributes->OnDamageApplied.AddUObject(this, &URPGCombatFeelComponent::HandleDamageFeel);
		Attributes->OnOutOfHealth.AddUObject(this, &URPGCombatFeelComponent::HandleDeathFeel);
	}

	const URPGPresentationSettings* Settings = URPGPresentationSettings::Get();
	HitImpactFX = Settings->HitImpactFX.LoadSynchronous();
	DeathFX = Settings->DeathFX.LoadSynchronous();
	HitSound = Settings->HitSound.LoadSynchronous();
	DeathSound = Settings->DeathSound.LoadSynchronous();
	HitShakeLightClass = Settings->HitShakeLight.LoadSynchronous();
	HitShakeHeavyClass = Settings->HitShakeHeavy.LoadSynchronous();
	DeathShakeClass = Settings->DeathShake.LoadSynchronous();
	DamageNumberClass = Settings->DamageNumberWidgetClass.LoadSynchronous();
}

void URPGCombatFeelComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RestoreHitStop();
	Super::EndPlay(EndPlayReason);
}

void URPGCombatFeelComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bHitStopActive)
	{
		const UWorld* World = GetWorld();
		if (World && World->GetRealTimeSeconds() >= HitStopEndRealTime)
		{
			RestoreHitStop();
		}
	}
}

bool URPGCombatFeelComponent::IsLocalPlayerCharacter(const ARPGCharacterBase* Who)
{
	return Who && Who->IsLocallyControlled() && Who->IsPlayerControlled();
}

void URPGCombatFeelComponent::HandleDamageFeel(float DamageAmount, const FHitResult& HitInfo, const FGameplayTagContainer& DamageTags, ARPGCharacterBase* InstigatorCharacter, AActor* DamageCauser)
{
	if (!OwnerCharacter || DamageAmount <= 0.0f)
	{
		return;
	}

	const URPGPresentationSettings* Settings = URPGPresentationSettings::Get();
	const bool bHeavy = DamageAmount >= Settings->HeavyHitDamageThreshold;
	const bool bOwnerIsLocalPlayer = IsLocalPlayerCharacter(OwnerCharacter);
	const bool bInstigatorIsLocalPlayer = IsLocalPlayerCharacter(InstigatorCharacter);
	const bool bLocalInvolvement = bOwnerIsLocalPlayer || bInstigatorIsLocalPlayer;

	const FVector ImpactLocation = !HitInfo.ImpactPoint.IsNearlyZero()
		? FVector(HitInfo.ImpactPoint)
		: OwnerCharacter->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);

	if (HitImpactFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, HitImpactFX, ImpactLocation);
	}

	if (HitSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HitSound, ImpactLocation);
	}

	if (bSpawnDamageNumbers && DamageNumberClass && (!bOwnerIsLocalPlayer || Settings->bShowDamageNumbersOnPlayer))
	{
		SpawnDamageNumber(DamageAmount, ImpactLocation, bHeavy);
	}

	if (bOwnerIsLocalPlayer)
	{
		PlayShake(bHeavy ? HitShakeHeavyClass : HitShakeLightClass, Settings->VictimShakeScale * ShakeScale);
	}
	else if (bInstigatorIsLocalPlayer)
	{
		PlayShake(HitShakeLightClass, Settings->AttackerShakeScale * ShakeScale);
	}

	if (bLocalInvolvement && HitStopScale > 0.0f)
	{
		const float Duration = bHeavy ? Settings->HeavyHitStopDuration : Settings->HitStopDuration;
		ApplyHitStop(InstigatorCharacter, Duration);
	}

	if (KnockbackScale > 0.0f && OwnerCharacter->GetHealth() > 0.0f && OwnerCharacter->HasAuthority() && InstigatorCharacter)
	{
		FVector Direction = OwnerCharacter->GetActorLocation() - InstigatorCharacter->GetActorLocation();
		Direction.Z = 0.0f;
		if (Direction.IsNearlyZero())
		{
			Direction = -OwnerCharacter->GetActorForwardVector();
			Direction.Z = 0.0f;
		}
		Direction = Direction.GetSafeNormal();
		Direction.Z = Settings->KnockbackUpBias;
		const float Strength = (bHeavy ? Settings->HeavyKnockbackStrength : Settings->KnockbackStrength) * KnockbackScale;
		OwnerCharacter->LaunchCharacter(Direction * Strength, false, false);
	}
}

void URPGCombatFeelComponent::HandleDeathFeel()
{
	if (!OwnerCharacter)
	{
		return;
	}

	RestoreHitStop();

	const URPGPresentationSettings* Settings = URPGPresentationSettings::Get();
	const FVector DeathLocation = OwnerCharacter->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);

	if (DeathFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, DeathFX, DeathLocation);
	}
	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, DeathLocation);
	}

	if (IsLocalPlayerCharacter(OwnerCharacter))
	{
		PlayShake(DeathShakeClass, Settings->VictimShakeScale * ShakeScale);
	}
}

void URPGCombatFeelComponent::SpawnDamageNumber(float DamageAmount, const FVector& WorldAnchor, bool bHeavy)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}
	URPGDamageNumberWidgetBase* Number = CreateWidget<URPGDamageNumberWidgetBase>(PC, DamageNumberClass);
	if (!Number)
	{
		return;
	}
	Number->DamageAmount = DamageAmount;
	Number->WorldAnchor = WorldAnchor;
	Number->bHeavyHit = bHeavy;
	Number->AddToViewport();
}

void URPGCombatFeelComponent::PlayShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale)
{
	if (!ShakeClass || Scale <= 0.0f)
	{
		return;
	}
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->ClientStartCameraShake(ShakeClass, Scale);
	}
}

void URPGCombatFeelComponent::ApplyHitStop(ARPGCharacterBase* Other, float Duration)
{
	UWorld* World = GetWorld();
	if (!World || Duration <= 0.0f || !OwnerCharacter)
	{
		return;
	}

	if (bHitStopActive)
	{
		RestoreHitStop();
	}

	const float Dilation = URPGPresentationSettings::Get()->HitStopTimeDilation;
	OwnerCharacter->CustomTimeDilation = Dilation;
	if (Other && Other != OwnerCharacter)
	{
		Other->CustomTimeDilation = Dilation;
		HitStopPartner = Other;
	}

	HitStopEndRealTime = World->GetRealTimeSeconds() + Duration * HitStopScale;
	bHitStopActive = true;
	SetComponentTickEnabled(true);
}

void URPGCombatFeelComponent::RestoreHitStop()
{
	if (!bHitStopActive)
	{
		return;
	}
	if (OwnerCharacter)
	{
		OwnerCharacter->CustomTimeDilation = 1.0f;
	}
	if (AActor* Partner = HitStopPartner.Get())
	{
		Partner->CustomTimeDilation = 1.0f;
	}
	HitStopPartner = nullptr;
	bHitStopActive = false;
	SetComponentTickEnabled(false);
}
