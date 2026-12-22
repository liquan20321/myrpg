
#include "Quests/RPGQuestComponent.h"
#include "Inventory/RPGInventoryComponent.h"
#include "RPGSystemLibrary.h"
#include "Data/RPGDataAssets.h"
#include "Dialogs/RPGDialogSubsystem.h"
#include "Quests/RPGQuestState.h"
#include "RPGGameInstanceBase.h"
#include "Items/RPGItem.h"
#include "RPGCharacterBase.h"
#include "Quests/RPGKillQuestTargetInterface.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"


URPGQuestComponent::URPGQuestComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URPGQuestComponent::BeginPlay()
{
	Super::BeginPlay();
	URPGGameDataAsset* Data = URPGSystemLibrary::GetGameData();
	Definitions.Reset();
	if (Data)
	{
		for (const TObjectPtr<URPGQuestDefinition>& Def : Data->Quests)
		{
			if (Def)
			{
				Definitions.Add(Def);
			}
		}
	}
	if (Definitions.Num() == 0)
	{
		UE_LOG(LogMyRPG, Error, TEXT("[RPG] 未加载到任何任务定义（GameData 缺失或 Quests 为空），任务系统为空。"));
	}
	
	for (const TObjectPtr<URPGQuestDefinition>& Def : Definitions)
	{
		if (Def && Def->Objectives.Num() == 0)
		{
			UE_LOG(LogMyRPG, Error, TEXT("[RPG校验] 任务 %s 没有任何目标，永远无法完成。"), *Def->QuestId.ToString());
		}
	}
	
	BuildInitialRuntimes();
	OnQuestChanged.Broadcast(NAME_None);
	if (UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URPGDialogSubsystem* Dialog = GameInstance->GetSubsystem<URPGDialogSubsystem>())
		{
			Dialog->OnDialogEnded.AddUniqueDynamic(this, &URPGQuestComponent::OnDialogEnded);
		}
	}
	if (URPGGameInstanceBase* GI = GetWorld() ? GetWorld()->GetGameInstance<URPGGameInstanceBase>() : nullptr)
	{
		if (!GI->OnCharacterKilledNative.IsBoundToObject(this))
		{
			GI->OnCharacterKilledNative.AddUObject(this, &URPGQuestComponent::HandleCharacterKilled);
		}
	}
}

void URPGQuestComponent::HandleCharacterKilled(ARPGCharacterBase* VictimCharacter, ARPGCharacterBase* KillerCharacter)
{
	APawn* KillerPawn = KillerCharacter ? Cast<APawn>(KillerCharacter) : nullptr;
	AController* KillerController = KillerPawn ? KillerPawn->GetController() : nullptr;
	if (KillerController != GetOwner())
	{
		return;
	}
	const IRPGKillQuestTargetInterface* QuestTarget = Cast<IRPGKillQuestTargetInterface>(VictimCharacter);
	if (!QuestTarget)
	{
		return;
	}
	const FName KillTargetId = QuestTarget->GetKillQuestTargetId();
	if (KillTargetId == NAME_None)
	{
		return;
	}
	FText Feedback;
	ReportEvent(ERPGObjectiveType::Kill, KillTargetId, 1, Feedback);
}

void URPGQuestComponent::BuildInitialRuntimes()
{
	RPGQuestState::BuildInitial(Definitions, Runtimes);
}

void URPGQuestComponent::ResetAllQuests()
{
	Exp = 0;
	BuildInitialRuntimes();
	OnQuestChanged.Broadcast(NAME_None);
}

