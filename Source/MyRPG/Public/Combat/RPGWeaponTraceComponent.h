#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "RPGWeaponTraceComponent.generated.h"

class ARPGCharacterBase;
class UGameplayEffect;
class USkeletalMeshComponent;
struct FGameplayEventData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRPGWeaponTraceHit, const FHitResult&, HitResult);

USTRUCT(BlueprintType)
struct FRPGWeaponTraceShape
{
	GENERATED_BODY()

	FRPGWeaponTraceShape() {}
	FRPGWeaponTraceShape(FName InStartSocket) : StartSocket(InStartSocket) {}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|WeaponTrace")
	FName StartSocket;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|WeaponTrace")
	FName EndSocket;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|WeaponTrace", meta = (ClampMin = "0"))
	float TraceLength = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|WeaponTrace", meta = (ClampMin = "0"))
	float TraceRadius = 35.f;
};

UCLASS(ClassGroup = (RPG), meta = (BlueprintSpawnableComponent))
class MYRPG_API URPGWeaponTraceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URPGWeaponTraceComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|WeaponTrace")
	TArray<FRPGWeaponTraceShape> TraceShapes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|WeaponTrace")
	FGameplayTag TraceStartEvent;

	UPROPERTY(EditAnywhere, Category = "RPG|WeaponTrace")
	bool bStartOnGameplayEvent = false;

	UPROPERTY(EditAnywhere, Category = "RPG|WeaponTrace", meta = (ClampMin = "0"))
	float TraceDuration = 0.2f;

	UPROPERTY(EditAnywhere, Category = "RPG|WeaponTrace")
	bool bApplyDamageOnHit = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|WeaponTrace")
	TSoftClassPtr<UGameplayEffect> DamageEffect;

	UPROPERTY(EditAnywhere, Category = "RPG|WeaponTrace", meta = (ClampMin = "0"))
	float Damage = 1.f;

	UPROPERTY(EditAnywhere, Category = "RPG|WeaponTrace")
	bool bDebugMode = true;

	UPROPERTY(BlueprintAssignable, Category = "RPG|WeaponTrace")
	FOnRPGWeaponTraceHit OnWeaponHit;

	UFUNCTION(BlueprintCallable, Category = "RPG|WeaponTrace")
	void StartTrace(int32 ShapeIndex = -1, bool bHeld = false);

	UFUNCTION(BlueprintCallable, Category = "RPG|WeaponTrace")
	void StopTrace();

	UFUNCTION(BlueprintPure, Category = "RPG|WeaponTrace")
	bool IsTracing() const { return bIsTracing; }

	UFUNCTION(BlueprintPure, Category = "RPG|WeaponTrace")
	bool OwnsGameplayEvent(const FGameplayTag& EventTag) const;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	void HandleGameplayEvent(const FGameplayEventData* Payload);
	void TraceShape(int32 ShapeIndex, USkeletalMeshComponent* Mesh, bool& bOutHitAnything);
	void GetShapeEndPoints(const FRPGWeaponTraceShape& Shape, USkeletalMeshComponent* Mesh, FVector& OutStart, FVector& OutEnd) const;
	void CheckSegment(const FVector& Start, const FVector& End, float Radius, bool& bOutHitAnything);
	bool CanHit(const ARPGCharacterBase* Target) const;
	void ApplyDamage(ARPGCharacterBase* Target, const FHitResult& Hit);

	UPROPERTY()
	TObjectPtr<ARPGCharacterBase> OwnerCharacter;

	UPROPERTY()
	TArray<TObjectPtr<ARPGCharacterBase>> HitActors;

	UPROPERTY(Transient)
	TSubclassOf<UGameplayEffect> CachedDamageEffect;

private:
	USkeletalMeshComponent* GetTraceMesh() const;

	FDelegateHandle TraceEventHandle;
	TArray<FVector> PreviousTips;
	float Elapsed = 0.f;
	int32 ActiveShapeIndex = -1;
	bool bIsTracing = false;
	bool bNotifyHeld = false;
};
