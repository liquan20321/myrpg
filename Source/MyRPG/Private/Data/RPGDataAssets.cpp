#include "Data/RPGDataAssets.h"
#include "Items/RPGItem.h"

URPGItem* URPGGameDataAsset::FindItem(FName ItemId) const
{
	if (ItemId.IsNone())
	{
		return nullptr;
	}

	for (URPGItem* Item : Items)
	{
		if (Item && Item->ItemId == ItemId)
		{
			return Item;
		}
	}

	UE_LOG(LogMyRPG, Warning, TEXT("[RPG] FindItem: ItemId=%s 未在 DA_RPGGameData.Items 注册表中找到。"), *ItemId.ToString());
	return nullptr;
}//通过id找资产。

#if WITH_EDITOR
#include "Misc/DataValidation.h"

namespace
{
	int32 ValidateQuestDefinitionRules(const URPGQuestDefinition& Quest, FDataValidationContext& Context)
	{
		int32 Errors = 0;
		const FString QuestLabel = Quest.QuestId.IsNone() ? TEXT("<空 QuestId>") : Quest.QuestId.ToString();

		if (Quest.QuestId.IsNone())
		{
			Context.AddError(FText::FromString(TEXT("QuestId 为空：运行时无法被任务查找 / 存档引用。")));
			++Errors;
		}
		if (Quest.QuestName.IsEmpty())
		{
			Context.AddWarning(FText::FromString(FString::Printf(TEXT("任务 %s 的 QuestName 为空，UI 会显示空白。"), *QuestLabel)));
		}
		if (Quest.Objectives.Num() == 0)
		{
			Context.AddError(FText::FromString(FString::Printf(TEXT("任务 %s 没有任何目标，永远无法完成。"), *QuestLabel)));
			++Errors;
		}
		for (int32 Index = 0; Index < Quest.Objectives.Num(); ++Index)
		{
			const FRPGQuestObjective& Objective = Quest.Objectives[Index];
			if (Objective.TargetId.IsNone())
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("任务 %s 的目标 #%d 的 TargetId 为空，事件永远匹配不上。"), *QuestLabel, Index)));
				++Errors;
			}
			if (Objective.TargetCount <= 0)
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("任务 %s 的目标 #%d 的 TargetCount <= 0，任务无法推进。"), *QuestLabel, Index)));
				++Errors;
			}
		}
		for (int32 Index = 0; Index < Quest.Rewards.Items.Num(); ++Index)
		{
			const FRPGQuestRewardItem& Reward = Quest.Rewards.Items[Index];
			if (Reward.ItemId.IsNone())
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("任务 %s 的奖励 #%d 的 ItemId 为空，领奖时会被跳过。"), *QuestLabel, Index)));
				++Errors;
			}
			if (Reward.Quantity <= 0)
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("任务 %s 的奖励 #%d 的 Quantity <= 0，领奖时会被跳过。"), *QuestLabel, Index)));
				++Errors;
			}
		}
		if (!Quest.PrerequisiteQuestId.IsNone() && Quest.PrerequisiteQuestId == Quest.QuestId)
		{
			Context.AddError(FText::FromString(FString::Printf(TEXT("任务 %s 的前置指向自己，永远不会解锁。"), *QuestLabel)));
			++Errors;
		}
		return Errors;
	}

	int32 ValidateDialogGraphRules(const URPGDialogGraph& Graph, FDataValidationContext& Context)
	{
		int32 Errors = 0;
		const FString GraphLabel = Graph.GetName();

		if (Graph.Nodes.Num() == 0)
		{
			Context.AddError(FText::FromString(FString::Printf(TEXT("对话图 %s 没有任何节点，StartDialog 会静默失败。"), *GraphLabel)));
			return 1;
		}
		for (int32 NodeIndex = 0; NodeIndex < Graph.Nodes.Num(); ++NodeIndex)
		{
			const FRPGDialogNode& Node = Graph.Nodes[NodeIndex];
			if (Node.NextNodeId != INDEX_NONE && !Graph.Nodes.IsValidIndex(Node.NextNodeId))
			{
				Context.AddError(FText::FromString(FString::Printf(
					TEXT("对话图 %s 的节点 #%d 的 NextNodeId=%d 越界（共 %d 个节点）。"),
					*GraphLabel, NodeIndex, Node.NextNodeId, Graph.Nodes.Num())));
				++Errors;
			}
			for (int32 ChoiceIndex = 0; ChoiceIndex < Node.Choices.Num(); ++ChoiceIndex)
			{
				const FRPGDialogChoice& Choice = Node.Choices[ChoiceIndex];
				if (Choice.Text.IsEmpty())
				{
					Context.AddWarning(FText::FromString(FString::Printf(
						TEXT("对话图 %s 的节点 #%d 的选项 #%d 没有文本。"),
						*GraphLabel, NodeIndex, ChoiceIndex)));
				}
				if (Choice.Action != ERPGDialogChoiceAction::OpenShop
					&& Choice.TargetNodeId != INDEX_NONE
					&& !Graph.Nodes.IsValidIndex(Choice.TargetNodeId))
				{
					Context.AddError(FText::FromString(FString::Printf(
						TEXT("对话图 %s 的节点 #%d 的选项 #%d 指向非法节点 %d。"),
						*GraphLabel, NodeIndex, ChoiceIndex, Choice.TargetNodeId)));
					++Errors;
				}
			}
		}
		return Errors;
	}

	void VisitPrerequisiteChain(
		FName QuestId,
		const TMap<FName, FName>& PrerequisiteById,
		const TSet<FName>& QuestIds,
		TMap<FName, uint8>& Colors,
		TArray<FName>& Stack,
		TSet<FName>& ReportedCycles,
		FDataValidationContext& Context,
		int32& InOutErrors)
	{
		const uint8 Color = Colors.FindRef(QuestId);
		if (Color == 2)
		{
			return;
		}
		if (Color == 1)
		{
			if (!ReportedCycles.Contains(QuestId))
			{
				ReportedCycles.Add(QuestId);
				int32 StartIndex = 0;
				while (StartIndex < Stack.Num() && Stack[StartIndex] != QuestId)
				{
					++StartIndex;
				}
				FString Path;
				for (int32 Index = StartIndex; Index < Stack.Num(); ++Index)
				{
					Path += Stack[Index].ToString();
					Path += TEXT(" -> ");
				}
				Path += QuestId.ToString();
				Context.AddError(FText::FromString(FString::Printf(TEXT("任务前置链成环：%s"), *Path)));
				++InOutErrors;
			}
			return;
		}

		Colors.Add(QuestId, 1);
		Stack.Add(QuestId);
		if (const FName* Prerequisite = PrerequisiteById.Find(QuestId))
		{
			if (QuestIds.Contains(*Prerequisite))
			{
				VisitPrerequisiteChain(*Prerequisite, PrerequisiteById, QuestIds, Colors, Stack, ReportedCycles, Context, InOutErrors);
			}
		}
		Stack.Pop();
		Colors.Add(QuestId, 2);
	}

	int32 ValidateGameDataRules(const URPGGameDataAsset& GameData, FDataValidationContext& Context)
	{
		int32 Errors = 0;

		TSet<FName> ItemIds;
		for (const TObjectPtr<URPGItem>& Item : GameData.Items)
		{
			if (!Item)
			{
				Context.AddError(FText::FromString(TEXT("Items 中存在空条目。")));
				++Errors;
				continue;
			}
			if (Item->ItemId.IsNone())
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("物品 %s 的 ItemId 为空，无法被 FindItem 找到。"), *Item->GetName())));
				++Errors;
				continue;
			}
			bool bDuplicate = false;
			ItemIds.Add(Item->ItemId, &bDuplicate);
			if (bDuplicate)
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("ItemId 重复：%s。"), *Item->ItemId.ToString())));
				++Errors;
			}
		}

		TSet<FName> QuestIds;
		for (const TObjectPtr<URPGQuestDefinition>& Quest : GameData.Quests)
		{
			if (!Quest)
			{
				Context.AddError(FText::FromString(TEXT("Quests 中存在空条目。")));
				++Errors;
				continue;
			}
			if (Quest->QuestId.IsNone())
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("任务 %s 的 QuestId 为空。"), *Quest->GetName())));
				++Errors;
				continue;
			}
			bool bDuplicate = false;
			QuestIds.Add(Quest->QuestId, &bDuplicate);
			if (bDuplicate)
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("QuestId 重复：%s。"), *Quest->QuestId.ToString())));
				++Errors;
			}
		}

		TMap<FName, FName> PrerequisiteById;
		for (const TObjectPtr<URPGQuestDefinition>& Quest : GameData.Quests)
		{
			if (!Quest || Quest->QuestId.IsNone())
			{
				continue;
			}
			if (!Quest->PrerequisiteQuestId.IsNone())
			{
				if (!PrerequisiteById.Contains(Quest->QuestId))
				{
					PrerequisiteById.Add(Quest->QuestId, Quest->PrerequisiteQuestId);
				}
				if (!QuestIds.Contains(Quest->PrerequisiteQuestId))
				{
					Context.AddError(FText::FromString(FString::Printf(
						TEXT("任务 %s 的前置 %s 不在 Quests 注册表中，永远不会解锁。"),
						*Quest->QuestId.ToString(), *Quest->PrerequisiteQuestId.ToString())));
					++Errors;
				}
			}
			for (const FRPGQuestObjective& Objective : Quest->Objectives)
			{
				if (Objective.Type == ERPGObjectiveType::Collect
					&& !Objective.TargetId.IsNone()
					&& !ItemIds.Contains(Objective.TargetId))
				{
					Context.AddError(FText::FromString(FString::Printf(
						TEXT("任务 %s 的 Collect 目标 %s 不在 Items 注册表中，拾取永远不会上报进度。"),
						*Quest->QuestId.ToString(), *Objective.TargetId.ToString())));
					++Errors;
				}
			}
			for (const FRPGQuestRewardItem& Reward : Quest->Rewards.Items)
			{
				if (!Reward.ItemId.IsNone() && !ItemIds.Contains(Reward.ItemId))
				{
					Context.AddError(FText::FromString(FString::Printf(
						TEXT("任务 %s 的奖励物品 %s 不在 Items 注册表中，领奖时会被静默跳过。"),
						*Quest->QuestId.ToString(), *Reward.ItemId.ToString())));
					++Errors;
				}
			}
		}

		if (PrerequisiteById.Num() > 0)
		{
			TMap<FName, uint8> Colors;
			TArray<FName> Stack;
			TSet<FName> ReportedCycles;
			for (const TPair<FName, FName>& Pair : PrerequisiteById)
			{
				VisitPrerequisiteChain(Pair.Key, PrerequisiteById, QuestIds, Colors, Stack, ReportedCycles, Context, Errors);
			}
		}

		if (GameData.Quests.Num() == 0)
		{
			Context.AddWarning(FText::FromString(TEXT("Quests 为空：游戏里没有任何任务。")));
		}
		if (GameData.Items.Num() == 0)
		{
			Context.AddWarning(FText::FromString(TEXT("Items 为空：所有拾取与任务奖励引用都不可用。")));
		}
		return Errors;
	}
}

EDataValidationResult URPGQuestDefinition::IsDataValid(FDataValidationContext& Context) const
{
	return ValidateQuestDefinitionRules(*this, Context) > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}

EDataValidationResult URPGDialogGraph::IsDataValid(FDataValidationContext& Context) const
{
	return ValidateDialogGraphRules(*this, Context) > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}

EDataValidationResult URPGGameDataAsset::IsDataValid(FDataValidationContext& Context) const
{
	bool bInvalid = ValidateGameDataRules(*this, Context) > 0;
	for (const TObjectPtr<URPGQuestDefinition>& Quest : Quests)
	{
		if (Quest && ValidateQuestDefinitionRules(*Quest, Context) > 0)
		{
			bInvalid = true;
		}
	}
	return bInvalid ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}

#endif 
