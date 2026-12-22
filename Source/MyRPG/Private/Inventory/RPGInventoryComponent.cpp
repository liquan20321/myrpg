
#include "Inventory/RPGInventoryComponent.h"
#include "RPGSystemLibrary.h"
#include "RPGGameInstanceBase.h"
#include "Items/RPGItem.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"


URPGInventoryComponent::URPGInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;//tick禁用。
}

void URPGInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	if (URPGGameInstanceBase* GI = GetWorld() ? GetWorld()->GetGameInstance<URPGGameInstanceBase>() : nullptr)
	{
		for (const TPair<FPrimaryAssetType, int32>& Pair : GI->ItemSlotsPerType)
		{
			for (int32 SlotNumber = 0; SlotNumber < Pair.Value; ++SlotNumber)
			{
				SlottedItems.Add(FRPGItemSlot(Pair.Key, SlotNumber), FRPGItemKey());
			}
		}
	}
	Gold = 100;
	OnInventoryChanged.Broadcast();
	OnInventoryLoadedNative.Broadcast();
}

int32 URPGInventoryComponent::ClampItemLevel(const URPGItem* Item, int32 Level)
{
	int32 MaxLevel = Item ? Item->MaxLevel : 0;
	if (MaxLevel <= 0)
	{
		MaxLevel = MAX_int32;
	}
	return FMath::Clamp(Level, 1, MaxLevel);
}

int32 URPGInventoryComponent::CountItem(URPGItem* Item, int32 Level) const
{
	const int32* Found = InventoryData.Find(FRPGItemKey(Item, Level));
	return Found ? *Found : 0;
}//查数量。

bool URPGInventoryComponent::CanAccept(URPGItem* Item, int32 Level, int32 Quantity) const
{
	if (!Item || Quantity <= 0)
	{
		return false;
	}
	const int32 Current = CountItem(Item, ClampItemLevel(Item, Level));
	const int32 Cap = Item->MaxCount > 0 ? Item->MaxCount : MAX_int32;
	return Current + Quantity <= Cap;
}//先判断是否能加。

bool URPGInventoryComponent::CanEquip(FRPGItemKey Key) const
{
	if (!Key.IsValid())
	{
		return false;
	}
	const URPGGameInstanceBase* GI = GetWorld() ? GetWorld()->GetGameInstance<URPGGameInstanceBase>() : nullptr;
	if (!GI)
	{
		return false;
	}
	const int32* SlotCount = GI->ItemSlotsPerType.Find(Key.Item->ItemType);
	return SlotCount && *SlotCount > 0;
}

bool URPGInventoryComponent::TryAddItem(URPGItem* Item, int32 Level, int32 Quantity, int32& OutAdded, FText& OutFeedback)
{
	OutAdded = 0;
	if (!Item || Quantity <= 0)
	{
		OutFeedback = FText::FromString(TEXT("物品不存在"));
		return false;
	}
	const FRPGItemKey Key(Item, ClampItemLevel(Item, Level));
	if (!CanAccept(Item, Key.Level, Quantity))
	{
		OutFeedback = FText::FromString(TEXT("不可添加当前数量"));
		return false;
	}
	AddItemInternal(Key, Quantity);
	OutAdded = Quantity;
	OutFeedback = FText::Format(FText::FromString(TEXT("获得 {0} x{1}")), Item->ItemName, FText::AsNumber(Quantity));
	BroadcastChanged();
	return true;
}

bool URPGInventoryComponent::TryRemoveItem(FRPGItemKey Key, int32 Quantity, FText& OutFeedback)
{
	if (!Key.IsValid() || Quantity <= 0)
	{
		OutFeedback = FText::FromString(TEXT("物品不存在"));
		return false;
	}
	if (CountItem(Key.Item, Key.Level) < Quantity)
	{
		OutFeedback = FText::FromString(TEXT("物品数量不足"));
		return false;
	}
	RemoveItemInternal(Key, Quantity);
	OutFeedback = FText::Format(FText::FromString(TEXT("失去 {0} x{1}")), Key.Item->ItemName, FText::AsNumber(Quantity));
	BroadcastChanged();
	return true;
}

void URPGInventoryComponent::AddGold(int32 Amount)
{
	Gold = FMath::Max(0, Gold + Amount);
	BroadcastChanged();
}

bool URPGInventoryComponent::EquipItem(FRPGItemKey Key, FText& OutFeedback)
{
	if (!Key.IsValid())
	{
		OutFeedback = FText::FromString(TEXT("物品不存在"));
		return false;
	}
	if (CountItem(Key.Item, Key.Level) <= 0)
	{
		OutFeedback = FText::FromString(TEXT("你没有该物品"));
		return false;
	}
	if (!CanEquip(Key))
	{
		OutFeedback = FText::FromString(TEXT("该类型物品无法装备"));
		return false;
	}
	FRPGItemSlot Existing;
	if (FindSlotOfItem(Key, Existing))
	{
		OutFeedback = FText::Format(FText::FromString(TEXT("{0} 已装备")), Key.Item->ItemName);
		return false;
	}
	if (!FillEmptySlotWithItem(Key))
	{
		OutFeedback = FText::FromString(TEXT("该类型装备槽已满"));
		return false;
	}
	OutFeedback = FText::Format(FText::FromString(TEXT("已装备 {0}")), Key.Item->ItemName);
	BroadcastChanged();
	return true;
}

