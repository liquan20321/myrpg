#include "UI/PanelFrameBase.h"
#include "RPGPlayerControllerBase.h"
#include "Inventory/RPGInventoryComponent.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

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
		CloseButton->OnClicked.AddUniqueDynamic(this, &UPanelFrameBase::HandleCloseClicked);
	}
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

bool UPanelFrameBase::IsPanelVisible() const
{
	return GetVisibility() == ESlateVisibility::Visible;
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
	if (RefreshGate.Request(IsPanelVisible()) != EPanelRefreshDecision::Schedule)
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
	if (RefreshGate.OnTimer(IsPanelVisible()) == EPanelRefreshDecision::RefreshNow)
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
	SetVisibility(ESlateVisibility::Collapsed);
	if (ARPGPlayerControllerBase* PC = Cast<ARPGPlayerControllerBase>(GetOwningPlayer()))
	{
		PC->NotifyUIStateChanged();
	}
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
