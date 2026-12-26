#pragma once

#include "MyRPG.h"
#include "Blueprint/UserWidget.h"
#include "Data/RPGGameData.h"
#include "QuestCardBase.generated.h"

class UBorder;
class UCommonButtonBase;
class UTextBlock;
class UVerticalBox;
class UStatRowBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FQuestCardClicked, FName, QuestId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FQuestAcceptClicked, FName, QuestId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FQuestClaimClicked, FName, QuestId);

UCLASS(Blueprintable)
class MYRPG_API UQuestCardBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "RPG|Quest")
	FQuestCardClicked OnCardClicked;

	UPROPERTY(BlueprintAssignable, Category = "RPG|Quest")
	FQuestAcceptClicked OnAcceptClicked;

	UPROPERTY(BlueprintAssignable, Category = "RPG|Quest")
	FQuestClaimClicked OnClaimClicked;

	void Configure(const FRPGQuestDisplay& InDisplay);
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Quest")
	void OnSelectedChanged(bool bIsSelected);

	FName GetQuestId() const { return QuestId; }
	bool IsSelected() const { return bSelected; }

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TSubclassOf<UStatRowBase> StatRowClass;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UBorder> CardBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuestNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusChipText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> ObjectivesBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RewardsBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> AcceptButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> ClaimButton;

private:
	UFUNCTION()
	void HandleAcceptClicked();

	UFUNCTION()
	void HandleClaimClicked();

	UStatRowBase* AddRow(UVerticalBox* Box, const FText& Label, const FText& Value);

	FName QuestId;
	bool bSelected = false;
};
