#pragma once

#include "MyRPG.h"
#include "UI/PanelFrameBase.h"
#include "Data/RPGGameData.h"
#include "InventoryPanelBase.generated.h"

class UCommonButtonBase;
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
	void Init(URPGInventoryComponent* InInventory);//初始化

	UFUNCTION(BlueprintCallable, Category = "RPG|UI")
	void SetFilter(ERPGItemCategory InFilter);//

	UFUNCTION(BlueprintPure, Category = "RPG|UI")
	URPGItem* GetSelectedItem() const { return SelectedKey.Item;}//获取选中物品

	UFUNCTION(BlueprintPure, Category = "RPG|UI")
	FRPGItemKey GetSelectedKey() const { return SelectedKey;}//获取选中物品键

protected:
	virtual void NativeOnInitialized() override;//
	virtual void RefreshForPanel() override;//
	// UI编辑器的几个绑定按键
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
	TObjectPtr<UCommonButtonBase> DiscardButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> UseButton;
//行数，以及格子数（写editdefaultsonly是为了让编辑器后期可以调整，以及不同UI调值）
	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI", meta = (ClampMin = "1"))
	int32 GridColumns = 6;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI", meta = (ClampMin = "1"))
	int32 MinSlots = 24;

private:
	//供RefreshForPanel和init调用的，蓝图不需要知道。纯内部实现
	void BuildRail();//
	void MarkRailSelection();//
	void RebuildGrid();//重建网格
	void RebuildEquipmentRow();//
	void PruneSelection();//
	void RefreshDetail();//刷新详情
    //库存变化与子控件交互的回调，由动态委托按名绑定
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
     //分类
	ERPGItemCategory Filter = ERPGItemCategory::All;
    //分类下的选中的物品键
	UPROPERTY()
	FRPGItemKey SelectedKey;
};
