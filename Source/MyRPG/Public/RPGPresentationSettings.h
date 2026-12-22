#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "RPGPresentationSettings.generated.h"

class UCameraShakeBase;
class UNiagaraSystem;
class USoundBase;
class URPGDamageNumberWidgetBase;

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "RPG Presentation"))
class MYRPG_API URPGPresentationSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	URPGPresentationSettings();

	static const URPGPresentationSettings* Get() { return GetDefault<URPGPresentationSettings>(); }

	UPROPERTY(config, EditAnywhere, Category = "Camera Shake")
	TSoftClassPtr<UCameraShakeBase> HitShakeLight;

	UPROPERTY(config, EditAnywhere, Category = "Camera Shake")
	TSoftClassPtr<UCameraShakeBase> HitShakeHeavy;

	UPROPERTY(config, EditAnywhere, Category = "Camera Shake")
	TSoftClassPtr<UCameraShakeBase> DeathShake;

	UPROPERTY(config, EditAnywhere, Category = "Camera Shake", meta = (ClampMin = "0"))
	float VictimShakeScale = 1.0f;

	UPROPERTY(config, EditAnywhere, Category = "Camera Shake", meta = (ClampMin = "0"))
	float AttackerShakeScale = 0.5f;

	UPROPERTY(config, EditAnywhere, Category = "Effects")
	TSoftObjectPtr<UNiagaraSystem> HitImpactFX;

	UPROPERTY(config, EditAnywhere, Category = "Effects")
	TSoftObjectPtr<UNiagaraSystem> DeathFX;

	UPROPERTY(config, EditAnywhere, Category = "Effects")
	TSoftObjectPtr<USoundBase> HitSound;

	UPROPERTY(config, EditAnywhere, Category = "Effects")
	TSoftObjectPtr<USoundBase> DeathSound;

	UPROPERTY(config, EditAnywhere, Category = "Damage Numbers")
	TSoftClassPtr<URPGDamageNumberWidgetBase> DamageNumberWidgetClass;

	UPROPERTY(config, EditAnywhere, Category = "Damage Numbers")
	bool bShowDamageNumbersOnPlayer = false;

	UPROPERTY(config, EditAnywhere, Category = "Feel", meta = (ClampMin = "0"))
	float HeavyHitDamageThreshold = 25.0f;

	UPROPERTY(config, EditAnywhere, Category = "Feel", meta = (ClampMin = "0"))
	float HitStopDuration = 0.08f;

	UPROPERTY(config, EditAnywhere, Category = "Feel", meta = (ClampMin = "0"))
	float HeavyHitStopDuration = 0.12f;

	UPROPERTY(config, EditAnywhere, Category = "Feel", meta = (ClampMin = "0.001", ClampMax = "1"))
	float HitStopTimeDilation = 0.05f;

	UPROPERTY(config, EditAnywhere, Category = "Feel", meta = (ClampMin = "0"))
	float KnockbackStrength = 350.0f;

	UPROPERTY(config, EditAnywhere, Category = "Feel", meta = (ClampMin = "0"))
	float HeavyKnockbackStrength = 650.0f;

	UPROPERTY(config, EditAnywhere, Category = "Feel", meta = (ClampMin = "0"))
	float KnockbackUpBias = 0.25f;
};
