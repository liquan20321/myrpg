#pragma once

#include "MyRPG.h"
#include "Blueprint/UserWidget.h"
#include "Data/RPGGameData.h"
#include "QuestDetailBase.generated.h"

class UTextBlock;
class UVerticalBox;
class UStatRowBase;

UCLASS(Blueprintable)
class MYRPG_API UQuestDetailBase : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetQuest(const FRPGQuestDisplay& InDisplay);
	void Clear();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TSubclassOf<UStatRowBase> StatRowClass;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailTitle;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailStatus;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailDescription;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> ObjectivesBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RewardsBox;

private:
	UStatRowBase* AddRow(UVerticalBox* Box, const FText& Label, const FText& Value);
};
