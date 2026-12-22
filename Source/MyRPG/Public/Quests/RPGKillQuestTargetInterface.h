#pragma once

#include "MyRPG.h"
#include "RPGKillQuestTargetInterface.generated.h"
//当被击杀的时候上报给任务系统id。
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class URPGKillQuestTargetInterface : public UInterface
{
	GENERATED_BODY()
};

class MYRPG_API IRPGKillQuestTargetInterface
{
	GENERATED_BODY()

public:
	virtual FName GetKillQuestTargetId() const = 0;
};
