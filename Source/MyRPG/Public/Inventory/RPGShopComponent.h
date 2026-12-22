
#pragma once

#include "MyRPG.h"
#include "Components/ActorComponent.h"
#include "Data/RPGGameData.h"
#include "RPGShopComponent.generated.h"

class URPGItem;
class URPGInventoryComponent;

USTRUCT(BlueprintType)
struct FRPGShopStockEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Shop")
	TObjectPtr<URPGItem> Item = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Shop", meta = (ClampMin = "1"))
	int32 ItemLevel = 1;

	// 剩余库存；-1 = 无限
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Shop", meta = (ClampMin = "-1"))
	int32 Count = -1;
};

UCLASS(ClassGroup = (RPG), meta = (BlueprintSpawnableComponent))
class MYRPG_API URPGShopComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URPGShopComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Shop")
	TArray<FRPGShopStockEntry> Stock;

	UFUNCTION(BlueprintCallable, Category = "RPG|Shop")
	bool Buy(URPGItem* Item, int32 Level, int32 Quantity, FText& OutFeedback);

	UFUNCTION(BlueprintCallable, Category = "RPG|Shop")
	bool Sell(FRPGItemKey Key, int32 Quantity, FText& OutFeedback);

	// 商店侧显示：Count 为剩余库存（-1 无限），bEmpty 恒为 false
	UFUNCTION(BlueprintPure, Category = "RPG|Shop")
	TArray<FRPGItemDisplay> GetShopDisplay(ERPGItemCategory Filter) const;

	// -1 = 无限；物品不在货架返回 INDEX_NONE
	UFUNCTION(BlueprintPure, Category = "RPG|Shop")
	int32 GetStockCount(URPGItem* Item, int32 Level) const;

private:
	FRPGShopStockEntry* FindStockEntry(URPGItem* Item, int32 Level);
	URPGInventoryComponent* FindPlayerInventory() const;
};
