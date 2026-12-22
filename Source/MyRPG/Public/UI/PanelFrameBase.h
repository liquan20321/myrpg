#pragma once

#include "MyRPG.h"
#include "Blueprint/UserWidget.h"
#include "PanelFrameBase.generated.h"

class UBorder;
class UButton;
class UTextBlock;
class UVerticalBox;
class URPGInventoryComponent;

enum class EPanelRefreshDecision : uint8
{
	None,
	Schedule,
	RefreshNow
};

struct FPanelRefreshGate
{
	bool bPending = false;
	bool bScheduled = false;

	EPanelRefreshDecision Request(bool bVisible)
	{
		bPending = true;
		if (!bVisible || bScheduled)
		{
			return EPanelRefreshDecision::None;
		}
		bScheduled = true;
		return EPanelRefreshDecision::Schedule;
	}

	EPanelRefreshDecision OnTimer(bool bVisible)
	{
		bScheduled = false;
		if (!bPending || !bVisible)
		{
			return EPanelRefreshDecision::None;
		}
		bPending = false;
		return EPanelRefreshDecision::RefreshNow;
	}

	EPanelRefreshDecision OnShown()
	{
		bPending = false;
		bScheduled = false;
		return EPanelRefreshDecision::RefreshNow;
	}

	void ResetSchedule()
	{
		bScheduled = false;
	}
};

UCLASS(Abstract)
class MYRPG_API UPanelFrameBase : public UUserWidget
{
	GENERATED_BODY()

public:
	void InitFrame(URPGInventoryComponent* InInventory);

	UFUNCTION(BlueprintCallable, Category = "RPG|UI")
	void SetTitle(FText Title);

	UFUNCTION(BlueprintCallable, Category = "RPG|UI")
	void ShowToast(FText Message);

	void NotifyShown();

	UFUNCTION(BlueprintCallable, Category = "RPG|UI")
	virtual void ClosePanel();

protected:
	void RequestRefresh();
	virtual void RefreshForPanel() {}
	bool IsPanelVisible() const;
	void RefreshGold();

	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> BackgroundBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GoldText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RailBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FooterText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ToastText;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI", meta = (ClampMin = "0.5"))
	float ToastSeconds = 1.5f;

	UPROPERTY()
	TObjectPtr<URPGInventoryComponent> Inventory;

private:
	UFUNCTION()
	void HandleCloseClicked();

	UFUNCTION()
	void HideToast();

	void HandleScheduledRefresh();

	FPanelRefreshGate RefreshGate;
	FTimerHandle ToastTimer;
	FTimerHandle RefreshTimer;
};
