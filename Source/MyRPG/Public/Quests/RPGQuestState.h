#pragma once

#include "MyRPG.h"
#include "Data/RPGGameData.h"
//初始状态的设定。
class URPGQuestDefinition;

namespace RPGQuestState
{
	void BuildInitial(
		const TArray<TObjectPtr<URPGQuestDefinition>>& Definitions,
		TArray<FRPGQuestRuntime>& OutRuntimes);
}
