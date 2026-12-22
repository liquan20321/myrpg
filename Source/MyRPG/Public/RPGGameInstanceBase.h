#pragma once

#include "MyRPG.h"
#include "Engine/GameInstance.h"
#include "RPGGameInstanceBase.generated.h"

UCLASS()
class MYRPG_API URPGGameInstanceBase : public UGameInstance
{
	GENERATED_BODY()

public:

	virtual void Init() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Inventory)
	TMap<FPrimaryAssetType, int32> ItemSlotsPerType;

	// 角色死亡广播：Character::Die() 无条件发起，只报告 Victim/Killer；任务目标等业务语义由订阅方自行查询
	FOnRPGCharacterKilledNative OnCharacterKilledNative;

	UFUNCTION(BlueprintCallable, Category = Inventory)
	bool IsValidItemSlot(FRPGItemSlot ItemSlot) const;
};