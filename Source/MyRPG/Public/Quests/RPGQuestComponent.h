
#pragma once

#include "MyRPG.h"
#include "Components/ActorComponent.h"
#include "Data/RPGGameData.h"
#include "RPGQuestComponent.generated.h"

class URPGQuestDefinition;
class URPGInventoryComponent;
class ARPGCharacterBase;

UCLASS(ClassGroup = (RPG), meta = (BlueprintSpawnableComponent))
class MYRPG_API URPGQuestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URPGQuestComponent();
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|State")
	TArray<FRPGQuestRuntime> Runtimes;//任务进度记录
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|State")
	int32 Exp = 0;//任务给的所以经验的累加
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRPGQuestChanged, FName, QuestId);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Event")
	FOnRPGQuestChanged OnQuestChanged;//当任务进度变化时广播一次
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRPGQuestFeedback, const FText&, Feedback);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Event")
	FOnRPGQuestFeedback OnQuestFeedback;//UI层需要显示的文本。

	UFUNCTION(BlueprintPure, Category = "RPG|Quest")
	URPGQuestDefinition* FindQuestDefinition(FName QuestId) const;//通过id取到对应的进度，文本等等。
	UFUNCTION(BlueprintCallable, Category = "RPG|Quest")
	void ResetAllQuests();//测试用，可以把任务进度等等重置
	UFUNCTION(BlueprintCallable, Category = "RPG|Quest")
	bool AcceptQuest(FName QuestId, FText& OutFeedback);//接任务是否接成功，以及接任务的逻辑也在其中。
	UFUNCTION(BlueprintCallable, Category = "RPG|Quest")
	bool ClaimReward(FName QuestId, FText& OutFeedback);//给玩家发奖励。
	
	UFUNCTION(BlueprintCallable, Category = "RPG|Quest")
	bool ReportEvent(ERPGObjectiveType EventType, FName TargetId, int32 Count, FText& OutFeedback);//谁需要这个任务
	UFUNCTION(BlueprintPure, Category = "RPG|Quest")
	TArray<FRPGQuestDisplay> GetVisibleQuests(ERPGQuestCategory Filter) const;//传给uI的，通知什么应该显示。（按主线或者支线分类）
	UFUNCTION(BlueprintPure, Category = "RPG|Quest")
	TArray<FRPGQuestDisplay> GetAllVisibleQuests() const;//同上，不同的是这个是主线加支线的显示。

	UFUNCTION(BlueprintPure, Category = "RPG|Quest")
	bool FindQuestDisplay(FName QuestId, FRPGQuestDisplay& OutDisplay) const;//通过id查到对应的任务，可能用处（暂时为实现）,1，玩家追踪任务时，组件需要找到该任务，2，ui蓝图做增量更新，只更新对应的。

	UFUNCTION(BlueprintCallable, Category = "RPG|Quest")
	void HandleNpcInteract(FName NpcId, bool bOpensDialog);//当玩家与npc对话时，应该发生的。1，npc有complete的任务，则交任务，无

	UFUNCTION()
	void OnDialogEnded(FName NpcId);//结算对话状态，若有跟npc交谈的任务，结束后由该上报。

protected:
	virtual void BeginPlay() override;

private:
	bool AreAllObjectivesComplete(const URPGQuestDefinition& Quest, const FRPGQuestRuntime& Runtime) const;//判断任务是否完成。
	void UnlockDependentQuests(FName CompletedQuestId);//在任务完成后，把前置任务为该任务的后续任务标记为可接。
	void BuildInitialRuntimes();//初始化每个任务，把任务的三个状态初始化上
	URPGInventoryComponent* FindPlayerInventory() const;//拿背包，发奖励要用。
	void BroadcastChange(FName QuestId);//当任务状态变化时广播，

	void HandleCharacterKilled(ARPGCharacterBase* VictimCharacter, ARPGCharacterBase* KillerCharacter);//筛选击杀人是否为本玩家，决定是否报事件，

	FText MakeRemainderText(FName NpcId) const;//ui输出文本。
	FName FindClaimableQuestIdFromNpc(FName NpcId) const;//找该npc的完成的任务

	UPROPERTY()
	TArray<TObjectPtr<URPGQuestDefinition>> Definitions;//存任务组件的指针。
};
