
#pragma once

#include "UObject/PrimaryAssetId.h"
#include "RPGTypes.generated.h"

class URPGItem;
class ARPGCharacterBase;

USTRUCT(BlueprintType)
struct MYRPG_API FRPGItemSlot
{
	GENERATED_BODY()

	FRPGItemSlot()
		: SlotNumber(-1)
	{}

	FRPGItemSlot(const FPrimaryAssetType& InItemType, int32 InSlotNumber)
		: ItemType(InItemType)
		, SlotNumber(InSlotNumber)
	{}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Item)
	FPrimaryAssetType ItemType;//物品分类

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Item)
	int32 SlotNumber;//在该物品分类下的第slotnumber个。

	bool operator==(const FRPGItemSlot& Other) const
	{
		return ItemType == Other.ItemType && SlotNumber == Other.SlotNumber;
	}
	bool operator!=(const FRPGItemSlot& Other) const
	{
		return !(*this == Other);
	}

	friend inline uint32 GetTypeHash(const FRPGItemSlot& Key)
	{
		uint32 Hash = 0;

		Hash = HashCombine(Hash, GetTypeHash(Key.ItemType));
		Hash = HashCombine(Hash, (uint32)Key.SlotNumber);
		return Hash;
	}//使自定义键位哈希键的必要操作。还有上面的两个重载

	bool IsValid() const
	{
		return ItemType.IsValid() && SlotNumber >= 0;
	}
};

USTRUCT(BlueprintType)
struct MYRPG_API FRPGItemKey
{
	GENERATED_BODY()

	FRPGItemKey()
		: Level(1)
	{}

	FRPGItemKey(URPGItem* InItem, int32 InLevel)
		: Item(InItem)
		, Level(InLevel)
	{}

	UPROPERTY(BlueprintReadOnly, Category = Item)
	TObjectPtr<URPGItem> Item = nullptr;//指向物品的指针

	UPROPERTY(BlueprintReadOnly, Category = Item)
	int32 Level = 1;//物品等级

	bool operator==(const FRPGItemKey& Other) const
	{
		return Item == Other.Item && Level == Other.Level;
	}
	bool operator!=(const FRPGItemKey& Other) const
	{
		return !(*this == Other);
	}

	friend inline uint32 GetTypeHash(const FRPGItemKey& Key)
	{
		return HashCombine(GetTypeHash(Key.Item.Get()), GetTypeHash(Key.Level));
	}

	bool IsValid() const
	{
		return Item != nullptr && Level > 0;
	}
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnSlottedItemChangedNative, FRPGItemSlot, FRPGItemKey);

DECLARE_MULTICAST_DELEGATE(FOnInventoryLoadedNative);

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnRPGCharacterKilledNative, ARPGCharacterBase*, ARPGCharacterBase*);
