#include "UI/QuestCardBase.h"
#include "UI/StatRowBase.h"
#include "Data/RPGDataAssets.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

void UQuestCardBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (AcceptButton)
	{
		AcceptButton->OnClicked.AddUniqueDynamic(this, &UQuestCardBase::HandleAcceptClicked);
	}
	if (ClaimButton)
	{
		ClaimButton->OnClicked.AddUniqueDynamic(this, &UQuestCardBase::HandleClaimClicked);
	}
}

void UQuestCardBase::Configure(const FRPGQuestDisplay& InDisplay)
{
	const URPGQuestDefinition* Def = InDisplay.Definition;
	QuestId = Def ? Def->QuestId : FName();

	if (QuestNameText)
	{
		QuestNameText->SetText(Def ? Def->QuestName : FText::GetEmpty());
	}
	if (StatusChipText)
	{
		StatusChipText->SetText(InDisplay.StatusText);
	}
	if (ObjectivesBox)
	{
		ObjectivesBox->ClearChildren();
	}
	if (Def)
	{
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
	}
	if (RewardsBox)
	{
		RewardsBox->ClearChildren();
	}
	if (Def)
	{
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

	const bool bShowAccept = InDisplay.Runtime.Status == ERPGQuestStatus::Available;
	const bool bShowClaim = InDisplay.Runtime.Status == ERPGQuestStatus::Completed;
	if (AcceptButton)
	{
		AcceptButton->SetVisibility(bShowAccept ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (ClaimButton)
	{
		ClaimButton->SetVisibility(bShowClaim ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UQuestCardBase::SetSelected(bool bInSelected)
{
	if (bSelected == bInSelected)
	{
		return;
	}
	bSelected = bInSelected;
	OnSelectedChanged(bSelected);
}

UStatRowBase* UQuestCardBase::AddRow(UVerticalBox* Box, const FText& Label, const FText& Value)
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

FReply UQuestCardBase::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OnCardClicked.Broadcast(QuestId);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UQuestCardBase::HandleAcceptClicked()
{
	OnAcceptClicked.Broadcast(QuestId);
}

void UQuestCardBase::HandleClaimClicked()
{
	OnClaimClicked.Broadcast(QuestId);
}
