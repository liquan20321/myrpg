#include "UI/StatRowBase.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UStatRowBase::SetRow(FText Label, FText Value)
{
	if (RowLabel)
	{
		RowLabel->SetText(Label);
	}
	if (RowValue)
	{
		RowValue->SetText(Value);
	}
}

void UStatRowBase::SetCompleted(bool bInCompleted)
{
	if (bCompleted == bInCompleted)
	{
		return;
	}
	bCompleted = bInCompleted;
	OnCompletedChanged(bCompleted);
}
