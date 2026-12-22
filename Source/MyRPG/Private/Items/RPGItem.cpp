
#include "Items/RPGItem.h"

FPrimaryAssetId URPGItem::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(ItemType, ItemId);
}