bool URPGInventoryComponent::UnequipItem(FRPGItemKey Key, FText& OutFeedback)
{
	FRPGItemSlot Slot;
	if (!FindSlotOfItem(Key, Slot))
	{
		OutFeedback = FText::FromString(TEXT("该物品未装备"));
		return false;
	}
	return UnequipSlot(Slot, OutFeedback);
}

bool URPGInventoryComponent::UnequipSlot(FRPGItemSlot Slot, FText& OutFeedback)
{
	FRPGItemKey* Found = SlottedItems.Find(Slot);
	if (!Found || !Found->IsValid())
	{
		OutFeedback = FText::FromString(TEXT("该装备槽是空的"));
		return false;
	}
	URPGItem* Item = Found->Item;
	SlottedItems[Slot] = FRPGItemKey();
	NotifySlottedItemChanged(Slot, FRPGItemKey());
	OutFeedback = FText::Format(FText::FromString(TEXT("已卸下 {0}")), Item->ItemName);
	BroadcastChanged();
	return true;
}

URPGItem* URPGInventoryComponent::GetSlottedItem(FRPGItemSlot Slot) const
{
	return GetSlottedItemKey(Slot).Item;
}

FRPGItemKey URPGInventoryComponent::GetSlottedItemKey(FRPGItemSlot Slot) const
{
	if (const FRPGItemKey* Found = SlottedItems.Find(Slot))
	{
		return *Found;
	}
	return FRPGItemKey();
}

bool URPGInventoryComponent::IsEquipped(FRPGItemKey Key) const
{
	FRPGItemSlot Ignored;
	return FindSlotOfItem(Key, Ignored);
}

TArray<FRPGItemSlot> URPGInventoryComponent::GetEquipmentSlots() const
{
	TArray<FRPGItemSlot> Result;
	const URPGGameInstanceBase* GI = GetWorld() ? GetWorld()->GetGameInstance<URPGGameInstanceBase>() : nullptr;
	if (!GI)
	{
		return Result;
	}
	for (const TPair<FPrimaryAssetType, int32>& Pair : GI->ItemSlotsPerType)
	{
		for (int32 SlotNumber = 0; SlotNumber < Pair.Value; ++SlotNumber)
		{
			Result.Add(FRPGItemSlot(Pair.Key, SlotNumber));
		}
	}
	Result.Sort([](const FRPGItemSlot& A, const FRPGItemSlot& B)
	{
		if (A.ItemType != B.ItemType)
		{
			return A.ItemType.ToString() < B.ItemType.ToString();
		}
		return A.SlotNumber < B.SlotNumber;
	});
	return Result;
}

TArray<FRPGItemDisplay> URPGInventoryComponent::GetDisplayList(ERPGItemCategory Filter) const
{
	TArray<FRPGItemDisplay> Result;
	for (const TPair<FRPGItemKey, int32>& Pair : InventoryData)
	{
		URPGItem* Item = Pair.Key.Item;
		if (!Item || Pair.Value <= 0)
		{
			continue;
		}
		if (Filter != ERPGItemCategory::All && URPGSystemLibrary::GetItemCategory(Item) != Filter)
		{
			continue;
		}
		FRPGItemSlot Ignored;
		FRPGItemDisplay Display;
		Display.Item = Item;
		Display.Level = Pair.Key.Level;
		Display.Count = Pair.Value;
		Display.bEquipped = FindSlotOfItem(Pair.Key, Ignored);
		Display.bEmpty = false;
		Result.Add(Display);
	}
	Result.Sort([](const FRPGItemDisplay& A, const FRPGItemDisplay& B)
	{
		const uint8 CatA = static_cast<uint8>(URPGSystemLibrary::GetItemCategory(A.Item));
		const uint8 CatB = static_cast<uint8>(URPGSystemLibrary::GetItemCategory(B.Item));
		if (CatA != CatB)
		{
			return CatA < CatB;
		}
		if (A.Item->Rarity != B.Item->Rarity)
		{
			return static_cast<uint8>(A.Item->Rarity) > static_cast<uint8>(B.Item->Rarity);
		}
		const int32 NameOrder = A.Item->ItemName.ToString().Compare(B.Item->ItemName.ToString());
		if (NameOrder != 0)
		{
			return NameOrder < 0;
		}
		return A.Level > B.Level;
	});
	return Result;
}

