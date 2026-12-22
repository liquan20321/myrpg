#pragma once

#include "MyRPG.h"
#include "Blueprint/UserWidget.h"
#include "StatRowBase.generated.h"

class UImage;
class UTextBlock;

UCLASS(Blueprintable)
class MYRPG_API UStatRowBase : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetRow(FText Label, FText Value);
	void SetCompleted(bool bInCompleted);

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|UI")
	void OnCompletedChanged(bool bIsCompleted);

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RowLabel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RowValue;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RowDivider;

private:
	bool bCompleted = false;
};
