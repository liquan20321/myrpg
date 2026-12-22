
#pragma once

#include "MyRPG.h"
#include "UObject/Interface.h"
#include "RPGInteractableInterface.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class URPGInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

class MYRPG_API IRPGInteractableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "RPG|Interact")
	void Interact(APlayerController* PC);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "RPG|Interact")
	FText GetInteractText() const;
};
