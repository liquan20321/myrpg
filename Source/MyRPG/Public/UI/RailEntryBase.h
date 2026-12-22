#pragma once

#include "MyRPG.h"
#include "Blueprint/UserWidget.h"
#include "RailEntryBase.generated.h"

class UBorder;
class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRailEntryClicked, FName, EntryId);

UCLASS(Blueprintable)
class MYRPG_API URailEntryBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "RPG|UI")
	FRailEntryClicked OnEntryClicked;

	void SetEntry(FName InEntryId, FText InLabel);
	FName GetEntryId() const { return EntryId; }

	void SetSelected(bool bInSelected);
	bool IsSelected() const { return bSelected; }

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> EntryButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EntryLabel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> EntryMark;

private:
	UFUNCTION()
	void HandleButtonClicked();

	FName EntryId;
	bool bSelected = false;
};
