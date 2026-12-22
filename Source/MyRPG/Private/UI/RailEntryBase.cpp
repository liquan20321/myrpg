#include "UI/RailEntryBase.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void URailEntryBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (EntryButton)
	{
		EntryButton->OnClicked.AddUniqueDynamic(this, &URailEntryBase::HandleButtonClicked);
	}
	SetSelected(bSelected);
}

void URailEntryBase::SetEntry(FName InEntryId, FText InLabel)
{
	EntryId = InEntryId;
	if (EntryLabel)
	{
		EntryLabel->SetText(InLabel);
	}
}

void URailEntryBase::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	if (EntryMark)
	{
		EntryMark->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void URailEntryBase::HandleButtonClicked()
{
	OnEntryClicked.Broadcast(EntryId);
}
