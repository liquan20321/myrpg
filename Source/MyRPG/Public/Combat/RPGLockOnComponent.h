#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RPGLockOnComponent.generated.h"

class ARPGCharacterBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRPGLockOnEvent, AActor*, Target);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRPGUnlockEvent);

UCLASS(ClassGroup = (RPG), meta = (BlueprintSpawnableComponent))
class MYRPG_API URPGLockOnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URPGLockOnComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|LockOn", meta = (ClampMin = "0"))
	float LockRange = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|LockOn", meta = (ClampMin = "0"))
	float BreakRange = 2600.f;

	UPROPERTY(BlueprintAssignable, Category = "RPG|LockOn")
	FRPGLockOnEvent OnLockedOn;

	UPROPERTY(BlueprintAssignable, Category = "RPG|LockOn")
	FRPGUnlockEvent OnUnlocked;

	UFUNCTION(BlueprintCallable, Category = "RPG|LockOn")
	void ToggleLockOn();

	UFUNCTION(BlueprintCallable, Category = "RPG|LockOn")
	bool LockOnTarget(AActor* Target);

	UFUNCTION(BlueprintCallable, Category = "RPG|LockOn")
	void Unlock();

	UFUNCTION(BlueprintPure, Category = "RPG|LockOn")
	bool IsLockedOn() const;

	UFUNCTION(BlueprintPure, Category = "RPG|LockOn")
	AActor* GetLockedTarget() const;

	UFUNCTION(BlueprintPure, Category = "RPG|LockOn")
	AActor* FindNearestTarget() const;

	UFUNCTION(BlueprintPure, Category = "RPG|LockOn")
	FRotator GetLockOnAimRotation() const;

private:
	ARPGCharacterBase* GetOwnerCharacter() const;
	bool IsValidTarget(const ARPGCharacterBase* Candidate) const;
	void SetLockedTarget(ARPGCharacterBase* NewTarget);

	UPROPERTY()
	TObjectPtr<ARPGCharacterBase> LockedTarget;
};
