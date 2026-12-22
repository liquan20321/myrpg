#include "UI/ShopPanelBase.h"
#include "UI/ItemTileBase.h"
#include "UI/RailEntryBase.h"
#include "UI/ItemDetailBase.h"
#include "Inventory/RPGInventoryComponent.h"
#include "Inventory/RPGShopComponent.h"
#include "Items/RPGItem.h"
#include "RPGSystemLibrary.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "UObject/Class.h"

namespace
{
	FName ShopCategoryToEntryId(ERPGItemCategory Category)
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

	ERPGItemCategory ShopEntryIdToCategory(FName EntryId)
	{
		const int64 Value = StaticEnum<ERPGItemCategory>()->GetValueByName(EntryId);
		return Value == INDEX_NONE ? ERPGItemCategory::All : static_cast<ERPGItemCategory>(Value);
	}
}

void UShopPanelBase::Init(URPGInventoryComponent* InInventory, URPGShopComponent* InShop)
{
	InitFrame(InInventory);
	Shop = InShop;
	SetTitle(FText::FromString(TEXT("商店")));
	if (Inventory)
	{
		Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UShopPanelBase::HandleInventoryChanged);
	}
	BuildRail();
}

void UShopPanelBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (ActionButton)
	{
		ActionButton->OnClicked.AddUniqueDynamic(this, &UShopPanelBase::HandleActionClicked);
	}
}

void UShopPanelBase::BuildRail()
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
		Entry->SetEntry(ShopCategoryToEntryId(Category), URPGSystemLibrary::GetCategoryLabel(Category));
		Entry->OnEntryClicked.AddUniqueDynamic(this, &UShopPanelBase::HandleRailClicked);
		RailBox->AddChildToVerticalBox(Entry);
	}
	MarkRailSelection();
}

void UShopPanelBase::MarkRailSelection()
{
	if (!RailBox)
	{
		return;
	}
	const FName SelectedId = ShopCategoryToEntryId(ShopFilter);
	for (UWidget* Child : RailBox->GetAllChildren())
	{
		if (URailEntryBase* Entry = Cast<URailEntryBase>(Child))
		{
			Entry->SetSelected(Entry->GetEntryId() == SelectedId);
		}
	}
}

void UShopPanelBase::SetShopFilter(ERPGItemCategory InFilter)
{
	ShopFilter = InFilter;
	RequestRefresh();
}

void UShopPanelBase::RefreshForPanel()
{
	RefreshGold();
	MarkRailSelection();
	RebuildShopGrid();
	RebuildInventoryGrid();
	PruneSelection();
	RefreshDetail();
}

