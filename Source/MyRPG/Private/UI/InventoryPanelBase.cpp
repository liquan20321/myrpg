#include "UI/InventoryPanelBase.h"
#include "UI/ItemTileBase.h"
#include "UI/RailEntryBase.h"
#include "UI/ItemDetailBase.h"
#include "Inventory/RPGInventoryComponent.h"
#include "Items/RPGItem.h"
#include "RPGSystemLibrary.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "UObject/Class.h"

namespace
{
	FName InventoryCategoryToEntryId(ERPGItemCategory Category)
	{
		switch (Category)
		{
		case ERPGItemCategory::Weapon: return FName(TEXT("Weapon"));
		case ERPGItemCategory::Armor: return FName(TEXT("Armor"));
		case ERPGItemCategory::Potion: return FName(TEXT("Potion"));
		case ERPGItemCategory::Material: return FName(TEXT("Material"));
		default: return FName(TEXT("All"));
		}
	}

	ERPGItemCategory InventoryEntryIdToCategory(FName EntryId)
	{
		const int64 Value = StaticEnum<ERPGItemCategory>()->GetValueByName(EntryId);
		return Value == INDEX_NONE ? ERPGItemCategory::All : static_cast<ERPGItemCategory>(Value);
	}
}

void UInventoryPanelBase::Init(URPGInventoryComponent* InInventory)
{
	InitFrame(InInventory);
	SetTitle(FText::FromString(TEXT("背包")));
	if (Inventory)
	{
		Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UInventoryPanelBase::HandleInventoryChanged);
	}
	BuildRail();
}

void UInventoryPanelBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (DiscardButton)
	{
		DiscardButton->OnClicked.AddUniqueDynamic(this, &UInventoryPanelBase::HandleDiscardClicked);
	}
	if (UseButton)
	{
		UseButton->OnClicked.AddUniqueDynamic(this, &UInventoryPanelBase::HandleUseClicked);
	}
}

void UInventoryPanelBase::BuildRail()
{
	if (!RailBox || RailBox->GetChildrenCount() > 0)
	{
		return;
	}
	const ERPGItemCategory Categories[] = {
		ERPGItemCategory::All,
		ERPGItemCategory::Weapon,
		ERPGItemCategory::Armor,
		ERPGItemCategory::Potion,
		ERPGItemCategory::Material
	};
	for (const ERPGItemCategory Category : Categories)
	{
		URailEntryBase* Entry = CreateWidget<URailEntryBase>(this,
			RailEntryClass ? RailEntryClass : TSubclassOf<URailEntryBase>(URailEntryBase::StaticClass()));
		if (!Entry)
		{
			continue;
		}
		Entry->SetEntry(InventoryCategoryToEntryId(Category), URPGSystemLibrary::GetCategoryLabel(Category));
		Entry->OnEntryClicked.AddUniqueDynamic(this, &UInventoryPanelBase::HandleRailClicked);
		RailBox->AddChildToVerticalBox(Entry);
	}
	MarkRailSelection();
}

void UInventoryPanelBase::MarkRailSelection()
{
	if (!RailBox)
	{
		return;
	}
	const FName SelectedId = InventoryCategoryToEntryId(Filter);
	for (UWidget* Child : RailBox->GetAllChildren())
	{
		if (URailEntryBase* Entry = Cast<URailEntryBase>(Child))
		{
			Entry->SetSelected(Entry->GetEntryId() == SelectedId);
		}
	}
}

void UInventoryPanelBase::SetFilter(ERPGItemCategory InFilter)
{
	Filter = InFilter;
	if (SelectedKey.IsValid() && Inventory)
	{
		const TArray<FRPGItemDisplay> Displays = Inventory->GetDisplayList(Filter);
		const bool bStillVisible = Displays.ContainsByPredicate(
			[this](const FRPGItemDisplay& Display) { return Display.Item == SelectedKey.Item && Display.Level == SelectedKey.Level; });
		if (!bStillVisible)
		{
			SelectedKey = FRPGItemKey();
		}
	}
	RequestRefresh();
}

void UInventoryPanelBase::RefreshForPanel()
{
	RefreshGold();
	MarkRailSelection();
	RebuildGrid();
	RebuildEquipmentRow();
	PruneSelection();
	RefreshDetail();
}

