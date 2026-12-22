
#include "RPGSystemLibrary.h"
#include "Inventory/RPGInventoryComponent.h"
#include "Quests/RPGQuestComponent.h"
#include "Dialogs/RPGDialogSubsystem.h"
#include "Inventory/RPGShopComponent.h"
#include "Data/RPGDataAssets.h"
#include "Items/RPGItem.h"
#include "GameplayEffect.h"
#include "RPGAssetManager.h"
#include "RPGPlayerControllerBase.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "UObject/Class.h"


namespace
{
	FORCEINLINE UWorld* RPGGetWorld(const UObject* WorldContext)
	{
		return GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	}//UE里规定全局变量要以G开头，这个变量是Engine/Engine.h引入的 它携带多个信息，
	//当前正在使用的世界：`GetWorldFromContextObject` （本文件用的就是这条）、
	//世界切换；GameInstance、当前关卡、加载进度；帧时间、最大帧率等引擎级参数；
	//本地玩家与视口，引擎是否正在退出（`IsExitRequested` ）。
	
    //这里是为了单机和联机情况都能拿到正确的，纯单机的话只需要一行就行了 World->GetFirstPlayerController();
	ARPGPlayerControllerBase* RPGGetPlayerController(const UObject* WorldContext)
	{
		if (!WorldContext)
		{
			return nullptr;
		}
		if (const APlayerController* PC = Cast<APlayerController>(WorldContext))
		{
			return const_cast<ARPGPlayerControllerBase*>(Cast<ARPGPlayerControllerBase>(PC));
		}
		if (const APawn* Pawn = Cast<APawn>(WorldContext))
		{
			if (ARPGPlayerControllerBase* PawnPC = Cast<ARPGPlayerControllerBase>(Pawn->GetController()))
			{
				return PawnPC;
			}
		}
		UWorld* World = RPGGetWorld(WorldContext);
		return World ? Cast<ARPGPlayerControllerBase>(World->GetFirstPlayerController()) : nullptr;
	}

	void RPGLogMissingPlayerController(bool& bWarned, const TCHAR* InFunctionName)
	{
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogMyRPG, Warning, TEXT("[RPG] %s: PlayerController 不是 ARPGPlayerControllerBase（或其蓝图子类）或不存在。"), InFunctionName);
			return;
		}
		UE_LOG(LogMyRPG, Verbose, TEXT("[RPG] %s: PlayerController 不是 ARPGPlayerControllerBase（或其蓝图子类）或不存在。"), InFunctionName);
	}//限定每条报错只出一次。

	FText RPGGetEnumLabel(const UEnum* EnumPtr, int64 Value)
	{
		return EnumPtr ? EnumPtr->GetDisplayNameTextByValue(Value) : FText::GetEmpty();
	}//将枚举转文本。
}

URPGInventoryComponent* URPGSystemLibrary::GetInventory(const UObject* WorldContext)
{
	if (ARPGPlayerControllerBase* RPGControllerBase = RPGGetPlayerController(WorldContext))
	{
		return RPGControllerBase->GetInventoryComponent();
	}
	static bool bWarned = false;
	RPGLogMissingPlayerController(bWarned, TEXT("GetInventory"));
	return nullptr;
}

URPGQuestComponent* URPGSystemLibrary::GetQuest(const UObject* WorldContext)
{
	if (ARPGPlayerControllerBase* RPGControllerBase = RPGGetPlayerController(WorldContext))
	{
		return RPGControllerBase->GetQuestComponent();
	}
	static bool bWarned = false;
	RPGLogMissingPlayerController(bWarned, TEXT("GetQuest"));
	return nullptr;
}

URPGDialogSubsystem* URPGSystemLibrary::GetDialogSubsystem(const UObject* WorldContext)
{
	UWorld* World = RPGGetWorld(WorldContext);
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<URPGDialogSubsystem>() : nullptr;
}//对话信息是保存在gameinstance上，所以此处特殊一点。要先拿gameinstance


URPGGameDataAsset* URPGSystemLibrary::GetGameData()
{
	const URPGSettings* Settings = URPGSettings::Get();
	if (!Settings)
	{
		return nullptr;
	}
	return Settings->GameData.LoadSynchronous();
}//拿资产。

ERPGItemCategory URPGSystemLibrary::GetItemCategory(const URPGItem* Item)
{
	if (!Item)
	{
		return ERPGItemCategory::All;
	}
	const FPrimaryAssetType& Type = Item->ItemType;
	if (Type == URPGAssetManager::WeaponItemType)
	{
		return ERPGItemCategory::Weapon;
	}
	if (Type == URPGAssetManager::ArmorItemType)
	{
		return ERPGItemCategory::Armor;
	}
	if (Type == URPGAssetManager::PotionItemType)
	{
		return ERPGItemCategory::Potion;
	}
	if (Type == URPGAssetManager::MaterialItemType)
	{
		return ERPGItemCategory::Material;
	}
	return ERPGItemCategory::All;
}

bool URPGSystemLibrary::ReportQuestEvent(const UObject* WorldContext, ERPGObjectiveType EventType, FName TargetId, int32 Count)
{
	if (URPGQuestComponent* Quest = GetQuest(WorldContext))
	{
		FText Feedback;
		const bool bReported = Quest->ReportEvent(EventType, TargetId, Count, Feedback);
		if (!bReported)
		{
			UE_LOG(LogMyRPG, Verbose, TEXT("[RPG] ReportQuestEvent: 事件未被接收，TargetId=%s，Count=%d，Feedback=%s"),
				*TargetId.ToString(), Count, *Feedback.ToString());
		}
		return bReported;
	}
	return false;
}

void URPGSystemLibrary::OpenShop(const UObject* WorldContext, URPGShopComponent* Shop)
{
	if (!Shop)
	{
		UE_LOG(LogMyRPG, Warning, TEXT("[RPG] OpenShop: 传入的 Shop 为空，无法打开商店。"));
		return;
	}
	if (ARPGPlayerControllerBase* RPGControllerBase = RPGGetPlayerController(WorldContext))
	{
		RPGControllerBase->OpenShop(Shop);
		return;
	}
	static bool bWarned = false;
	RPGLogMissingPlayerController(bWarned, TEXT("OpenShop"));
}
//拿到物品的等等信息
FText URPGSystemLibrary::GetCategoryLabel(ERPGItemCategory Category)
{
	return RPGGetEnumLabel(StaticEnum<ERPGItemCategory>(), static_cast<int64>(Category));
}

FText URPGSystemLibrary::GetRarityLabel(ERPGItemRarity Rarity)
{
	return RPGGetEnumLabel(StaticEnum<ERPGItemRarity>(), static_cast<int64>(Rarity));
}

FText URPGSystemLibrary::GetStatusLabel(ERPGQuestStatus Status)
{
	return RPGGetEnumLabel(StaticEnum<ERPGQuestStatus>(), static_cast<int64>(Status));
}
