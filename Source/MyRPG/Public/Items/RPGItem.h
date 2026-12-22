
#pragma once

#include "MyRPG.h"
#include "Engine/DataAsset.h"
#include "Styling/SlateBrush.h"
#include "Data/RPGGameData.h"
#include "GameplayEffect.h"
#include "RPGAssetManager.h"
#include "RPGItem.generated.h"

class URPGGameplayAbility;
class UGameplayEffect;

UCLASS(Abstract, BlueprintType)
class MYRPG_API URPGItem : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	URPGItem()
		: Price(0)
		, SellPrice(0)
		, MaxCount(1)
		, MaxLevel(1)
		, AbilityLevel(1)
	{}
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Item)
	FName ItemId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Item)
	FPrimaryAssetType ItemType;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Item)
	FText ItemName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Item)
	FText ItemDescription;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Item)
	FSlateBrush ItemIcon;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Item)
	int32 Price;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Item)
	int32 SellPrice;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Max)
	int32 MaxCount;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Max)
	int32 MaxLevel;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Item)
	ERPGItemRarity Rarity;
	// 详情面板用的一行属性文本，如"攻击 +"
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Item, meta = (MultiLine = true))
	FText Stats;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	TSubclassOf<URPGGameplayAbility> GrantedAbility;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	int32 AbilityLevel;

	// 使用类物品（比如药水）施加的 GE；为空则该物品不可"使用"
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Use")
	TSubclassOf<UGameplayEffect> UseEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Use")
	bool bConsumeOnUse;

	int32 GetBuyPrice() const { return Price; }
	int32 GetSellPrice() const { return SellPrice > 0 ? SellPrice : FMath::Max(1, Price / 2); }

	UFUNCTION(BlueprintPure, Category = "Item")
	ERPGItemAction GetItemDisplayAction() const
	{
		if (MaxLevel > 1)
		{
			return ERPGItemAction::Upgradable;
		}
		if (UseEffect)
		{
			return ERPGItemAction::Usable;
		}
		return ERPGItemAction::None;
	}

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
