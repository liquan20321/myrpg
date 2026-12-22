
#pragma once

#include "MyRPG.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/RPGGameData.h"
#include "RPGDialogSubsystem.generated.h"

class URPGDialogGraph;

UCLASS()
class MYRPG_API URPGDialogSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRPGDialogStarted);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Dialog")
	FOnRPGDialogStarted OnDialogStarted;//给ui的委托，通知ui显示面板

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRPGDialogNodeChanged, int32, NodeId);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Dialog")
	FOnRPGDialogNodeChanged OnNodeChanged;//UI切换对话人的时候需要此委托。

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRPGDialogTypingChanged, FText, VisibleText, int32, VisibleCount);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Dialog")
	FOnRPGDialogTypingChanged OnTypingChanged;//将文本打到文本框中

	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRPGDialogTypingFinished);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Dialog")
	FOnRPGDialogTypingFinished OnTypingFinished;//字打完了，玩家触发按钮，显示下一条

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRPGDialogChoicePicked, ERPGDialogChoiceAction, Action);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Dialog")
	FOnRPGDialogChoicePicked OnChoiceSelected;//当玩家的选择会触发下一步动作时（比如打开商店）

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRPGDialogEnded, FName, NpcId);
	UPROPERTY(BlueprintAssignable, Category = "RPG|Dialog")
	FOnRPGDialogEnded OnDialogEnded;//关闭面板
	UFUNCTION(BlueprintCallable, Category = "RPG|Dialog")
	void StartDialog(URPGDialogGraph* Graph, FName NpcId);//开始对话。

	UFUNCTION(BlueprintCallable, Category = "RPG|Dialog")
	void ShowNode(int32 NodeId);//跳到对应的对话。

	UFUNCTION(BlueprintCallable, Category = "RPG|Dialog")
	void Advance();

	UFUNCTION(BlueprintCallable, Category = "RPG|Dialog")
	void SelectChoice(int32 ChoiceIndex);

	UFUNCTION(BlueprintCallable, Category = "RPG|Dialog")
	void FinishTyping();

	UFUNCTION(BlueprintCallable, Category = "RPG|Dialog")
	void EndDialog();
	
	UFUNCTION(BlueprintPure, Category = "RPG|Dialog")
	bool GetCurrentNode(FRPGDialogNode& OutNode) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Dialog", meta = (ClampMin = "0.005"))
	float TypingInterval = 0.035f;

	virtual void Deinitialize() override;

private:
	void TypeNextCharacter();


	UPROPERTY()
	TObjectPtr<URPGDialogGraph> ActiveGraph;//对话用的状态图
	TArray<FRPGDialogNode> Nodes;
	FName ActiveNpcId;//对话人

	FTimerHandle TypingTimer;
	FString FullLine;//完整文本
	int32 CurrentNodeId = INDEX_NONE;//当前文本，通过该节点实现跳转下一节点
	int32 VisibleCharacterCount = 0;//当前文本的进度
	bool bIsTyping = false;//是否在逐字播放。
};