#include "UI/PanelFrameBase.h"
#include "Inventory/RPGInventoryComponent.h"
#include "CommonButtonBase.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Input/UIActionBindingHandle.h"
#include "CommonInputTypeEnum.h"

UPanelFrameBase::UPanelFrameBase()
{
	bIsBackHandler = true;
	bSetVisibilityOnActivated = true;
	ActivatedVisibility = ESlateVisibility::SelfHitTestInvisible;
}

TOptional<FUIInputConfig> UPanelFrameBase::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void UPanelFrameBase::InitFrame(URPGInventoryComponent* InInventory)
{
	Inventory = InInventory;
}

void UPanelFrameBase::SetTitle(FText Title)
{
	if (TitleText)
	{
		TitleText->SetText(Title);
	}
}

void UPanelFrameBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (CloseButton)
	{
		CloseButton->OnClicked().AddUObject(this, &UPanelFrameBase::HandleCloseClicked);
	}
}

void UPanelFrameBase::NativeOnActivated()
{
	Super::NativeOnActivated();
	NotifyShown();
}

void UPanelFrameBase::ShowToast(FText Message)
{
	if (!ToastText)
	{
		UE_LOG(LogMyRPG, Log, TEXT("[RPG] Toast（无 ToastText 控件）：%s"), *Message.ToString());
		return;
	}
	ToastText->SetText(Message);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ToastTimer);
		World->GetTimerManager().SetTimer(ToastTimer, this, &UPanelFrameBase::HideToast, ToastSeconds, false);
	}
}

void UPanelFrameBase::HideToast()
{
	if (ToastText)
	{
		ToastText->SetText(FText::GetEmpty());
	}
}

void UPanelFrameBase::RefreshGold()
{
	if (GoldText && Inventory)
	{
		GoldText->SetText(FText::AsNumber(Inventory->GetGold()));
	}
}

void UPanelFrameBase::RequestRefresh()
{
	if (RefreshGate.Request(IsActivated()) != EPanelRefreshDecision::Schedule)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		RefreshGate.OnShown();
		RefreshForPanel();
		return;
	}

	RefreshTimer = World->GetTimerManager().SetTimerForNextTick(this, &UPanelFrameBase::HandleScheduledRefresh);
	if (!RefreshTimer.IsValid())
	{
		RefreshGate.ResetSchedule();
		RefreshGate.OnShown();
		RefreshForPanel();
	}
}

void UPanelFrameBase::HandleScheduledRefresh()
{
	RefreshTimer.Invalidate();
	if (RefreshGate.OnTimer(IsActivated()) == EPanelRefreshDecision::RefreshNow)
	{
		RefreshForPanel();
	}
}

void UPanelFrameBase::NotifyShown()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	RefreshTimer.Invalidate();
	RefreshGate.OnShown();
	RefreshForPanel();
}

void UPanelFrameBase::ClosePanel()
{
	DeactivateWidget();
}

void UPanelFrameBase::HandleCloseClicked()
{
	ClosePanel();
}

void UPanelFrameBase::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
		World->GetTimerManager().ClearTimer(ToastTimer);
	}
	RefreshTimer.Invalidate();
	ToastTimer.Invalidate();
	Super::NativeDestruct();
}