URPGQuestDefinition* URPGQuestComponent::FindQuestDefinition(FName QuestId) const
{
	for (const TObjectPtr<URPGQuestDefinition>& Def : Definitions)
	{
		if (Def && Def->QuestId == QuestId)
		{
			return Def;
		}
	}
	return nullptr;
}
bool URPGQuestComponent::AcceptQuest(FName QuestId, FText& OutFeedback)
{
	FRPGQuestRuntime* Runtime = nullptr;
	for (FRPGQuestRuntime& R : Runtimes)
	{
		if (R.QuestId == QuestId)
		{
			Runtime = &R;
			break;
		}
	}
	const URPGQuestDefinition* Quest = FindQuestDefinition(QuestId);
	if (!Runtime || !Quest)
	{
		OutFeedback = FText::FromString(TEXT("任务不存在"));
		return false;
	}
	if (Runtime->Status != ERPGQuestStatus::Available)
	{
		OutFeedback = FText::Format(FText::FromString(TEXT("{0} 现在不能接取")), Quest->QuestName);
		return false;
	}
	Runtime->Status = ERPGQuestStatus::InProgress;
	OutFeedback = FText::Format(FText::FromString(TEXT("已接取：{0}")), Quest->QuestName);
	BroadcastChange(QuestId);
	return true;
}

bool URPGQuestComponent::ClaimReward(FName QuestId, FText& OutFeedback)
{
	FRPGQuestRuntime* Runtime = nullptr;
	for (FRPGQuestRuntime& R : Runtimes)
	{
		if (R.QuestId == QuestId)
		{
			Runtime = &R;
			break;
		}
	}
	const URPGQuestDefinition* Quest = FindQuestDefinition(QuestId);
	if (!Runtime || !Quest)
	{
		OutFeedback = FText::FromString(TEXT("任务不存在"));
		return false;
	}
	if (Runtime->Status != ERPGQuestStatus::Completed)
	{
		OutFeedback = FText::Format(FText::FromString(TEXT("{0} 还不能领奖")), Quest->QuestName);
		return false;
	}
	URPGGameDataAsset* GameData = URPGSystemLibrary::GetGameData();
	TMap<FRPGItemKey, int32> RewardItems;
	for (const FRPGQuestRewardItem& Item : Quest->Rewards.Items)
	{
		if (Item.Quantity <= 0)
		{
			continue;
		}
		URPGItem* RewardItem = GameData ? GameData->FindItem(Item.ItemId) : nullptr;
		if (!RewardItem)
		{
			UE_LOG(LogMyRPG, Warning, TEXT("[RPG] ClaimReward: 奖励物品 %s 未注册，跳过。"), *Item.ItemId.ToString());
			continue;
		}
		RewardItems.FindOrAdd(FRPGItemKey(RewardItem, URPGInventoryComponent::ClampItemLevel(RewardItem, Item.ItemLevel))) += Item.Quantity;
	}

	if (URPGInventoryComponent* Inventory = FindPlayerInventory())
	{
		for (const TPair<FRPGItemKey, int32>& Pair : RewardItems)
		{
			if (!Inventory->CanAccept(Pair.Key.Item, Pair.Key.Level, Pair.Value))
			{
				OutFeedback = FText::FromString(TEXT("背包空间不足，无法领取奖励"));
				return false;
			}
		}

		if (Quest->Rewards.Gold != 0)
		{
			Inventory->AddGold(Quest->Rewards.Gold);
		}
		for (const TPair<FRPGItemKey, int32>& Pair : RewardItems)
		{
			int32 OutAdded = 0;
			FText AddFeedback;
			if (!Inventory->TryAddItem(Pair.Key.Item, Pair.Key.Level, Pair.Value, OutAdded, AddFeedback))
			{
				UE_LOG(LogMyRPG, Warning, TEXT("[RPG] ClaimReward: 奖励 %s Lv.%d x%d 预检通过但入包失败"), *Pair.Key.Item->ItemId.ToString(), Pair.Key.Level, Pair.Value);
			}
		}
	}
	Exp += Quest->Rewards.Exp;

	Runtime->Status = ERPGQuestStatus::Claimed;
	UnlockDependentQuests(QuestId);
	OutFeedback = FText::Format(FText::FromString(TEXT("领取奖励：金币 +{0}，经验 +{1}")),
		FText::AsNumber(Quest->Rewards.Gold), FText::AsNumber(Quest->Rewards.Exp));
	BroadcastChange(QuestId);
	return true;
}

