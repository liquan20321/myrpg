#pragma once

#include "MyRPG.h"
#include "Blueprint/UserWidget.h"
#include "ItemTileBase.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class URPGItem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSlotClicked, URPGItem*, Item, int32, Level, bool, bFromShop);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FEquipSlotClicked, FRPGItemSlot, Slot, URPGItem*, Item, int32, Level);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSlotDoubleClicked, URPGItem*, Item, int32, Level);

UCLASS(Blueprintable)
class MYRPG_API UItemTileBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "RPG|Slot")
	FSlotClicked OnSlotClicked;

	UPROPERTY(BlueprintAssignable, Category = "RPG|Slot")
	FEquipSlotClicked OnEquipSlotClicked;

	UPROPERTY(BlueprintAssignable, Category = "RPG|Slot")
	FSlotDoubleClicked OnSlotDoubleClicked;

	void Configure(URPGItem* InItem, int32 InLevel, int32 InCount, bool bInEquipped);
	void ConfigureShop(URPGItem* InItem, int32 InLevel, int32 InPrice);
	void ConfigureEquipSlot(FRPGItemSlot InSlot, URPGItem* InItem, int32 InLevel);
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Slot")
	void OnSelectedChanged(bool bIsSelected);

	URPGItem* GetItem() const { return Item; }
	int32 GetLevel() const { return Level; }
	bool IsShopTile() const { return bShopTile; }
	bool IsEquipTile() const { return bEquipTile; }
	const FRPGItemSlot& GetEquipSlot() const { return EquipSlot; }
	bool IsSelected() const { return bSelected; }

protected:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UBorder> TileBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> TileIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TileCount;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TileLevel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TilePrice;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> TilePriceIcon;

private:
	void RefreshAppearance();

	UPROPERTY()
	TObjectPtr<URPGItem> Item = nullptr;
	int32 Level = 1;
	int32 Count = 0;
	int32 Price = 0;
	bool bShopTile = false;
	bool bEquippedMark = false;
	bool bEquipTile = false;
	bool bSelected = false;
	FRPGItemSlot EquipSlot;
};
