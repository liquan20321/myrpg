#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RPGEnemyStaggerComponent.generated.h"

class ARPGCharacterBase;
class UAbilitySystemComponent;

UENUM(BlueprintType)
enum class ERPGHitReactDirection : uint8
{
	Front = 0 UMETA(DisplayName = "Front"),
	Back = 1 UMETA(DisplayName = "Back"),
	Left = 2 UMETA(DisplayName = "Left"),
	Right = 3 UMETA(DisplayName = "Right")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRPGPoiseBroken, ERPGHitReactDirection, Direction, ARPGCharacterBase*, Instigator);

UCLASS(ClassGroup = (RPG), meta = (BlueprintSpawnableComponent))
class MYRPG_API URPGEnemyStaggerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URPGEnemyStaggerComponent();

	UPROPERTY(EditAnywhere, Category = "AI|Combat|Defense", meta = (ClampMin = "0"))
	float PoiseBreakThreshold = 12.f;

	UPROPERTY(EditAnywhere, Category = "AI|Combat|Defense", meta = (ClampMin = "0"))
	float PoiseBreakCooldown = 4.f;

	UPROPERTY(EditAnywhere, Category = "AI|Combat|Defense", meta = (ClampMin = "0"))
	float PoiseDecayRate = 2.f;

	UPROPERTY(EditAnywhere, Category = "AI|Combat|Defense", meta = (ClampMin = "0"))
	float PoiseStaggerDuration = 0.8f;

	UPROPERTY(EditAnywhere, Category = "AI|Combat|Defense", meta = (ClampMin = "0"))
	float HitReactMinInterval = 0.6f;

	UPROPERTY(BlueprintAssignable, Category = "RPG|Stagger")
	FOnRPGPoiseBroken OnPoiseBroken;

	bool IsStaggered() const;
	bool HasSuperArmor() const;
	void AddSuperArmorSource(FName SourceId);
	void RemoveSuperArmorSource(FName SourceId);
	void ClearSuperArmorSources();
	bool NotifyDamaged(float DamageAmount, ARPGCharacterBase* InstigatorCharacter);
	void Reset();
	void ClearStaggerTag();

private:
	UAbilitySystemComponent* GetOwnerAbilitySystem() const;
	void UpdateSuperArmorTag();
	ERPGHitReactDirection ResolveHitReactDirection(const ARPGCharacterBase* InstigatorCharacter) const;
	void BreakPoise(ARPGCharacterBase* InstigatorCharacter);

	float LastStaggerTime = 0.f;
	float PoiseDamage = 0.f;
	float LastPoiseDamageTime = 0.f;
	float LastHitReactTime = 0.f;
	bool bHasStaggerTriggered = false;

	TSet<FName> SuperArmorSources;
};