void UShopPanelBase::RebuildShopGrid()
{
	if (!ShopGrid || !Shop)
	{
		return;
	}
	ShopGrid->ClearChildren();
	const TArray<FRPGItemDisplay> Displays = Shop->GetShopDisplay(ShopFilter);
	for (int32 Index = 0; Index < Displays.Num(); ++Index)
	{
		URPGItem* Item = Displays[Index].Item;
		if (!Item)
		{
			continue;
		}
		UItemTileBase* Tile = CreateWidget<UItemTileBase>(this,
			TileClass ? TileClass : TSubclassOf<UItemTileBase>(UItemTileBase::StaticClass()));
		if (!Tile)
		{
			continue;
		}
		Tile->ConfigureShop(Item, Displays[Index].Level, Item->GetBuyPrice());
		Tile->SetSelected(FRPGItemKey(Item, Displays[Index].Level) == SelectedKey && bSelectedFromShop);
		Tile->OnSlotClicked.AddUniqueDynamic(this, &UShopPanelBase::HandleSlotClicked);

		if (UUniformGridSlot* GridSlot = ShopGrid->AddChildToUniformGrid(Tile, Index / GridColumns, Index % GridColumns))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UShopPanelBase::RebuildInventoryGrid()
{
	if (!InventoryGrid || !Inventory)
	{
		return;
	}
	InventoryGrid->ClearChildren();
	const TArray<FRPGItemDisplay> Displays = Inventory->GetDisplayList(ERPGItemCategory::All);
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
		Tile->SetSelected(Item && FRPGItemKey(Item, Level) == SelectedKey && !bSelectedFromShop);
		Tile->OnSlotClicked.AddUniqueDynamic(this, &UShopPanelBase::HandleSlotClicked);

		if (UUniformGridSlot* GridSlot = InventoryGrid->AddChildToUniformGrid(Tile, Index / GridColumns, Index % GridColumns))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UShopPanelBase::MarkGridSelection()
{
	const auto MarkGrid = [this](UUniformGridPanel* Grid, bool bIsShop)
	{
		if (!Grid)
		{
			return;
		}
		for (UWidget* Child : Grid->GetAllChildren())
		{
			if (UItemTileBase* Tile = Cast<UItemTileBase>(Child))
			{
				Tile->SetSelected(Tile->GetItem()
					&& FRPGItemKey(Tile->GetItem(), Tile->GetLevel()) == SelectedKey
					&& Tile->IsShopTile() == bIsShop);
			}
		}
	};
	MarkGrid(ShopGrid, true);
	MarkGrid(InventoryGrid, false);
}

void UShopPanelBase::PruneSelection()
{
	if (!SelectedKey.IsValid())
	{
		return;
	}

	if (bSelectedFromShop)
	{
		if (!Shop)
		{
			SelectedKey = FRPGItemKey();
			return;
		}
		const TArray<FRPGItemDisplay> Displays = Shop->GetShopDisplay(ERPGItemCategory::All);
		const bool bStillSold = Displays.ContainsByPredicate(
			[this](const FRPGItemDisplay& Display) { return Display.Item == SelectedKey.Item && Display.Level == SelectedKey.Level; });
		if (!bStillSold)
		{
			SelectedKey = FRPGItemKey();
		}
	}
	else if (!Inventory || Inventory->CountItem(SelectedKey.Item, SelectedKey.Level) <= 0)
	{
		SelectedKey = FRPGItemKey();
	}
}

void UShopPanelBase::RefreshDetail()
{
	URPGItem* Item = SelectedKey.Item;
	const bool bHasSelection = Item && Inventory;
	if (DetailPanel)
	{
		if (bHasSelection)
		{
			const int32 Count = Inventory->CountItem(Item, SelectedKey.Level);
			const int32 Stock = bSelectedFromShop && Shop ? Shop->GetStockCount(Item, SelectedKey.Level) : INDEX_NONE;
			DetailPanel->SetItem(Item, Count, SelectedKey.Level,
				bSelectedFromShop ? EItemDetailContext::ShopShelf : EItemDetailContext::ShopBag, Stock);
		}
		else
		{
			DetailPanel->Clear();
		}
	}
	if (ActionButtonText)
	{
		ActionButtonText->SetText(bHasSelection
			? FText::FromString(bSelectedFromShop ? TEXT("购买") : TEXT("出售"))
			: FText::GetEmpty());
	}
	if (ActionButton)
	{
		ActionButton->SetIsEnabled(bHasSelection);
	}
}

void UShopPanelBase::HandleInventoryChanged()
{
	RequestRefresh();
}

void UShopPanelBase::HandleRailClicked(FName EntryId)
{
	SetShopFilter(ShopEntryIdToCategory(EntryId));
}

void UShopPanelBase::HandleSlotClicked(URPGItem* Item, int32 Level, bool bFromShop)
{
	if (!Item)
	{
		return;
	}
	SelectedKey = FRPGItemKey(Item, Level);
	bSelectedFromShop = bFromShop;
	MarkGridSelection();
	RefreshDetail();
}

void UShopPanelBase::HandleActionClicked()
{
	if (!Shop || !Inventory || !SelectedKey.IsValid())
	{
		return;
	}
	FText Feedback;
	if (bSelectedFromShop)
	{
		Shop->Buy(SelectedKey.Item, SelectedKey.Level, 1, Feedback);
	}
	else
	{
		Shop->Sell(SelectedKey, 1, Feedback);
	}
	ShowToast(Feedback);
}
