//该类是为了“提取出命中对象的”抽象基类，此处具体逻辑应在蓝图或者C++子类中查看。
//策略模式，组合大于继承的思想。将技能应该选择谁抽象出来，是为了避免在每一个技能里面都写一遍基础的技能检测。同时能配合蓝图开发。
#pragma once

#include "MyRPG.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Abilities/RPGAbilityTypes.h"
#include "RPGTargetType.generated.h"

class ARPGCharacterBase;
class AActor;
struct FGameplayEventData;

UCLASS(Blueprintable, Abstract, meta = (ShowWorldContextPin))
class MYRPG_API URPGTargetType : public UObject
{
	GENERATED_BODY()

public:
	
	URPGTargetType() {}
	
	UFUNCTION(BlueprintNativeEvent)
	void GetTargets(ARPGCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const;
};

UCLASS(NotBlueprintable)
class MYRPG_API URPGTargetType_UseOwner : public URPGTargetType
{
	GENERATED_BODY()

public:
	
	URPGTargetType_UseOwner() {}
	virtual void GetTargets_Implementation(ARPGCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const override;
};
