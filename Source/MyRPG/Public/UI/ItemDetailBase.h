#pragma once

#include "MyRPG.h"
#include "Blueprint/UserWidget.h"
#include "ItemDetailBase.generated.h"

class UImage;
class UTextBlock;
class UVerticalBox;
class URPGItem;
class UStatRowBase;

enum class EItemDetailContext : uint8
{
	Inventory,
	ShopShelf,
	ShopBag
};

UCLASS(Blueprintable)
class MYRPG_API UItemDetailBase : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetItem(URPGItem* Item, int32 Count, int32 Level, EItemDetailContext Context, int32 StockCount);
	void Clear();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TSubclassOf<UStatRowBase> StatRowClass;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> DetailIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailName;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailCategory;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailDescription;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RowsBox;

private:
	void AddRow(FText Label, FText Value);
};
