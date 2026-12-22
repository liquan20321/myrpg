
#include "UI/RPGDialogWidgetBase.h"
#include "Dialogs/RPGDialogSubsystem.h"
#include "RPGSystemLibrary.h"
#include "RPGPlayerControllerBase.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void URPGDialogChoiceRowBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (ChoiceButton)
	{
		ChoiceButton->OnClicked.AddUniqueDynamic(this, &URPGDialogChoiceRowBase::HandleClicked);
	}
}

void URPGDialogChoiceRowBase::Configure(int32 InChoiceIndex, const FText& InText)
{
	ChoiceIndex = InChoiceIndex;
	if (ChoiceText)
	{
		ChoiceText->SetText(InText);
	}
}

void URPGDialogChoiceRowBase::HandleClicked()
{
	OnChosen.Broadcast(ChoiceIndex);
}
void URPGDialogWidgetBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (AdvanceButton)
	{
		AdvanceButton->OnClicked.AddUniqueDynamic(this, &URPGDialogWidgetBase::HandleAdvanceClicked);
	}
	SetVisibility(ESlateVisibility::Collapsed); 
}

void URPGDialogWidgetBase::Init()
{
	Dialog = URPGSystemLibrary::GetDialogSubsystem(this);
	if (Dialog)
	{
		Dialog->OnDialogStarted.AddUniqueDynamic(this, &URPGDialogWidgetBase::HandleDialogStarted);
		Dialog->OnNodeChanged.AddUniqueDynamic(this, &URPGDialogWidgetBase::HandleNodeChanged);
		Dialog->OnTypingChanged.AddUniqueDynamic(this, &URPGDialogWidgetBase::HandleTypingChanged);
		Dialog->OnTypingFinished.AddUniqueDynamic(this, &URPGDialogWidgetBase::HandleTypingFinished);
		Dialog->OnDialogEnded.AddUniqueDynamic(this, &URPGDialogWidgetBase::HandleDialogEnded);
	}
}

void URPGDialogWidgetBase::RenderNodeStart(const FRPGDialogNode& Node)
{
	if (SpeakerNameText)
	{
		SpeakerNameText->SetText(Node.Speaker);
	}
	if (DialogText)
	{
		DialogText->SetText(FText::GetEmpty());
	}
	if (ChoicePanel)
	{
		ChoicePanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ContinueArrow)
	{
		ContinueArrow->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void URPGDialogWidgetBase::RenderChoices(const FRPGDialogNode& Node)
{
	if (ChoicePanel)
	{
		ChoicePanel->ClearChildren();
		for (int32 Index = 0; Index < Node.Choices.Num(); ++Index)
		{
			URPGDialogChoiceRowBase* Row = CreateWidget<URPGDialogChoiceRowBase>(this,
				ChoiceRowClass ? ChoiceRowClass : TSubclassOf<URPGDialogChoiceRowBase>(URPGDialogChoiceRowBase::StaticClass()));
			if (!Row)
			{
				continue;
			}
			Row->Configure(Index, Node.Choices[Index].Text);
			Row->OnChosen.AddUniqueDynamic(this, &URPGDialogWidgetBase::HandleChoiceChosen);
			ChoicePanel->AddChildToVerticalBox(Row);
		}
		ChoicePanel->SetVisibility(Node.Choices.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (ContinueArrow)
	{
		ContinueArrow->SetVisibility(Node.Choices.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void URPGDialogWidgetBase::HandleChoiceChosen(int32 ChoiceIndex)
{
	if (Dialog)
	{
		Dialog->SelectChoice(ChoiceIndex);
	}
}

void URPGDialogWidgetBase::HandleDialogStarted()
{
	SetVisibility(ESlateVisibility::Visible);
	if (ARPGPlayerControllerBase* PC = Cast<ARPGPlayerControllerBase>(GetOwningPlayer()))
	{
		PC->NotifyUIStateChanged();
	}
}

void URPGDialogWidgetBase::HandleNodeChanged(int32 NodeId)
{
	FRPGDialogNode Node;
	if (Dialog && Dialog->GetCurrentNode(Node))
	{
		RenderNodeStart(Node);
	}
}

void URPGDialogWidgetBase::HandleTypingChanged(FText VisibleText, int32 VisibleCount)
{
	if (DialogText)
	{
		DialogText->SetText(VisibleText);
	}
	if (TypingSound && GetWorld() && TypingSoundEveryNChars > 0
		&& VisibleCount % TypingSoundEveryNChars == 0)
	{
		UGameplayStatics::PlaySound2D(this, TypingSound, TypingSoundVolume);
	}
}

void URPGDialogWidgetBase::HandleTypingFinished()
{
	FRPGDialogNode Node;
	if (Dialog && Dialog->GetCurrentNode(Node))
	{
		RenderChoices(Node);
	}
}

void URPGDialogWidgetBase::HandleDialogEnded(FName NpcId)
{
	SetVisibility(ESlateVisibility::Collapsed);
	if (ARPGPlayerControllerBase* PC = Cast<ARPGPlayerControllerBase>(GetOwningPlayer()))
	{
		PC->NotifyUIStateChanged();
	}
}

void URPGDialogWidgetBase::HandleAdvanceClicked()
{
	if (ClickSound && GetWorld())
	{
		UGameplayStatics::PlaySound2D(this, ClickSound, ClickSoundVolume);
	}
	if (Dialog)
	{
		Dialog->Advance();
	}
}
