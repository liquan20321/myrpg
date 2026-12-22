
#pragma once

#include "MyRPG.h"
#include "GameFramework/PlayerController.h"
#include "RPGPlayerControllerBase.generated.h"

enum class ERPGDialogChoiceAction : uint8;
class UInventoryPanelBase;
class UShopPanelBase;
class UQuestPanelBase;
class URPGDialogWidgetBase;
class URPGShopComponent;
class URPGInventoryComponent;
class URPGQuestComponent;
class UUserWidget;

UCLASS()
class MYRPG_API ARPGPlayerControllerBase : public APlayerController
{
	GENERATED_BODY()

public:
	ARPGPlayerControllerBase();
	virtual void BeginPlay() override;
	
	//背包
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Inventory)
	TObjectPtr<URPGInventoryComponent> RPGInventoryComponent;

	UFUNCTION(BlueprintPure, Category = Inventory)
	URPGInventoryComponent* GetInventoryComponent() const { return RPGInventoryComponent; }

     //quest
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Quest)
	TObjectPtr<URPGQuestComponent> RPGQuestComponent;

	UFUNCTION(BlueprintPure, Category = Quest)
	URPGQuestComponent* GetQuestComponent() const { return RPGQuestComponent; }

public:
	UFUNCTION(BlueprintCallable, Category = "RPG")
	void Interact();//交互入口

	UFUNCTION(BlueprintCallable, Category = "RPG")
	AActor* FindBestInteractable() const;//交互优先级最高的

	UFUNCTION(BlueprintCallable, Category = "RPG")
	void ToggleInventoryUI();//触发背包UI

	UFUNCTION(BlueprintCallable, Category = "RPG")
	void ToggleQuestUI();//触发任务UI

	UFUNCTION(BlueprintCallable, Category = "RPG")
	void OpenShop(URPGShopComponent* Shop);//打开商店（参数表示为对应能打开的）

	UFUNCTION(BlueprintCallable, Category = "RPG")
	void CloseShop();//关闭，因为商店开的来源不同，所以需要额外定义。
	
	UFUNCTION(BlueprintCallable, Category = "RPG")
	void ForceCloseAllUI();//强制关闭所有UI

	UFUNCTION(BlueprintPure, Category = "RPG")
	bool IsAnyUIOpen() const;//查询是否有UI开着。
	
	void NotifyUIStateChanged();//// 面板可见性改变后调用：只负责把玩家输入/鼠标状态对账到当前面板状态,不会打开或关闭任何面板。
	
	UFUNCTION(BlueprintCallable, Category = "RPG")
	void SetDialogShop(URPGShopComponent* InShop);//通过对话触发的商店。

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG")
	float InteractRadius = 300.0f;//交互范围

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG")
	TSubclassOf<UInventoryPanelBase> InventoryWidgetClass;//背包UI类表现槽

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG")
	TSubclassOf<UShopPanelBase> ShopWidgetClass;//商店UI类表现槽

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG")
	TSubclassOf<UQuestPanelBase> QuestWidgetClass;//任务UI类表现槽

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG")
	TSubclassOf<URPGDialogWidgetBase> DialogWidgetClass;//对话UI表现槽
 //各种UI的默认zorder(或许不应放这？但是暂无经验，就先放这吧)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|UI", meta = (ClampMin = "0"))
	int32 InventoryZOrder = 20;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|UI", meta = (ClampMin = "0"))
	int32 ShopZOrder = 30;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|UI", meta = (ClampMin = "0"))
	int32 QuestZOrder = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|UI", meta = (ClampMin = "0"))
	int32 DialogZOrder = 40;

protected:
	void InitRPGWidgets();//把几个面板提前创建，放在beginplay。

	UFUNCTION()
	void HandleDialogChoiceSelected(ERPGDialogChoiceAction Action);//对话系统回调函数，action表示对应可触发的行为。

	void OpenPanel(UUserWidget* Widget);//打开面板
	void ClosePanel(UUserWidget* Widget);//关闭面板
   //各个系统的实例化指针传入
	UPROPERTY()
	TObjectPtr<UInventoryPanelBase> RPGInventoryWidget;

	UPROPERTY()
	TObjectPtr<UShopPanelBase> RPGShopWidget;

	UPROPERTY()
	TObjectPtr<UQuestPanelBase> RPGQuestWidget;

	UPROPERTY()
	TObjectPtr<URPGDialogWidgetBase> RPGDialogWidget;

	UPROPERTY()
	TObjectPtr<URPGShopComponent> DialogShop;
	
	int32 CountVisibleUIPanels() const;//查询有几个UI开着，只读。
};
