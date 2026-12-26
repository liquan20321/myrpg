#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "RPGGameplayRootWidget.generated.h"

UCLASS()
class MYRPG_API URPGGameplayRootWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
};