#include "Quests/RPGQuestState.h"
#include "Data/RPGDataAssets.h"

namespace RPGQuestState
{
	void BuildInitial(
		const TArray<TObjectPtr<URPGQuestDefinition>>& Definitions,
		TArray<FRPGQuestRuntime>& OutRuntimes)
	{
		OutRuntimes.Reset();
		OutRuntimes.Reserve(Definitions.Num());
		for (const TObjectPtr<URPGQuestDefinition>& Def : Definitions)
		{
			if (!Def)
			{
				continue;
			}
			FRPGQuestRuntime Runtime;
			Runtime.QuestId = Def->QuestId;
			Runtime.Status = Def->PrerequisiteQuestId.IsNone() ? ERPGQuestStatus::Available : ERPGQuestStatus::Locked;
			Runtime.Progress.Init(0, Def->Objectives.Num());
			OutRuntimes.Add(Runtime);
		}
	}
}
