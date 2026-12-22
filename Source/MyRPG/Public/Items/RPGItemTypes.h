
#pragma once

#include "Items/RPGItem.h"
#include "RPGItemTypes.generated.h"

//方便分类以及手动填写上限。
UCLASS(BlueprintType)
class MYRPG_API URPGPotionItem : public URPGItem
{
	GENERATED_BODY()

public:
	URPGPotionItem()
	{
		ItemType = URPGAssetManager::PotionItemType;
		MaxCount = 99;
	}
};

UCLASS(BlueprintType)
class MYRPG_API URPGArmorItem : public URPGItem
{
	GENERATED_BODY()

public:
	URPGArmorItem()
	{
		ItemType = URPGAssetManager::ArmorItemType;
	}
};

UCLASS(BlueprintType)
class MYRPG_API URPGMaterialItem : public URPGItem
{
	GENERATED_BODY()

public:
	URPGMaterialItem()
	{
		ItemType = URPGAssetManager::MaterialItemType;
		MaxCount = 99;
	}
};
