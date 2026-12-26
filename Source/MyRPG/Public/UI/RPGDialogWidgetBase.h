
#pragma once

#include "MyRPG.h"
#include "Blueprint/UserWidget.h"
#include "Data/RPGGameData.h"
#include "UI/PanelFrameBase.h"
#include "RPGDialogWidgetBase.generated.h"

class UCommonButtonBase;
class UImage;
class USoundBase;
class UTextBlock;
class UVerticalBox;
class URPGDialogSubsystem;

UCLASS(Blueprintable)
class MYRPG_API URPGDialogChoiceRowBase : public UUserWidget
{
	GENERATED_BODY()

public:
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRPGChoiceChosen, int32, ChoiceIndex);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Dialog")
	FRPGChoiceChosen OnChosen;

	void Configure(int32 InChoiceIndex, const FText& InText);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> ChoiceButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText;

private:
	UFUNCTION()
	void HandleClicked();

	int32 ChoiceIndex = INDEX_NONE;
};

UCLASS(Abstract)
class MYRPG_API URPGDialogWidgetBase : public UPanelFrameBase
{
	GENERATED_BODY()

public:
	void Init();

protected:
	virtual void NativeOnInitialized() override;
	virtual bool NativeOnHandleBackAction() override;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TSubclassOf<URPGDialogChoiceRowBase> ChoiceRowClass;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TObjectPtr<USoundBase> TypingSound;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TObjectPtr<USoundBase> ClickSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|UI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TypingSoundVolume = 0.12f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|UI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ClickSoundVolume = 0.65f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|UI", meta = (ClampMin = "0"))
	int32 TypingSoundEveryNChars = 2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpeakerNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DialogText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> ChoicePanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ContinueArrow;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> AdvanceButton;

private:
	void RenderNodeStart(const FRPGDialogNode& Node);
	void RenderChoices(const FRPGDialogNode& Node);

	UFUNCTION()
	void HandleDialogStarted();

	UFUNCTION()
	void HandleNodeChanged(int32 NodeId);

	UFUNCTION()
	void HandleTypingChanged(FText VisibleText, int32 VisibleCount);

	UFUNCTION()
	void HandleTypingFinished();

	UFUNCTION()
	void HandleDialogEnded(FName NpcId);

	UFUNCTION()
	void HandleChoiceChosen(int32 ChoiceIndex);

	UFUNCTION()
	void HandleAdvanceClicked();

	UPROPERTY()
	TObjectPtr<URPGDialogSubsystem> Dialog;
};
