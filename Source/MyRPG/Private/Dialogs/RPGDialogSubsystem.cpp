
#include "Dialogs/RPGDialogSubsystem.h"
#include "Data/RPGDataAssets.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"


void URPGDialogSubsystem::Deinitialize()
{
	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		World->GetTimerManager().ClearTimer(TypingTimer);
	}
	Super::Deinitialize();
}
void URPGDialogSubsystem::StartDialog(URPGDialogGraph* Graph, FName NpcId)
{
	ActiveGraph = Graph;
	ActiveNpcId = NpcId;

	if (Graph)
	{
		Nodes = Graph->Nodes;
	}
	else
	{
		Nodes.Reset();
	}
	if (Nodes.Num() == 0)
	{
		if (Graph)
		{
			UE_LOG(LogMyRPG, Warning, TEXT("[RPG校验] 对话图 %s 没有任何节点，对话无法开始。"), *Graph->GetName());
		}
		else
		{
			UE_LOG(LogMyRPG, Warning, TEXT("[RPG校验] NPC %s 没有对话图，对话无法开始。"), *NpcId.ToString());
		}
		return;
	}

	OnDialogStarted.Broadcast();
	ShowNode(0);
}

void URPGDialogSubsystem::ShowNode(int32 NodeId)
{
	if (!Nodes.IsValidIndex(NodeId))
	{
		if (NodeId != INDEX_NONE)
		{
			UE_LOG(LogMyRPG, Warning, TEXT("[RPG校验] 对话节点 %d 越界（共 %d 个节点），对话已结束。"), NodeId, Nodes.Num());
		}
		EndDialog();
		return;
	}
	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		World->GetTimerManager().ClearTimer(TypingTimer);
	}
	CurrentNodeId = NodeId;
	FullLine = Nodes[NodeId].Content.ToString();
	VisibleCharacterCount = 0;
	bIsTyping = true;
	OnNodeChanged.Broadcast(NodeId);
	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		World->GetTimerManager().SetTimer(TypingTimer, this, &URPGDialogSubsystem::TypeNextCharacter, TypingInterval, /*bLoop*/ true);
	}
}

void URPGDialogSubsystem::TypeNextCharacter()
{
	if (!bIsTyping)
	{
		return;
	}
	++VisibleCharacterCount;
	OnTypingChanged.Broadcast(FText::FromString(FullLine.Left(VisibleCharacterCount)), VisibleCharacterCount);

	if (VisibleCharacterCount >= FullLine.Len())
	{
		FinishTyping();
	}
}

void URPGDialogSubsystem::Advance()
{
	if (CurrentNodeId == INDEX_NONE)
	{
		StartDialog(ActiveGraph, ActiveNpcId);
		return;
	}
	if (bIsTyping)
	{
		FinishTyping();
		return;
	}
	const FRPGDialogNode& Node = Nodes[CurrentNodeId];
	if (!Node.Choices.IsEmpty())
	{
		return;
	}
	ShowNode(Node.NextNodeId);
}

void URPGDialogSubsystem::SelectChoice(int32 ChoiceIndex)
{
	if (!Nodes.IsValidIndex(CurrentNodeId) || bIsTyping)
	{
		return;
	}
	const FRPGDialogNode& Node = Nodes[CurrentNodeId];
	if (!Node.Choices.IsValidIndex(ChoiceIndex))
	{
		return;
	}
	const ERPGDialogChoiceAction Action = Node.Choices[ChoiceIndex].Action;
	const int32 TargetNodeId = Node.Choices[ChoiceIndex].TargetNodeId;
	OnChoiceSelected.Broadcast(Action);
	if (Action == ERPGDialogChoiceAction::OpenShop)
	{
		EndDialog();
		return;
	}
	ShowNode(TargetNodeId);
}

void URPGDialogSubsystem::FinishTyping()
{
	if (!Nodes.IsValidIndex(CurrentNodeId) || !bIsTyping)
	{
		return;
	}

	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		World->GetTimerManager().ClearTimer(TypingTimer);
	}
	bIsTyping = false;
	VisibleCharacterCount = FullLine.Len();
	OnTypingChanged.Broadcast(FText::FromString(FullLine), VisibleCharacterCount);
	OnTypingFinished.Broadcast();
}

void URPGDialogSubsystem::EndDialog()
{
	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		World->GetTimerManager().ClearTimer(TypingTimer);
	}
	bIsTyping = false;
	CurrentNodeId = INDEX_NONE;

	const FName EndedNpcId = ActiveNpcId;
	ActiveNpcId = NAME_None;
	Nodes.Reset();
	ActiveGraph = nullptr;
	OnDialogEnded.Broadcast(EndedNpcId);
}

bool URPGDialogSubsystem::GetCurrentNode(FRPGDialogNode& OutNode) const
{
	if (Nodes.IsValidIndex(CurrentNodeId))
	{
		OutNode = Nodes[CurrentNodeId];
		return true;
	}
	OutNode = FRPGDialogNode();
	return false;
}