bool URPGInventoryComponent::UseItem(FRPGItemKey Key, FText& OutFeedback)
{
	URPGItem* Item = Key.Item;
	if (!Item || CountItem(Item, Key.Level) <= 0)
	{
		OutFeedback = FText::FromString(TEXT("没有可使用的物品"));
		return false;
	}
	if (!Item->UseEffect)
	{
		OutFeedback = FText::FromString(TEXT("该物品无法使用"));
		return false;
	}

    // 组件挂在 PlayerController 上，效果施加到其当前 Pawn
	APawn* TargetPawn = nullptr;
	if (const APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		TargetPawn = PC->GetPawn();
	}
	if (!TargetPawn)
	{
		TargetPawn = Cast<APawn>(GetOwner());
	}
	UAbilitySystemComponent* ASC = TargetPawn ? TargetPawn->FindComponentByClass<UAbilitySystemComponent>() : nullptr;
	if (!ASC)
	{
		OutFeedback = FText::FromString(TEXT("找不到施放目标"));
		return false;
	}

	FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
	Context.AddSourceObject(Item);
	const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(Item->UseEffect, Key.Level, Context);
	if (!SpecHandle.IsValid() || !ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get()) .IsValid())
	{
		OutFeedback = FText::FromString(TEXT("使用失败"));
		return false;
	}

	if (Item->bConsumeOnUse)
	{
		RemoveItemInternal(Key, 1);
	}
	OutFeedback = FText::Format(FText::FromString(TEXT("使用了 {0}")), Item->ItemName);
	BroadcastChanged();
	return true;
}

FRPGItemKey URPGInventoryComponent::GetFirstUsableItem() const
{
	for (const TPair<FRPGItemKey, int32>& Pair : InventoryData)
	{
		if (Pair.Key.Item && Pair.Value > 0 && Pair.Key.Item->UseEffect)
		{
			return Pair.Key;
		}
	}
	return FRPGItemKey();
}

bool URPGInventoryComponent::AddItemInternal(FRPGItemKey Key, int32 Quantity)
{
	if (!Key.IsValid() || Quantity <= 0)
	{
		return false;
	}
	const int32 MaxCount = Key.Item->MaxCount > 0 ? Key.Item->MaxCount : MAX_int32;
	if (int32* Existing = InventoryData.Find(Key))
	{
		*Existing = FMath::Clamp(*Existing + Quantity, 1, MaxCount);
	}
	else
	{
		InventoryData.Add(Key, Quantity);
	}
	return true;
}

bool URPGInventoryComponent::RemoveItemInternal(FRPGItemKey Key, int32 Quantity)
{
	int32* Existing = InventoryData.Find(Key);
	if (!Existing || *Existing < Quantity)
	{
		return false;
	}
	*Existing -= Quantity;
	if (*Existing <= 0)
	{
		InventoryData.Remove(Key);
		// 物品清空时若仍装备着，一并卸下（例如出售最后一件装备）
		FRPGItemSlot Slot;
		if (FindSlotOfItem(Key, Slot))
		{
			SlottedItems[Slot] = FRPGItemKey();
			NotifySlottedItemChanged(Slot, FRPGItemKey());
		}
	}
	return true;
}

bool URPGInventoryComponent::FillEmptySlotWithItem(FRPGItemKey NewKey)
{
	const FPrimaryAssetType NewItemType = NewKey.Item->ItemType;
	FRPGItemSlot EmptySlot;
	for (TPair<FRPGItemSlot, FRPGItemKey>& Pair : SlottedItems)
	{
		if (Pair.Key.ItemType == NewItemType)
		{
			if (Pair.Value == NewKey)
			{
				return false;
			}
			if (!Pair.Value.IsValid() && (!EmptySlot.IsValid() || EmptySlot.SlotNumber > Pair.Key.SlotNumber))
			{
				EmptySlot = Pair.Key;
			}
		}
	}
	if (EmptySlot.IsValid())
	{
		SlottedItems[EmptySlot] = NewKey;
		NotifySlottedItemChanged(EmptySlot, NewKey);
		return true;
	}
	return false;
}

bool URPGInventoryComponent::FindSlotOfItem(FRPGItemKey Key, FRPGItemSlot& OutSlot) const
{
	if (!Key.IsValid())
	{
		return false;
	}
	for (const TPair<FRPGItemSlot, FRPGItemKey>& Pair : SlottedItems)
	{
		if (Pair.Value == Key)
		{
			OutSlot = Pair.Key;
			return true;
		}
	}
	return false;
}

void URPGInventoryComponent::NotifySlottedItemChanged(FRPGItemSlot ItemSlot, FRPGItemKey Key)
{
	OnSlottedItemChangedNative.Broadcast(ItemSlot, Key);
}

void URPGInventoryComponent::BroadcastChanged()
{
	OnInventoryChanged.Broadcast();
}