void UInventoryPanelBase::RebuildGrid()
{
	if (!InventoryGrid || !Inventory)
	{
		return;
	}
	InventoryGrid->ClearChildren();

	const TArray<FRPGItemDisplay> Displays = Inventory->GetDisplayList(Filter);
	const int32 Total = FMath::Max(Displays.Num(), MinSlots);
	for (int32 Index = 0; Index < Total; ++Index)
	{
		URPGItem* Item = Displays.IsValidIndex(Index) ? Displays[Index].Item : nullptr;
		const int32 Level = Displays.IsValidIndex(Index) ? Displays[Index].Level : 1;
		const int32 Count = Displays.IsValidIndex(Index) ? Displays[Index].Count : 0;
		const bool bEquipped = Displays.IsValidIndex(Index) && Displays[Index].bEquipped;

		UItemTileBase* Tile = CreateWidget<UItemTileBase>(this,
			TileClass ? TileClass : TSubclassOf<UItemTileBase>(UItemTileBase::StaticClass()));
		if (!Tile)
		{
			continue;
		}
		Tile->Configure(Item, Level, Count, bEquipped);
		Tile->SetSelected(Item && FRPGItemKey(Item, Level) == SelectedKey);
		Tile->OnSlotClicked.AddUniqueDynamic(this, &UInventoryPanelBase::HandleSlotClicked);
		Tile->OnSlotDoubleClicked.AddUniqueDynamic(this, &UInventoryPanelBase::HandleSlotDoubleClicked);

		if (UUniformGridSlot* GridSlot = InventoryGrid->AddChildToUniformGrid(Tile, Index / GridColumns, Index % GridColumns))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UInventoryPanelBase::RebuildEquipmentRow()
{
	if (!EquipmentRow || !Inventory)
	{
		return;
	}
	EquipmentRow->ClearChildren();

	const TArray<FRPGItemSlot> Slots = Inventory->GetEquipmentSlots();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		UItemTileBase* Tile = CreateWidget<UItemTileBase>(this,
			TileClass ? TileClass : TSubclassOf<UItemTileBase>(UItemTileBase::StaticClass()));
		if (!Tile)
		{
			continue;
		}
		const FRPGItemKey SlottedKey = Inventory->GetSlottedItemKey(Slots[Index]);
		Tile->ConfigureEquipSlot(Slots[Index], SlottedKey.Item, SlottedKey.Level);
		Tile->OnEquipSlotClicked.AddUniqueDynamic(this, &UInventoryPanelBase::HandleEquipSlotClicked);
		EquipmentRow->AddChildToHorizontalBox(Tile);
	}
}

void UInventoryPanelBase::PruneSelection()
{
	if (!SelectedKey.IsValid())
	{
		return;
	}
	if (!Inventory || Inventory->CountItem(SelectedKey.Item, SelectedKey.Level) <= 0)
	{
		SelectedKey = FRPGItemKey();
		return;
	}
	const TArray<FRPGItemDisplay> Displays = Inventory->GetDisplayList(Filter);
	const bool bStillVisible = Displays.ContainsByPredicate(
		[this](const FRPGItemDisplay& Display) { return Display.Item == SelectedKey.Item && Display.Level == SelectedKey.Level; });
	if (!bStillVisible)
	{
		SelectedKey = FRPGItemKey();
	}
}

void UInventoryPanelBase::RefreshDetail()
{
	const bool bHasSelection = SelectedKey.IsValid() && Inventory && Inventory->CountItem(SelectedKey.Item, SelectedKey.Level) > 0;
	if (DetailPanel)
	{
		if (bHasSelection)
		{
			DetailPanel->SetItem(SelectedKey.Item, Inventory->CountItem(SelectedKey.Item, SelectedKey.Level),
				SelectedKey.Level, EItemDetailContext::Inventory, INDEX_NONE);
		}
		else
		{
			DetailPanel->Clear();
		}
	}
	if (DiscardButton)
	{
		DiscardButton->SetIsEnabled(bHasSelection);
	}
	if (UseButton)
	{
		UseButton->SetIsEnabled(bHasSelection && SelectedKey.Item->UseEffect != nullptr);
	}
}

void UInventoryPanelBase::HandleInventoryChanged()
{
	RequestRefresh();
}

void UInventoryPanelBase::HandleRailClicked(FName EntryId)
{
	SetFilter(InventoryEntryIdToCategory(EntryId));
}

void UInventoryPanelBase::HandleSlotClicked(URPGItem* Item, int32 Level, bool bFromShop)
{
	SelectedKey = Item ? FRPGItemKey(Item, Level) : FRPGItemKey();
	if (InventoryGrid)
	{
		for (UWidget* Child : InventoryGrid->GetAllChildren())
		{
			if (UItemTileBase* Tile = Cast<UItemTileBase>(Child))
			{
				Tile->SetSelected(Tile->GetItem() && FRPGItemKey(Tile->GetItem(), Tile->GetLevel()) == SelectedKey);
			}
		}
	}
	RefreshDetail();
}

void UInventoryPanelBase::HandleEquipSlotClicked(FRPGItemSlot EquipSlot, URPGItem* Item, int32 Level)
{
	if (!Inventory || !Item)
	{
		return;
	}
	FText Feedback;
	Inventory->UnequipSlot(EquipSlot, Feedback);
	ShowToast(Feedback);
}

void UInventoryPanelBase::HandleSlotDoubleClicked(URPGItem* Item, int32 Level)
{
	if (!Inventory || !Item)
	{
		return;
	}
	const FRPGItemKey Key(Item, Level);
	if (!Inventory->CanEquip(Key))
	{
		return;
	}

	FText Feedback;
	if (Inventory->IsEquipped(Key))
	{
		Inventory->UnequipItem(Key, Feedback);
	}
	else
	{
		Inventory->EquipItem(Key, Feedback);
	}
	ShowToast(Feedback);
}

void UInventoryPanelBase::HandleDiscardClicked()
{
	if (!Inventory || !SelectedKey.IsValid())
	{
		return;
	}
	FText Feedback;
	Inventory->TryRemoveItem(SelectedKey, 1, Feedback);
	ShowToast(Feedback);
}

void UInventoryPanelBase::HandleUseClicked()
{
	if (!Inventory || !SelectedKey.IsValid() || !SelectedKey.Item->UseEffect)
	{
		return;
	}
	FText Feedback;
	Inventory->UseItem(SelectedKey, Feedback);
	ShowToast(Feedback);
}
