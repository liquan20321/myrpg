#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "RPGRootLayoutBase.generated.h"

class UCommonActivatableWidgetStack;

UCLASS(Abstract)
class MYRPG_API URPGRootLayoutBase : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UCommonActivatableWidgetStack* GetMenuStack() const { return MenuStack; }
	UCommonActivatableWidgetStack* GetModalStack() const { return ModalStack; }

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> MenuStack;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> ModalStack;
};