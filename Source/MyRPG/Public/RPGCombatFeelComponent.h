#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "RPGCombatFeelComponent.generated.h"

class ARPGCharacterBase;
class UNiagaraSystem;
class USoundBase;
class UCameraShakeBase;
class URPGDamageNumberWidgetBase;
struct FHitResult;

UCLASS(ClassGroup = (RPG), meta = (BlueprintSpawnableComponent))
class MYRPG_API URPGCombatFeelComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URPGCombatFeelComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Feel", meta = (ClampMin = "0"))
	float ShakeScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Feel", meta = (ClampMin = "0"))
	float KnockbackScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Feel", meta = (ClampMin = "0"))
	float HitStopScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Feel")
	bool bSpawnDamageNumbers = true;

protected:
	void HandleDamageFeel(float DamageAmount, const FHitResult& HitInfo, const FGameplayTagContainer& DamageTags, ARPGCharacterBase* InstigatorCharacter, AActor* DamageCauser);
	void HandleDeathFeel();

	void SpawnDamageNumber(float DamageAmount, const FVector& WorldAnchor, bool bHeavy);
	void PlayShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale);
	void ApplyHitStop(ARPGCharacterBase* Other, float Duration);
	void RestoreHitStop();
	static bool IsLocalPlayerCharacter(const ARPGCharacterBase* Who);

	UPROPERTY()
	TObjectPtr<ARPGCharacterBase> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> HitImpactFX;
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> DeathFX;
	UPROPERTY()
	TObjectPtr<USoundBase> HitSound;
	UPROPERTY()
	TObjectPtr<USoundBase> DeathSound;
	UPROPERTY()
	TSubclassOf<UCameraShakeBase> HitShakeLightClass;
	UPROPERTY()
	TSubclassOf<UCameraShakeBase> HitShakeHeavyClass;
	UPROPERTY()
	TSubclassOf<UCameraShakeBase> DeathShakeClass;
	UPROPERTY()
	TSubclassOf<URPGDamageNumberWidgetBase> DamageNumberClass;

	TWeakObjectPtr<AActor> HitStopPartner;
	double HitStopEndRealTime = 0.0;
	bool bHitStopActive = false;
};