bool URPGQuestComponent::ReportEvent(ERPGObjectiveType EventType, FName TargetId, int32 Count, FText& OutFeedback)
{
	if (Count <= 0)
	{
		OutFeedback = FText::FromString(TEXT("上报数量必须大于 0"));
		return false;
	}
	int32 Updated = 0;
	int32 CompletedNow = 0;
	for (FRPGQuestRuntime& Runtime : Runtimes)
	{
		if (Runtime.Status != ERPGQuestStatus::InProgress)
		{
			continue;
		}
		const URPGQuestDefinition* Quest = FindQuestDefinition(Runtime.QuestId);
		if (!Quest)
		{
			continue;
		}

		bool bChanged = false;
		for (int32 Index = 0; Index < Quest->Objectives.Num(); ++Index)
		{
			bool bPrecedingComplete = true;
			for (int32 Prev = 0; Prev < Index; ++Prev)
			{
				const int32 PrevProgress = Runtime.Progress.IsValidIndex(Prev) ? Runtime.Progress[Prev] : 0;
				if (PrevProgress < Quest->Objectives[Prev].TargetCount)
				{
					bPrecedingComplete = false;
					break;
				}
			}
			if (!bPrecedingComplete)
			{
				break;
			}
			const FRPGQuestObjective& Objective = Quest->Objectives[Index];
			if (Objective.Type != EventType || Objective.TargetId != TargetId)
			{
				continue; 
			}
			if (Runtime.Progress.Num() <= Index)
			{
				Runtime.Progress.SetNum(Quest->Objectives.Num()); 
			}
			if (Runtime.Progress[Index] >= Objective.TargetCount)
			{
				continue; 
			}
			Runtime.Progress[Index] = FMath::Min(Runtime.Progress[Index] + Count, Objective.TargetCount); // 钳制不溢出
			bChanged = true;
			++Updated;
		}

		if (bChanged && AreAllObjectivesComplete(*Quest, Runtime))
		{
			Runtime.Status = ERPGQuestStatus::Completed;
			++CompletedNow;
		}
		if (bChanged)
		{
			BroadcastChange(Runtime.QuestId);
		}
	}

	if (Updated == 0)
	{
		OutFeedback = FText::FromString(TEXT("当前没有进行中的任务需要这个事件"));
	}
	else if (CompletedNow > 0)
	{
		OutFeedback = FText::FromString(TEXT("目标达成，可以领奖了"));
	}
	else
	{
		OutFeedback = FText::FromString(TEXT("任务进度已更新"));
	}
	return Updated > 0;
}

bool URPGQuestComponent::AreAllObjectivesComplete(const URPGQuestDefinition& Quest, const FRPGQuestRuntime& Runtime) const
{
	if (Quest.Objectives.Num() == 0 || Runtime.Progress.Num() < Quest.Objectives.Num())
	{
		return false;
	}
	for (int32 Index = 0; Index < Quest.Objectives.Num(); ++Index)
	{
		if (Runtime.Progress[Index] < Quest.Objectives[Index].TargetCount)
		{
			return false;
		}
	}
	return true;
}

void URPGQuestComponent::UnlockDependentQuests(FName CompletedQuestId)
{
	for (const TObjectPtr<URPGQuestDefinition>& Def : Definitions)
	{
		if (!Def || Def->PrerequisiteQuestId != CompletedQuestId)
		{
			continue;
		}
		for (FRPGQuestRuntime& Runtime : Runtimes)
		{
			if (Runtime.QuestId == Def->QuestId && Runtime.Status == ERPGQuestStatus::Locked)
			{
				Runtime.Status = ERPGQuestStatus::Available;
				BroadcastChange(Runtime.QuestId);
			}
		}
	}
}

