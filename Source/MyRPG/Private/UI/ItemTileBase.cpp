#include "UI/ItemTileBase.h"
#include "Items/RPGItem.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UItemTileBase::Configure(URPGItem* InItem, int32 InLevel, int32 InCount, bool bInEquipped)
{
	Item = InItem;
	Level = InLevel;
	Count = InCount;
	Price = 0;
	bShopTile = false;
	bEquippedMark = bInEquipped;
	bEquipTile = false;
	RefreshAppearance();
}

void UItemTileBase::ConfigureShop(URPGItem* InItem, int32 InLevel, int32 InPrice)
{
	Item = InItem;
	Level = InLevel;
	Count = 0;
	Price = InPrice;
	bShopTile = true;
	bEquippedMark = false;
	bEquipTile = false;
	RefreshAppearance();
}

void UItemTileBase::ConfigureEquipSlot(FRPGItemSlot InSlot, URPGItem* InItem, int32 InLevel)
{
	Item = InItem;
	Level = InLevel;
	Count = 0;
	Price = 0;
	bShopTile = false;
	bEquippedMark = false;
	bEquipTile = true;
	EquipSlot = InSlot;
	RefreshAppearance();
}

void UItemTileBase::SetSelected(bool bInSelected)
{
	if (bSelected == bInSelected)
	{
		return;
	}
	bSelected = bInSelected;
	OnSelectedChanged(bSelected);
}

void UItemTileBase::RefreshAppearance()
{
	if (!Item)
	{
		if (TileIcon) { TileIcon->SetVisibility(ESlateVisibility::Hidden); }
		if (TileCount) { TileCount->SetText(FText::GetEmpty()); }
		if (TileLevel) { TileLevel->SetText(FText::GetEmpty()); }
		if (TilePrice) { TilePrice->SetText(FText::GetEmpty()); }
		if (TilePriceIcon) { TilePriceIcon->SetVisibility(ESlateVisibility::Collapsed); }
		SetToolTipText(FText::GetEmpty());
		return;
	}

	if (TileIcon)
	{
		TileIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		TileIcon->SetBrush(Item->ItemIcon);
	}
	if (TileCount)
	{
		TileCount->SetText(!bEquipTile && Count > 1
			? FText::Format(FText::FromString(TEXT("x{0}")), FText::AsNumber(Count))
			: FText::GetEmpty());
	}
	if (TileLevel)
	{
		TileLevel->SetText(FText::Format(FText::FromString(TEXT("Lv.{0}")), FText::AsNumber(Level)));
	}
	if (TilePrice)
	{
		TilePrice->SetText(bShopTile ? FText::AsNumber(Price) : FText::GetEmpty());
	}
	if (TilePriceIcon)
	{
		TilePriceIcon->SetVisibility(bShopTile ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	SetToolTipText(bEquippedMark
		? FText::Format(FText::FromString(TEXT("{0}（已装备）")), Item->ItemName)
		: Item->ItemName);
}

FReply UItemTileBase::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (bEquipTile)
		{
			OnEquipSlotClicked.Broadcast(EquipSlot, Item, Level);
		}
		else if (Item)
		{
			OnSlotClicked.Broadcast(Item, Level, bShopTile);
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UItemTileBase::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton
		&& Item && !bShopTile && !bEquipTile)
	{
		OnSlotDoubleClicked.Broadcast(Item, Level);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}
