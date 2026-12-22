#include "UI/QuestDetailBase.h"
#include "UI/StatRowBase.h"
#include "Data/RPGDataAssets.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

void UQuestDetailBase::SetQuest(const FRPGQuestDisplay& InDisplay)
{
	const URPGQuestDefinition* Def = InDisplay.Definition;
	if (!Def)
	{
		Clear();
		return;
	}

	if (DetailTitle)
	{
		DetailTitle->SetText(Def->QuestName);
	}
	if (DetailStatus)
	{
		DetailStatus->SetText(InDisplay.StatusText);
	}
	if (DetailDescription)
	{
		DetailDescription->SetText(Def->Description);
	}
	if (ObjectivesBox)
	{
		ObjectivesBox->ClearChildren();
	}
	for (int32 Index = 0; Index < Def->Objectives.Num(); ++Index)
	{
		const FRPGQuestObjective& Obj = Def->Objectives[Index];
		const int32 Current = InDisplay.Runtime.Progress.IsValidIndex(Index) ? InDisplay.Runtime.Progress[Index] : 0;
		const bool bComplete = Current >= Obj.TargetCount;
		const FText Label = bComplete
			? FText::Format(FText::FromString(TEXT("✓ {0}")), Obj.Description)
			: Obj.Description;
		const FText Value = FText::Format(FText::FromString(TEXT("{0}/{1}")),
			FText::AsNumber(Current), FText::AsNumber(Obj.TargetCount));
		if (UStatRowBase* Row = AddRow(ObjectivesBox, Label, Value))
		{
			if (bComplete)
			{
				Row->SetCompleted(true);
			}
		}
	}
	if (RewardsBox)
	{
		RewardsBox->ClearChildren();
	}
	AddRow(RewardsBox, FText::FromString(TEXT("金币")),
		FText::Format(FText::FromString(TEXT("+{0}")), FText::AsNumber(Def->Rewards.Gold)));
	AddRow(RewardsBox, FText::FromString(TEXT("经验")),
		FText::Format(FText::FromString(TEXT("+{0}")), FText::AsNumber(Def->Rewards.Exp)));
	for (const FRPGQuestRewardItem& RewardItem : Def->Rewards.Items)
	{
		AddRow(RewardsBox, RewardItem.ItemName,
			FText::Format(FText::FromString(TEXT("x{0}")), FText::AsNumber(RewardItem.Quantity)));
	}
}

void UQuestDetailBase::Clear()
{
	if (DetailTitle) { DetailTitle->SetText(FText::GetEmpty()); }
	if (DetailStatus) { DetailStatus->SetText(FText::GetEmpty()); }
	if (DetailDescription) { DetailDescription->SetText(FText::GetEmpty()); }
	if (ObjectivesBox)
	{
		ObjectivesBox->ClearChildren();
	}
	if (RewardsBox)
	{
		RewardsBox->ClearChildren();
	}
}

UStatRowBase* UQuestDetailBase::AddRow(UVerticalBox* Box, const FText& Label, const FText& Value)
{
	if (!Box)
	{
		return nullptr;
	}
	UStatRowBase* Row = CreateWidget<UStatRowBase>(this,
		StatRowClass ? StatRowClass : TSubclassOf<UStatRowBase>(UStatRowBase::StaticClass()));
	if (!Row)
	{
		return nullptr;
	}
	Row->SetRow(Label, Value);
	Box->AddChildToVerticalBox(Row);
	return Row;
}