namespace
{
	FRPGQuestDisplay MakeQuestDisplay(URPGQuestDefinition& Quest, const FRPGQuestRuntime& Runtime)
	{
		FRPGQuestDisplay Display;
		Display.Definition = &Quest;
		Display.Runtime = Runtime;
		Display.StatusText = URPGSystemLibrary::GetStatusLabel(Runtime.Status);

		const int32 Total = Quest.Objectives.Num();
		int32 CurrentIndex = INDEX_NONE;
		for (int32 Index = 0; Index < Total; ++Index)
		{
			const int32 Current = Runtime.Progress.IsValidIndex(Index) ? Runtime.Progress[Index] : 0;
			if (Current < Quest.Objectives[Index].TargetCount)
			{
				CurrentIndex = Index;
				break;
			}
		}
		if (CurrentIndex != INDEX_NONE)
		{
			const FRPGQuestObjective& Objective = Quest.Objectives[CurrentIndex];
			const int32 Current = Runtime.Progress.IsValidIndex(CurrentIndex) ? Runtime.Progress[CurrentIndex] : 0;
			Display.ProgressText = FText::Format(FTextFormat(FText::FromString(TEXT("{0} {1}/{2}"))),
				Objective.Description, FText::AsNumber(Current), FText::AsNumber(Objective.TargetCount));
		}
		else
		{
			Display.ProgressText = FText::Format(FTextFormat(FText::FromString(TEXT("{0}/{1}"))),
				FText::AsNumber(Total), FText::AsNumber(Total));
		}
		return Display;
	}
}

TArray<FRPGQuestDisplay> URPGQuestComponent::GetVisibleQuests(ERPGQuestCategory Filter) const
{
	TArray<FRPGQuestDisplay> Result;
	for (const FRPGQuestRuntime& Runtime : Runtimes)
	{
		URPGQuestDefinition* Quest = FindQuestDefinition(Runtime.QuestId);
		if (!Quest)
		{
			continue;
		}
		if (Runtime.Status == ERPGQuestStatus::Locked)
		{
			continue;
		}
		if (Filter != ERPGQuestCategory::Main && Filter != ERPGQuestCategory::Side)
		{
			continue; 
		}
		if (Quest->Category != Filter)
		{
			continue;
		}
		Result.Add(MakeQuestDisplay(*Quest, Runtime));
	}
	return Result;
}

TArray<FRPGQuestDisplay> URPGQuestComponent::GetAllVisibleQuests() const
{
	TArray<FRPGQuestDisplay> Result = GetVisibleQuests(ERPGQuestCategory::Main);
	Result.Append(GetVisibleQuests(ERPGQuestCategory::Side));
	return Result;
}

bool URPGQuestComponent::FindQuestDisplay(FName QuestId, FRPGQuestDisplay& OutDisplay) const
{
	for (const FRPGQuestRuntime& Runtime : Runtimes)
	{
		if (Runtime.QuestId != QuestId)
		{
			continue;
		}
		URPGQuestDefinition* Quest = FindQuestDefinition(QuestId);
		if (!Quest)
		{
			return false;
		}
		OutDisplay = MakeQuestDisplay(*Quest, Runtime);
		return true;
	}
	return false;
}

