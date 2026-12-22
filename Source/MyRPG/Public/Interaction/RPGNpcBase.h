
#pragma once

#include "MyRPG.h"
#include "GameFramework/Character.h"
#include "Data/RPGGameData.h"
#include "Interaction/RPGInteractableInterface.h"
#include "RPGNpcBase.generated.h"

class URPGDialogGraph;
class URPGShopComponent;

UCLASS(Blueprintable)
class MYRPG_API ARPGNpcBase : public ACharacter, public IRPGInteractableInterface
{
	GENERATED_BODY()

public:
	ARPGNpcBase();
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Npc")
	FName NpcId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Npc")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Npc")
	bool bIsMerchant = false;//是否为商人npc，觉得对话后是弹交易还是啥。

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Npc")
	TObjectPtr<URPGDialogGraph> DialogGraph;//对话资产。

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Npc")
	TObjectPtr<URPGShopComponent> Shop;//商店组件，当npc为商人时才显示。
	virtual void Interact_Implementation(APlayerController* PC) override;//RPGInteractableInterface接口类里声明的
	virtual FText GetInteractText_Implementation() const override;//

	
};
