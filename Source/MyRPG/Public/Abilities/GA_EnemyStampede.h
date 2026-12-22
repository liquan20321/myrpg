#pragma once

#include "CoreMinimal.h"
#include "Abilities/RPGEnemyAttackAbility.h"
#include "GA_EnemyStampede.generated.h"

class UCharacterMovementComponent;
class UAnimMontage;
class UAnimSequence;

UCLASS(Abstract)
class MYRPG_API UGA_EnemyStampede : public URPGEnemyAttackAbility
{
	GENERATED_BODY()

protected:
	UGA_EnemyStampede();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual void OnTelegraphLocked() override;
	virtual bool ShouldApplyCooldownOnNormalEnd() const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Stampede")
	TSoftObjectPtr<UAnimSequence> WindupAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Stampede")
	TSoftObjectPtr<UAnimSequence> ChargeAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Stampede")
	TSoftObjectPtr<UAnimSequence> ImpactAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Stampede")
	TSoftObjectPtr<UAnimSequence> MissAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede")
	FName AnimSlotName;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float TelegraphTime = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float DashSpeed = 1800.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float MinDashDistance = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float MaxDashDistance = 1400.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float Overshoot = 250.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float MaxDashTime = 0.9f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float HitReach = 60.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float HitDamage = 1.5f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float KnockUpVelocity = 600.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float KnockBackVelocity = 250.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float HitRecoveryTime = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Stampede", meta = (ClampMin = "0"))
	float MissRecoveryTime = 1.f;

private:
	void StartDash();
	void TickStampede();
	void FinishDash(bool bHit);
	void HandleRecoveryFinished();
	void RestoreMovement();
	void UpdateDashPlan();
	ARPGCharacterBase* FindDashHit();

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> Movement;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> WindupMontage;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ChargeMontage;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ARPGCharacterBase>> HitActors;

	FTimerHandle StampedeTimerHandle;
	FTimerHandle RecoveryTimerHandle;
	FVector DashOrigin = FVector::ZeroVector;
	FVector DashDirection = FVector::ZeroVector;
	float DashDistance = 0.f;
	float ScaledTelegraphTime = 0.f;
	float HitRadius = 120.f;
	float SavedMaxWalkSpeed = 0.f;
	float SavedMaxAcceleration = 0.f;
	float SavedBrakingDeceleration = 0.f;
	float LastTickTime = 0.f;
	float PhaseElapsed = 0.f;
	float BlockedTime = 0.f;
		bool bMovementModified = false;
		bool bWindupActive = false;
		bool bDashActive = false;
		bool bDashStarted = false;
	};
