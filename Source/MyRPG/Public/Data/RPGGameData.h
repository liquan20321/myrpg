
#pragma once

#include "MyRPG.h"
#include "RPGGameData.generated.h"

class URPGItem;
class URPGQuestDefinition;

UENUM(BlueprintType)
enum class ERPGItemCategory : uint8
{
	Weapon		UMETA(DisplayName = "武器"),
	Armor		UMETA(DisplayName = "防具"),
	Potion		UMETA(DisplayName = "药水"),
	Material	UMETA(DisplayName = "材料"),
	All			= 255 UMETA(DisplayName = "全部")
};

UENUM(BlueprintType)
enum class ERPGItemAction : uint8
{
	Upgradable	UMETA(DisplayName = "培养"),
	Usable		UMETA(DisplayName = "使用"),
	None		UMETA(DisplayName = "无操作")
};

UENUM(BlueprintType)
enum class ERPGItemRarity : uint8
{
	Common		UMETA(DisplayName = "普通"),
	Uncommon	UMETA(DisplayName = "优秀"),
	Rare		UMETA(DisplayName = "稀有"),
	Epic		UMETA(DisplayName = "史诗"),
	Legendary	UMETA(DisplayName = "传说")
};

UENUM(BlueprintType)
enum class ERPGQuestCategory : uint8
{
	Main		UMETA(DisplayName = "主线"),
	Side		UMETA(DisplayName = "支线")
};

UENUM(BlueprintType)
enum class ERPGQuestStatus : uint8
{
	Locked		UMETA(DisplayName = "未解锁"),
	Available	UMETA(DisplayName = "可接取"),
	InProgress	UMETA(DisplayName = "进行中"),
	Completed	UMETA(DisplayName = "已完成"),
	Claimed		UMETA(DisplayName = "已领取")
};

UENUM(BlueprintType)
enum class ERPGObjectiveType : uint8
{
	Collect		UMETA(DisplayName = "收集"),
	Kill		UMETA(DisplayName = "消灭"),
	Talk		UMETA(DisplayName = "对话"),
	Reach		UMETA(DisplayName = "到达")
};


USTRUCT(BlueprintType)
struct FRPGItemDisplay
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	TObjectPtr<URPGItem> Item = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	int32 Count = 0;

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	int32 Level = 1;

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	bool bEquipped = false;

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	bool bEmpty = true;
};

USTRUCT(BlueprintType)
struct FRPGQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	ERPGObjectiveType Type = ERPGObjectiveType::Talk;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	FName TargetId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest, meta = (ClampMin = "1"))
	int32 TargetCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	FText Description;
};

USTRUCT(BlueprintType)
struct FRPGQuestRewardItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	FText ItemName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest, meta = (ClampMin = "1"))
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest, meta = (ClampMin = "1"))
	int32 ItemLevel = 1;
};

USTRUCT(BlueprintType)
struct FRPGQuestReward
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	int32 Gold = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	int32 Exp = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	TArray<FRPGQuestRewardItem> Items;
};
//规定任务id和任务状态，还有计数
USTRUCT(BlueprintType)
struct FRPGQuestRuntime
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	FName QuestId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	ERPGQuestStatus Status = ERPGQuestStatus::Available;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Quest)
	TArray<int32> Progress;
};

UENUM(BlueprintType)
enum class ERPGDialogChoiceAction : uint8
{
	None,
	OpenShop
};

USTRUCT(BlueprintType)
struct FRPGDialogChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Dialog)
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Dialog)
	int32 TargetNodeId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Dialog)
	ERPGDialogChoiceAction Action = ERPGDialogChoiceAction::None;
};

USTRUCT(BlueprintType)
struct FRPGDialogNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Dialog)
	FText Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Dialog, meta = (MultiLine = true))
	FText Content;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Dialog)
	bool bSpeakerOnLeft = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Dialog)
	int32 NextNodeId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Dialog)
	TArray<FRPGDialogChoice> Choices;
};

USTRUCT(BlueprintType)
struct FRPGQuestDisplay
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = Quest)
	TObjectPtr<URPGQuestDefinition> Definition;

	UPROPERTY(BlueprintReadOnly, Category = Quest)
	FRPGQuestRuntime Runtime;

	UPROPERTY(BlueprintReadOnly, Category = Quest)
	FText StatusText;

	UPROPERTY(BlueprintReadOnly, Category = Quest)
	FText ProgressText;
};

