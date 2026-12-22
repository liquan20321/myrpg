
#pragma once

#include "MyRPG.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RPGBlueprintLibrary.generated.h"

class UGameplayEffect;

UCLASS()
class MYRPG_API URPGBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	
	UFUNCTION(BlueprintCallable, Category = "RPG")
	static bool ApplyGameplayEffectToActor(
		AActor* Instigator,
		AActor* Target,
		TSubclassOf<UGameplayEffect> GameplayEffectClass,
		float Level
	);//封装给蓝图，使其可以直接从actor施加，中间的转换不用在蓝图里写。
};
