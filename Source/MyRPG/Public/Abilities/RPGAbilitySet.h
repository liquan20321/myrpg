
#pragma once

#include "MyRPG.h"
#include "Engine/DataAsset.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GameplayEffectTypes.h"
#include "RPGAbilitySet.generated.h"

class URPGGameplayAbility;
class UGameplayEffect;
class URPGAbilitySystemComponent;


USTRUCT(BlueprintType)
struct FRPGAbilitySetAbility
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	TSubclassOf<URPGGameplayAbility> Ability = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities, meta = (ClampMin = "0"))
	int32 Level = 1;
};

USTRUCT(BlueprintType)
struct FRPGAbilitySetGrantedHandles
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = Abilities)
	TArray<FGameplayAbilitySpecHandle> AbilitySpecHandles;

	UPROPERTY(BlueprintReadOnly, Category = Abilities)
	TArray<FActiveGameplayEffectHandle> EffectHandles;

	bool IsValid() const { return AbilitySpecHandles.Num() > 0 || EffectHandles.Num() > 0; }
};

// 统一的能力/被动效果授予数据资产：角色启动、装备、未来 GameFeature 全走这一种配置。
UCLASS(BlueprintType)
class MYRPG_API URPGAbilitySet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	TArray<FRPGAbilitySetAbility> GrantedAbilities;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	TArray<TSubclassOf<UGameplayEffect>> GrantedEffects;
	
	void GiveToAbilitySystem(URPGAbilitySystemComponent* ASC, int32 DefaultLevel, UObject* SourceObject, FRPGAbilitySetGrantedHandles& OutHandles) const;
	
	static void TakeFromAbilitySystem(URPGAbilitySystemComponent* ASC, const FRPGAbilitySetGrantedHandles& Handles);
};
