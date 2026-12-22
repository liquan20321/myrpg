
#include "Inventory/RPGShopComponent.h"
#include "Inventory/RPGInventoryComponent.h"
#include "RPGSystemLibrary.h"
#include "Items/RPGItem.h"


URPGShopComponent::URPGShopComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

URPGInventoryComponent* URPGShopComponent::FindPlayerInventory() const
{
	return URPGSystemLibrary::GetInventory(this);
}

namespace
{
	bool IsStockEntryOfLevel(const FRPGShopStockEntry& Entry, URPGItem* Item, int32 Level)
	{
		return Entry.Item == Item
			&& URPGInventoryComponent::ClampItemLevel(Item, Entry.ItemLevel) == URPGInventoryComponent::ClampItemLevel(Item, Level);
	}
}

FRPGShopStockEntry* URPGShopComponent::FindStockEntry(URPGItem* Item, int32 Level)
{
	for (FRPGShopStockEntry& Entry : Stock)
	{
		if (IsStockEntryOfLevel(Entry, Item, Level))
		{
			return &Entry;
		}
	}
	return nullptr;
}

int32 URPGShopComponent::GetStockCount(URPGItem* Item, int32 Level) const
{
	for (const FRPGShopStockEntry& Entry : Stock)
	{
		if (IsStockEntryOfLevel(Entry, Item, Level))
		{
			return Entry.Count;
		}
	}
	return INDEX_NONE;
}

bool URPGShopComponent::Buy(URPGItem* Item, int32 Level, int32 Quantity, FText& OutFeedback)
{
	URPGInventoryComponent* Inventory = FindPlayerInventory();
	const int32 ClampedLevel = URPGInventoryComponent::ClampItemLevel(Item, Level);
	FRPGShopStockEntry* Entry = Item ? FindStockEntry(Item, ClampedLevel) : nullptr;
	if (!Inventory || !Entry)
	{
		OutFeedback = FText::FromString(TEXT("该物品不在此商店出售"));
		return false;
	}
	if (Quantity <= 0)
	{
		OutFeedback = FText::FromString(TEXT("购买数量无效"));
		return false;
	}
	const int32 Cost = Item->GetBuyPrice() * Quantity;
	if (Inventory->GetGold() < Cost)
	{
		OutFeedback = FText::FromString(TEXT("金币不足"));
		return false;
	}
	if (Entry->Count >= 0 && Entry->Count < Quantity)
	{
		OutFeedback = FText::FromString(TEXT("库存不足"));
		return false;
	}
	if (!Inventory->CanAccept(Item, ClampedLevel, Quantity))
	{
		OutFeedback = FText::FromString(TEXT("该物品已达携带上限"));
		return false;
	}

	Inventory->AddGold(-Cost);
	if (Entry->Count >= 0)
	{
		Entry->Count -= Quantity;
	}
	int32 OutAdded = 0;
	FText AddFeedback;
	if (!Inventory->TryAddItem(Item, ClampedLevel, Quantity, OutAdded, AddFeedback))
	{
		// 扣钱给货。TryAddItem 失败则回退。
		Inventory->AddGold(Cost);
		if (Entry->Count >= 0)
		{
			Entry->Count += Quantity;
		}
		OutFeedback = FText::FromString(TEXT("购买失败：物品未能入包，金币已退回"));
		return false;
	}
	OutFeedback = FText::Format(FText::FromString(TEXT("购买成功：{0} x{1}")), Item->ItemName, FText::AsNumber(Quantity));
	return true;
}

bool URPGShopComponent::Sell(FRPGItemKey Key, int32 Quantity, FText& OutFeedback)
{
	URPGInventoryComponent* Inventory = FindPlayerInventory();
	URPGItem* Item = Key.Item;
	if (!Inventory || !Item || Quantity <= 0)
	{
		OutFeedback = FText::FromString(TEXT("物品不存在"));
		return false;
	}
	if (Inventory->CountItem(Item, Key.Level) < Quantity)
	{
		OutFeedback = FText::FromString(TEXT("物品数量不足"));
		return false;
	}

	FText RemoveFeedback;
	Inventory->TryRemoveItem(Key, Quantity, RemoveFeedback);
	Inventory->AddGold(Item->GetSellPrice() * Quantity);
	OutFeedback = FText::Format(FText::FromString(TEXT("出售成功：{0} x{1}")), Item->ItemName, FText::AsNumber(Quantity));
	return true;
}

TArray<FRPGItemDisplay> URPGShopComponent::GetShopDisplay(ERPGItemCategory Filter) const
{
	TArray<FRPGItemDisplay> Result;
	for (const FRPGShopStockEntry& Entry : Stock)
	{
		if (!Entry.Item || (Entry.Count == 0))
		{
			continue;
		}
		if (Filter != ERPGItemCategory::All && URPGSystemLibrary::GetItemCategory(Entry.Item) != Filter)
		{
			continue;
		}
		FRPGItemDisplay Display;
		Display.Item = Entry.Item;
		Display.Level = URPGInventoryComponent::ClampItemLevel(Entry.Item, Entry.ItemLevel);
		Display.Count = Entry.Count;
		Display.bEmpty = false;
		Result.Add(Display);
	}
	return Result;
}

