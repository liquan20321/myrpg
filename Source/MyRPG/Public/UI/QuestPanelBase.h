#pragma once

#include "MyRPG.h"
#include "UI/PanelFrameBase.h"
#include "Data/RPGGameData.h"
#include "QuestPanelBase.generated.h"

class UVerticalBox;
class URPGQuestComponent;
class URPGInventoryComponent;
class UQuestCardBase;
class UQuestDetailBase;
class URailEntryBase;

UCLASS(Abstract)
class MYRPG_API UQuestPanelBase : public UPanelFrameBase
{
	GENERATED_BODY()

public:
	void Init(URPGQuestComponent* InQuest, URPGInventoryComponent* InInventory);

protected:
	virtual void RefreshForPanel() override;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TSubclassOf<UQuestCardBase> CardClass;

	UPROPERTY(EditDefaultsOnly, Category = "RPG|UI")
	TSubclassOf<URailEntryBase> RailEntryClass;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> QuestList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UQuestDetailBase> DetailPanel;

private:
	enum class EQuestRail : uint8
	{
		All,
		Main,
		Side
	};

	void BuildRail();
	void MarkRailSelection();
	void RebuildList();
	void PruneSelection();
	void RefreshDetail();
	EQuestRail EntryIdToRail(FName EntryId) const;
	TArray<FRPGQuestDisplay> GetFilteredQuests() const;

	UFUNCTION()
	void HandleQuestChanged(FName QuestId);

	UFUNCTION()
	void HandleQuestFeedback(const FText& Feedback);

	UFUNCTION()
	void HandleRailClicked(FName EntryId);

	UFUNCTION()
	void HandleCardClicked(FName QuestId);

	UFUNCTION()
	void HandleAcceptClicked(FName QuestId);

	UFUNCTION()
	void HandleClaimClicked(FName QuestId);

	UPROPERTY()
	TObjectPtr<URPGQuestComponent> Quest;

	EQuestRail QuestFilter = EQuestRail::All;
	FName SelectedQuestId;
};
