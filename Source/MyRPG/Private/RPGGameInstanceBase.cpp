#include "RPGGameInstanceBase.h"
#include "RPGSystemLibrary.h"
#include "Items/RPGItem.h"
#include "Data/RPGDataAssets.h"

// 注册表是 FindItem / 读档 / 拾取 / 任务奖励的唯一入口，ItemId 缺失或重复都只会静默丢数据
static void ValidateItemRegistry()
{
	URPGGameDataAsset* GameData = URPGSystemLibrary::GetGameData();
	if (!GameData)
	{
		UE_LOG(LogMyRPG, Error, TEXT("[RPG] 物品注册表校验: 未加载到 GameData（检查 DefaultGame.ini 的 GameData 路径）。"));
		return;
	}

	TMap<FName, const URPGItem*> SeenItems;
	int32 ErrorCount = 0;
	for (const URPGItem* Item : GameData->Items)
	{
		if (!Item)
		{
			UE_LOG(LogMyRPG, Error, TEXT("[RPG] 物品注册表校验: Items 中存在空条目。"));
			++ErrorCount;
			continue;
		}
		if (Item->ItemId.IsNone())
		{
			UE_LOG(LogMyRPG, Error, TEXT("[RPG] 物品注册表校验: %s 未填 ItemId，无法被注册表/存档引用。"), *Item->GetName());
			++ErrorCount;
			continue;
		}
		if (const URPGItem* const* Existing = SeenItems.Find(Item->ItemId))
		{
			UE_LOG(LogMyRPG, Error, TEXT("[RPG] 物品注册表校验: ItemId '%s' 重复（%s 与 %s），FindItem 只会返回第一个。"),
				*Item->ItemId.ToString(), *(*Existing)->GetName(), *Item->GetName());
			++ErrorCount;
			continue;
		}
		SeenItems.Add(Item->ItemId, Item);
	}

	if (ErrorCount > 0)
	{
		UE_LOG(LogMyRPG, Error, TEXT("[RPG] 物品注册表校验完成: %d 处错误，请检查 DA_RPGGameData.Items。"), ErrorCount);
	}
}

void URPGGameInstanceBase::Init()
{
	Super::Init();
	ValidateItemRegistry();
}

bool URPGGameInstanceBase::IsValidItemSlot(FRPGItemSlot ItemSlot) const
{
	if (ItemSlot.IsValid())
	{
		const int32* FoundCount = ItemSlotsPerType.Find(ItemSlot.ItemType);

		if (FoundCount)
		{
			return ItemSlot.SlotNumber < *FoundCount;
		}
	}
	return false;
}