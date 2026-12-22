
#pragma once

#include "MyRPG.h"
#include "RPGInventoryInterface.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class URPGInventoryInterface : public UInterface
{
	GENERATED_BODY()
};

class MYRPG_API IRPGInventoryInterface
{
	GENERATED_BODY()

public:
	
	virtual const TMap<FRPGItemSlot, FRPGItemKey>& GetSlottedItemMap() const = 0;
	
	virtual FOnSlottedItemChangedNative& GetSlottedItemChangedDelegate() = 0;
	
	virtual FOnInventoryLoadedNative& GetInventoryLoadedDelegate() = 0;
};
