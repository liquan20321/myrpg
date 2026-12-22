#include "UI/ItemDetailBase.h"
#include "UI/StatRowBase.h"
#include "Items/RPGItem.h"
#include "RPGSystemLibrary.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

void UItemDetailBase::SetItem(URPGItem* Item, int32 Count, int32, EItemDetailContext Context, int32 StockCount)
{
	if (!Item)
	{
		Clear();
		return;
	}

	if (DetailIcon)
	{
		DetailIcon->SetBrush(Item->ItemIcon);
		DetailIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (DetailName)
	{
		DetailName->SetText(Item->ItemName);
	}
	if (DetailCategory)
	{
		DetailCategory->SetText(URPGSystemLibrary::GetCategoryLabel(URPGSystemLibrary::GetItemCategory(Item)));
	}
	if (DetailDescription)
	{
		DetailDescription->SetText(Item->ItemDescription);
	}
	if (RowsBox)
	{
		RowsBox->ClearChildren();
	}

	if (Context == EItemDetailContext::ShopShelf)
	{
		AddRow(FText::FromString(TEXT("价格")), FText::Format(FText::FromString(TEXT("{0} 金币")), FText::AsNumber(Item->GetBuyPrice())));
	}
	else if (Context == EItemDetailContext::ShopBag)
	{
		AddRow(FText::FromString(TEXT("价格")), FText::Format(FText::FromString(TEXT("{0} 金币")), FText::AsNumber(Item->GetSellPrice())));
	}
	AddRow(FText::FromString(TEXT("拥有")), FText::AsNumber(Count));
	AddRow(FText::FromString(TEXT("品质")), URPGSystemLibrary::GetRarityLabel(Item->Rarity));
	if (Context == EItemDetailContext::Inventory)
	{
		AddRow(FText::FromString(TEXT("堆叠上限")), FText::AsNumber(Item->MaxCount));
	}
	if (Context == EItemDetailContext::ShopShelf)
	{
		AddRow(FText::FromString(TEXT("库存")), StockCount < 0 ? FText::FromString(TEXT("无限")) : FText::AsNumber(StockCount));
	}
	if (!Item->Stats.IsEmpty())
	{
		AddRow(FText::FromString(TEXT("属性")), Item->Stats);
	}
}

void UItemDetailBase::Clear()
{
	if (DetailIcon)
	{
		DetailIcon->SetVisibility(ESlateVisibility::Hidden);
	}
	if (DetailName) { DetailName->SetText(FText::GetEmpty()); }
	if (DetailCategory) { DetailCategory->SetText(FText::GetEmpty()); }
	if (DetailDescription) { DetailDescription->SetText(FText::GetEmpty()); }
	if (RowsBox)
	{
		RowsBox->ClearChildren();
	}
}

void UItemDetailBase::AddRow(FText Label, FText Value)
{
	if (!RowsBox)
	{
		return;
	}
	UStatRowBase* Row = CreateWidget<UStatRowBase>(this,
		StatRowClass ? StatRowClass : TSubclassOf<UStatRowBase>(UStatRowBase::StaticClass()));
	if (!Row)
	{
		return;
	}
	Row->SetRow(Label, Value);
	RowsBox->AddChildToVerticalBox(Row);
}
