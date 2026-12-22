#include "UI/QuestPanelBase.h"
#include "UI/QuestCardBase.h"
#include "UI/QuestDetailBase.h"
#include "UI/RailEntryBase.h"
#include "Quests/RPGQuestComponent.h"
#include "Data/RPGDataAssets.h"
#include "Components/VerticalBox.h"
#include "UObject/Class.h"

void UQuestPanelBase::Init(URPGQuestComponent* InQuest, URPGInventoryComponent* InInventory)
{
	InitFrame(InInventory);
	Quest = InQuest;
	SetTitle(FText::FromString(TEXT("任务")));
	if (Quest)
	{
		Quest->OnQuestChanged.AddUniqueDynamic(this, &UQuestPanelBase::HandleQuestChanged);
		Quest->OnQuestFeedback.AddUniqueDynamic(this, &UQuestPanelBase::HandleQuestFeedback);
	}
	BuildRail();
}

void UQuestPanelBase::BuildRail()
{
	if (!RailBox || RailBox->GetChildrenCount() > 0)
	{
		return;
	}
	const UEnum* CategoryEnum = StaticEnum<ERPGQuestCategory>();
	URailEntryBase* AllEntry = CreateWidget<URailEntryBase>(this,
		RailEntryClass ? RailEntryClass : TSubclassOf<URailEntryBase>(URailEntryBase::StaticClass()));
	if (AllEntry)
	{
		AllEntry->SetEntry(FName(TEXT("All")), FText::FromString(TEXT("全部")));
		AllEntry->OnEntryClicked.AddUniqueDynamic(this, &UQuestPanelBase::HandleRailClicked);
		RailBox->AddChildToVerticalBox(AllEntry);
	}
	const ERPGQuestCategory Categories[] = { ERPGQuestCategory::Main, ERPGQuestCategory::Side };
	for (const ERPGQuestCategory Category : Categories)
	{
		URailEntryBase* Entry = CreateWidget<URailEntryBase>(this,
			RailEntryClass ? RailEntryClass : TSubclassOf<URailEntryBase>(URailEntryBase::StaticClass()));
		if (!Entry)
		{
			continue;
		}
		const FName EntryId(Category == ERPGQuestCategory::Main ? TEXT("Main") : TEXT("Side"));
		Entry->SetEntry(EntryId, CategoryEnum->GetDisplayNameTextByValue(static_cast<int64>(Category)));
		Entry->OnEntryClicked.AddUniqueDynamic(this, &UQuestPanelBase::HandleRailClicked);
		RailBox->AddChildToVerticalBox(Entry);
	}
	MarkRailSelection();
}

void UQuestPanelBase::MarkRailSelection()
{
	if (!RailBox)
	{
		return;
	}
	const FName SelectedId = QuestFilter == EQuestRail::Main ? FName(TEXT("Main"))
		: QuestFilter == EQuestRail::Side ? FName(TEXT("Side")) : FName(TEXT("All"));
	for (UWidget* Child : RailBox->GetAllChildren())
	{
		if (URailEntryBase* Entry = Cast<URailEntryBase>(Child))
		{
			Entry->SetSelected(Entry->GetEntryId() == SelectedId);
		}
	}
}

UQuestPanelBase::EQuestRail UQuestPanelBase::EntryIdToRail(FName EntryId) const
{
	if (EntryId == FName(TEXT("Main")))
	{
		return EQuestRail::Main;
	}
	if (EntryId == FName(TEXT("Side")))
	{
		return EQuestRail::Side;
	}
	return EQuestRail::All;
}

TArray<FRPGQuestDisplay> UQuestPanelBase::GetFilteredQuests() const
{
	if (!Quest)
	{
		return TArray<FRPGQuestDisplay>();
	}
	switch (QuestFilter)
	{
	case EQuestRail::Main:
		return Quest->GetVisibleQuests(ERPGQuestCategory::Main);
	case EQuestRail::Side:
		return Quest->GetVisibleQuests(ERPGQuestCategory::Side);
	default:
		return Quest->GetAllVisibleQuests();
	}
}

void UQuestPanelBase::RefreshForPanel()
{
	RefreshGold();
	MarkRailSelection();
	RebuildList();
	PruneSelection();
	RefreshDetail();
}

void UQuestPanelBase::RebuildList()
{
	if (!QuestList || !Quest)
	{
		return;
	}
	QuestList->ClearChildren();
	for (const FRPGQuestDisplay& Display : GetFilteredQuests())
	{
		UQuestCardBase* Card = CreateWidget<UQuestCardBase>(this,
			CardClass ? CardClass : TSubclassOf<UQuestCardBase>(UQuestCardBase::StaticClass()));
		if (!Card)
		{
			continue;
		}
		Card->Configure(Display);
		Card->SetSelected(!SelectedQuestId.IsNone() && Card->GetQuestId() == SelectedQuestId);
		Card->OnCardClicked.AddUniqueDynamic(this, &UQuestPanelBase::HandleCardClicked);
		Card->OnAcceptClicked.AddUniqueDynamic(this, &UQuestPanelBase::HandleAcceptClicked);
		Card->OnClaimClicked.AddUniqueDynamic(this, &UQuestPanelBase::HandleClaimClicked);
		QuestList->AddChildToVerticalBox(Card);
	}
}

void UQuestPanelBase::PruneSelection()
{
	if (SelectedQuestId.IsNone())
	{
		return;
	}
	FRPGQuestDisplay Display;
	if (!Quest || !Quest->FindQuestDisplay(SelectedQuestId, Display))
	{
		SelectedQuestId = FName();
		return;
	}
	const bool bInFilter = GetFilteredQuests().ContainsByPredicate(
		[this](const FRPGQuestDisplay& Entry) { return Entry.Definition && Entry.Definition->QuestId == SelectedQuestId; });
	if (!bInFilter)
	{
		SelectedQuestId = FName();
	}
}

void UQuestPanelBase::RefreshDetail()
{
	if (!DetailPanel)
	{
		return;
	}
	FRPGQuestDisplay Display;
	if (!SelectedQuestId.IsNone() && Quest && Quest->FindQuestDisplay(SelectedQuestId, Display))
	{
		DetailPanel->SetQuest(Display);
	}
	else
	{
		DetailPanel->Clear();
	}
}

void UQuestPanelBase::HandleQuestChanged(FName QuestId)
{
	RequestRefresh();
}

void UQuestPanelBase::HandleQuestFeedback(const FText& Feedback)
{
	ShowToast(Feedback);
}

void UQuestPanelBase::HandleRailClicked(FName EntryId)
{
	QuestFilter = EntryIdToRail(EntryId);
	RequestRefresh();
}

void UQuestPanelBase::HandleCardClicked(FName QuestId)
{
	SelectedQuestId = QuestId;
	if (QuestList)
	{
		for (UWidget* Child : QuestList->GetAllChildren())
		{
			if (UQuestCardBase* Card = Cast<UQuestCardBase>(Child))
			{
				Card->SetSelected(!SelectedQuestId.IsNone() && Card->GetQuestId() == SelectedQuestId);
			}
		}
	}
	RefreshDetail();
}

void UQuestPanelBase::HandleAcceptClicked(FName QuestId)
{
	if (!Quest)
	{
		return;
	}
	FText Feedback;
	Quest->AcceptQuest(QuestId, Feedback);
	ShowToast(Feedback);
}

void UQuestPanelBase::HandleClaimClicked(FName QuestId)
{
	if (!Quest)
	{
		return;
	}
	FText Feedback;
	Quest->ClaimReward(QuestId, Feedback);
	ShowToast(Feedback);
}
