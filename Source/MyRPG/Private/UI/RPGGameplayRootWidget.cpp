#include "UI/RPGGameplayRootWidget.h"
#include "Input/UIActionBindingHandle.h"
#include "CommonInputTypeEnum.h"

TOptional<FUIInputConfig> URPGGameplayRootWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently);
}