FName URPGQuestComponent::FindClaimableQuestIdFromNpc(FName NpcId) const
{
	for (const FRPGQuestRuntime& Runtime : Runtimes)
	{
		if (Runtime.Status != ERPGQuestStatus::Completed)
		{
			continue;
		}
		const URPGQuestDefinition* Definition = FindQuestDefinition(Runtime.QuestId);
		if (Definition && Definition->GiverNpcId == NpcId)
		{
			return Runtime.QuestId;
		}
	}
	return NAME_None;
}
FText URPGQuestComponent::MakeRemainderText(FName NpcId) const
{
	TArray<FText> Entries;
	for (const FRPGQuestDisplay& Display : GetAllVisibleQuests())
	{
		if (!Display.Definition || Display.Definition->GiverNpcId != NpcId || Display.Runtime.Status != ERPGQuestStatus::InProgress)
		{
			continue;
		}
		const URPGQuestDefinition& Quest = *Display.Definition;
		for (int32 Index = 0; Index < Quest.Objectives.Num(); ++Index)
		{
			const FRPGQuestObjective& Obj = Quest.Objectives[Index];
			const int32 Current = Display.Runtime.Progress.IsValidIndex(Index) ? Display.Runtime.Progress[Index] : 0;
			if (Current < Obj.TargetCount)
			{
				Entries.Add(FText::Format(FText::FromString(TEXT("{0} {1}/{2}")),
					Obj.Description, FText::AsNumber(Current), FText::AsNumber(Obj.TargetCount)));
			}
		}
	}
	if (Entries.Num() == 0)
	{
		return FText::GetEmpty();
	}
	return FText::Join(FText::FromString(TEXT("，")), Entries);
}

void URPGQuestComponent::HandleNpcInteract(FName NpcId, bool bOpensDialog)
{
	const FName ClaimQuestId = FindClaimableQuestIdFromNpc(NpcId);
	if (!ClaimQuestId.IsNone())
	{
		FText ClaimFeedback;
		ClaimReward(ClaimQuestId, ClaimFeedback);
		OnQuestFeedback.Broadcast(ClaimFeedback);
		return;
	}

	FText Feedback;
	if (!bOpensDialog)
	{
		ReportEvent(ERPGObjectiveType::Talk, NpcId, 1, Feedback);
	}
	if (!FindClaimableQuestIdFromNpc(NpcId).IsNone())
	{
		OnQuestFeedback.Broadcast(FText::FromString(TEXT("目标达成，可以领奖了")));
		return;
	}
	for (const FRPGQuestDisplay& Display : GetAllVisibleQuests())
	{
		if (Display.Definition && Display.Definition->GiverNpcId == NpcId && Display.Runtime.Status == ERPGQuestStatus::Available)
		{
			FText AcceptFeedback;
			AcceptQuest(Display.Definition->QuestId, AcceptFeedback);
			OnQuestFeedback.Broadcast(AcceptFeedback);
			return;
		}
	}
	const FText Remain = MakeRemainderText(NpcId);
	if (!Remain.IsEmpty())
	{
		OnQuestFeedback.Broadcast(FText::Format(FText::FromString(TEXT("还需要：{0}")), Remain));
	}
	else if (!Feedback.IsEmpty())
	{
		OnQuestFeedback.Broadcast(Feedback);
	}
}

void URPGQuestComponent::OnDialogEnded(FName NpcId)
{
	FText Feedback;
	const bool bProgressed = ReportEvent(ERPGObjectiveType::Talk, NpcId, 1, Feedback);
	if (!FindClaimableQuestIdFromNpc(NpcId).IsNone())
	{
		OnQuestFeedback.Broadcast(FText::FromString(TEXT("目标达成，可以领奖了")));
		return;
	}
	for (const FRPGQuestDisplay& Display : GetAllVisibleQuests())
	{
		if (Display.Definition && Display.Definition->GiverNpcId == NpcId && Display.Runtime.Status == ERPGQuestStatus::Available)
		{
			FText AcceptFeedback;
			AcceptQuest(Display.Definition->QuestId, AcceptFeedback);
			OnQuestFeedback.Broadcast(AcceptFeedback);
			return;
		}
	}
	if (bProgressed && !Feedback.IsEmpty())
	{
		OnQuestFeedback.Broadcast(Feedback);
	}
}
URPGInventoryComponent* URPGQuestComponent::FindPlayerInventory() const
{
	return URPGSystemLibrary::GetInventory(this);
}

void URPGQuestComponent::BroadcastChange(FName QuestId)
{
	OnQuestChanged.Broadcast(QuestId);
}

