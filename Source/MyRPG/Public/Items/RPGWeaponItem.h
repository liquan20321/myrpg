
#pragma once

#include "Items/RPGItem.h"
#include "RPGWeaponItem.generated.h"

class UGameplayEffect;

UCLASS()
class MYRPG_API URPGWeaponItem : public URPGItem
{
	GENERATED_BODY()

public:
	URPGWeaponItem()
	{
		ItemType = URPGAssetManager::WeaponItemType;
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Weapon)
	TSubclassOf<AActor> WeaponActor;//武器模型类
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Weapon)
	FName AttachSocket = TEXT("hand_r");//武器插槽默认值
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	TArray<TSubclassOf<UGameplayEffect>> GrantedEffects;//武器GE
};