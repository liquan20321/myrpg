
#pragma once

#include "MyRPG.h"
#include "Components/ActorComponent.h"
#include "Data/RPGGameData.h"
#include "RPGInventoryInterface.h"
#include "RPGInventoryComponent.generated.h"

class URPGItem;

UCLASS(ClassGroup = (RPG), meta = (BlueprintSpawnableComponent))
class MYRPG_API URPGInventoryComponent : public UActorComponent, public IRPGInventoryInterface
{
	GENERATED_BODY()

public:
	URPGInventoryComponent();
	
	//无变动后n秒更新。不适用于需要实时更新的。

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|State")
	int32 Gold = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|State")
	TMap<FRPGItemKey, int32> InventoryData;//拥有数据

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|State")
	TMap<FRPGItemSlot, FRPGItemKey> SlottedItems;//槽位的数据

	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRPGInventoryChanged);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Event")
	FOnRPGInventoryChanged OnInventoryChanged;//动态多播委托，蓝图可知。
	//读背包数据表，订阅槽位的变动事件，订阅背包加载完成事件。
	virtual const TMap<FRPGItemSlot, FRPGItemKey>& GetSlottedItemMap() const override { return SlottedItems; }
	virtual FOnSlottedItemChangedNative& GetSlottedItemChangedDelegate() override { return OnSlottedItemChangedNative; }
	virtual FOnInventoryLoadedNative& GetInventoryLoadedDelegate() override { return OnInventoryLoadedNative; }

	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	int32 GetGold() const { return Gold; }

	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	static int32 ClampItemLevel(const URPGItem* Item, int32 Level);

	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	bool TryAddItem(URPGItem* Item, int32 Level, int32 Quantity, int32& OutAdded, FText& OutFeedback);

	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	bool TryRemoveItem(FRPGItemKey Key, int32 Quantity, FText& OutFeedback);
	
	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	int32 CountItem(URPGItem* Item, int32 Level) const;
	
	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	bool CanAccept(URPGItem* Item, int32 Level, int32 Quantity) const;

	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	bool CanEquip(FRPGItemKey Key) const;

	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	bool EquipItem(FRPGItemKey Key, FText& OutFeedback);

	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	bool UnequipItem(FRPGItemKey Key, FText& OutFeedback);

	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	bool UnequipSlot(FRPGItemSlot Slot, FText& OutFeedback);
	
	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	URPGItem* GetSlottedItem(FRPGItemSlot Slot) const;

	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	FRPGItemKey GetSlottedItemKey(FRPGItemSlot Slot) const;

	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	bool IsEquipped(FRPGItemKey Key) const;

	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	TArray<FRPGItemSlot> GetEquipmentSlots() const;

	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	TArray<FRPGItemDisplay> GetDisplayList(ERPGItemCategory Filter) const;

	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	bool UseItem(FRPGItemKey Key, FText& OutFeedback);

	UFUNCTION(BlueprintPure, Category = "RPG|Inventory")
	FRPGItemKey GetFirstUsableItem() const;

	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	void AddGold(int32 Amount);

protected:
	virtual void BeginPlay() override;

private:
	bool AddItemInternal(FRPGItemKey Key, int32 Quantity);
	bool RemoveItemInternal(FRPGItemKey Key, int32 Quantity);//自动卸下，当卖出时需自动调用等等。
	bool FillEmptySlotWithItem(FRPGItemKey Key);//给装备分类，装备时自动判断去哪个槽。
	bool FindSlotOfItem(FRPGItemKey Key, FRPGItemSlot& OutSlot) const;//按物品查槽位。
	void NotifySlottedItemChanged(FRPGItemSlot ItemSlot, FRPGItemKey Key);
	void BroadcastChanged();

	FOnSlottedItemChangedNative OnSlottedItemChangedNative;
	FOnInventoryLoadedNative OnInventoryLoadedNative;
};
