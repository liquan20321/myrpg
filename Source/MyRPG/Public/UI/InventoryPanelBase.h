#pragma once

#include "MyRPG.h"
#include "UI/PanelFrameBase.h"
#include "Data/RPGGameData.h"
#include "InventoryPanelBase.generated.h"

class UButton;
class UHorizontalBox;
class UUniformGridPanel;
class URPGInventoryComponent;
class URPGItem;
class UItemTileBase;
class URailEntryBase;
class UItemDetailBase;

UCLASS(Abstract)
class MYRPG_API UInventoryPanelBase : public UPanelFrameBase
{
	GENERATED_BODY()

public:
	void Init(URPGInventoryComponent* InInventory);

	UFUNCTION(BlueprintCallable, Category = "RPG|UI")
	void SetFilter(ERPGItemCategory InFilter);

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
	TObjectPtr<UUniformGridPanel> InventoryGrid;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> EquipmentRow;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UItemDetailBase> DetailPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> DiscardButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> UseButton;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI", meta = (ClampMin = "1"))
	int32 GridColumns = 6;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI", meta = (ClampMin = "1"))
	int32 MinSlots = 24;

private:
	void BuildRail();
	void MarkRailSelection();
	void RebuildGrid();
	void RebuildEquipmentRow();
	void PruneSelection();
	void RefreshDetail();

	UFUNCTION()
	void HandleInventoryChanged();

	UFUNCTION()
	void HandleRailClicked(FName EntryId);

	UFUNCTION()
	void HandleSlotClicked(URPGItem* Item, int32 Level, bool bFromShop);

	UFUNCTION()
	void HandleEquipSlotClicked(FRPGItemSlot EquipSlot, URPGItem* Item, int32 Level);

	UFUNCTION()
	void HandleSlotDoubleClicked(URPGItem* Item, int32 Level);

	UFUNCTION()
	void HandleDiscardClicked();

	UFUNCTION()
	void HandleUseClicked();

	ERPGItemCategory Filter = ERPGItemCategory::All;

	UPROPERTY()
	FRPGItemKey SelectedKey;
};
