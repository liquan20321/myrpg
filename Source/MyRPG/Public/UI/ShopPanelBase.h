#pragma once

#include "MyRPG.h"
#include "UI/PanelFrameBase.h"
#include "Data/RPGGameData.h"
#include "ShopPanelBase.generated.h"

class UCommonButtonBase;
class UTextBlock;
class UUniformGridPanel;
class URPGInventoryComponent;
class URPGShopComponent;
class URPGItem;
class UItemTileBase;
class URailEntryBase;
class UItemDetailBase;

UCLASS(Abstract)
class MYRPG_API UShopPanelBase : public UPanelFrameBase
{
	GENERATED_BODY()

public:
	void Init(URPGInventoryComponent* InInventory, URPGShopComponent* InShop);

	UFUNCTION(BlueprintCallable, Category = "RPG|UI")
	void SetShopFilter(ERPGItemCategory InFilter);

	UFUNCTION(BlueprintPure, Category = "RPG|UI")
	URPGItem* GetSelectedItem() const { return SelectedKey.Item; }

	UFUNCTION(BlueprintPure, Category = "RPG|UI")
	FRPGItemKey GetSelectedKey() const { return SelectedKey; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void RefreshForPanel() override;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TSubclassOf<UItemTileBase> TileClass;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TSubclassOf<URailEntryBase> RailEntryClass;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UUniformGridPanel> ShopGrid;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UUniformGridPanel> InventoryGrid;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UItemDetailBase> DetailPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> ActionButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ActionButtonText;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI", meta = (ClampMin = "1"))
	int32 GridColumns = 6;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI", meta = (ClampMin = "1"))
	int32 MinSlots = 24;

private:
	void BuildRail();
	void MarkRailSelection();
	void RebuildShopGrid();
	void RebuildInventoryGrid();
	void MarkGridSelection();
	void PruneSelection();
	void RefreshDetail();

	UFUNCTION()
	void HandleInventoryChanged();

	UFUNCTION()
	void HandleRailClicked(FName EntryId);

	UFUNCTION()
	void HandleSlotClicked(URPGItem* Item, int32 Level, bool bFromShop);

	UFUNCTION()
	void HandleActionClicked();

	UPROPERTY()
	TObjectPtr<URPGShopComponent> Shop;

	ERPGItemCategory ShopFilter = ERPGItemCategory::All;

	UPROPERTY()
	FRPGItemKey SelectedKey;

	bool bSelectedFromShop = true;
};
