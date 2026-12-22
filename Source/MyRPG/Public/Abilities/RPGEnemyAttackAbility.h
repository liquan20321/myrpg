#pragma once

#include "CoreMinimal.h"
#include "Abilities/RPGGameplayAbility.h"
#include "GameplayTagContainer.h"
#include "RPGEnemyAttackAbility.generated.h"

class ARPGCharacterBase;
class ARPGEnemyBase;
class UAnimInstance;
class UAnimMontage;
class UAnimSequence;
class URPGWeaponTraceComponent;
struct FHitResult;

UCLASS(Abstract)
class MYRPG_API URPGEnemyAttackAbility : public URPGGameplayAbility
{
	GENERATED_BODY()

public:
	URPGEnemyAttackAbility();

protected:
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	bool InitializeEnemyContext();
	UAnimInstance* GetOwnerAnimInstance() const;
	UAnimMontage* PlayRuntimeMontage(UAnimSequence* Animation, FName SlotName, float BlendIn, float BlendOut, float PlayRate = 1.f);
	void BeginStrike(UAnimSequence* Animation, FName SlotName, float StrikeMontageTime, float ActiveMontageTime, float TelegraphTime, float RecoveryTime);
	void StopStrikeTimeline();
	void SetSuperArmor(bool bEnabled);
	void Telegraph(float Duration, bool bDirectional);
	void UpdateTelegraph(float DeltaTime);
	void ApplyDamageTo(ARPGCharacterBase* Target, float Damage, const FHitResult& Hit);
	void StopTimelineMontage();
	void UpdateWindupRotation(float DeltaTime);
	void StartPerFrameTimer(FTimerHandle& Handle, FTimerDelegate Delegate);

	bool IsTelegraphLocked() const { return bTelegraphLocked; }
	const FVector& GetTelegraphDirection() const { return TelegraphDirection; }

	virtual FVector GetTrackingDirection() const;

	virtual void OnStrikeStarted() {}
	virtual void OnStrikeEnded() {}
	virtual void OnRecoveryStarted() {}
	virtual void OnRecoveryFinished() {}
	virtual void OnTimelineInterrupted() {}
	virtual void OnTelegraphLocked() {}

	UPROPERTY(Transient)
	TObjectPtr<ARPGEnemyBase> EnemyCharacter;

	UPROPERTY(Transient)
	TObjectPtr<URPGWeaponTraceComponent> WeaponTrace;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> TimelineMontage;

	UPROPERTY(Transient)
	TSubclassOf<UGameplayEffect> CachedDamageEffect;

	mutable FGameplayTagContainer TempCooldownTags;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Attack", meta = (ClampMin = "0"))
	float StrikePlayRate = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Attack", meta = (ClampMin = "0"))
	float MontageBlendIn = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Attack", meta = (ClampMin = "0"))
	float MontageBlendOut = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Attack", meta = (ClampMin = "0"))
	float WindupTurnRate = 240.f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Attack", meta = (ClampMin = "0"))
	float TelegraphLockTime = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Attack")
	bool bSuperArmorDuringWindup = false;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Attack")
	bool bSuperArmorDuringStrike = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Attack|Cooldown")
	FGameplayTag CooldownTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Attack|Cooldown", meta = (ClampMin = "0"))
	float DefaultCooldownDuration = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Attack|Cooldown", meta = (ClampMin = "0"))
	float DefaultCooldownJitter = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Attack")
	TSoftClassPtr<UGameplayEffect> DamageEffect;

	virtual const FGameplayTagContainer* GetCooldownTags() const override;
	virtual bool CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual float ResolveCooldownDuration() const;
	virtual bool ShouldApplyCooldownOnNormalEnd() const { return bStrikeStarted; }

	bool IsTelegraphActive() const { return bTelegraphActive; }

private:
	void TickTimeline();
	void HandleRecoveryFinished();

	FTimerHandle TimelineTimerHandle;
	FTimerHandle RecoveryTimerHandle;
	FVector TelegraphDirection = FVector::ForwardVector;
	float StrikeMontageTime = 0.f;
	float ActiveMontageTime = 0.f;
	float RecoveryTime = 0.f;
	float TelegraphDuration = 0.f;
	float TelegraphElapsed = 0.f;
	bool bStrikeStarted = false;
	bool bRecoveryStarted = false;
	bool bTimelineActive = false;
	bool bSuperArmorActive = false;
	bool bTelegraphActive = false;
	bool bTelegraphLocked = false;
	bool bDirectionalTelegraph = false;
};
