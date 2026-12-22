
#pragma once

#include "MyRPG.h"
#include "Components/ActorComponent.h"
#include "RPGInventoryInterface.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GameplayEffectTypes.h"
#include "RPGEquipmentComponent.generated.h"

class ARPGCharacterBase;
class URPGGameplayAbility;
class URPGItem;
class URPGWeaponItem;

UCLASS(ClassGroup = (RPG), meta = (BlueprintSpawnableComponent))
class MYRPG_API URPGEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URPGEquipmentComponent();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Abilities)
	TMap<FRPGItemSlot, TSubclassOf<URPGGameplayAbility>> DefaultSlottedAbilities;//默认能力。

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = Inventory)
	TMap<FRPGItemSlot, FGameplayAbilitySpecHandle> SlottedAbilities;//当前生效的技能槽。

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = Inventory)
	TObjectPtr<URPGWeaponItem> EquippedWeaponItem;//当前装备的武器实例。

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = Inventory)
	TObjectPtr<AActor> EquippedWeaponActor;//武器actor
	
	void OnAbilitiesInitialized();//添加武器技能
	
	void OnAbilitiesUninitialized(bool bRemoveAll);//武器等等变化时动态给予技能
	
	void SetInventorySource(const TScriptInterface<IRPGInventoryInterface>& InSource);//授予。
	
	void ClearInventorySource();//解绑


private:
	void OnItemSlotChanged(FRPGItemSlot ItemSlot, FRPGItemKey Key);//这里的参数是为了契合委托传的，实际上用不到，且为了正确性，这里采用了全量刷新的解法。
	void RefreshSlottedGameplayAbilities();//当槽位变化时刷新GA的调度顺序。
	void FillSlottedAbilitySpecs(TMap<FRPGItemSlot, FGameplayAbilitySpec>& SlottedAbilitySpecs);//根据角色当前武器等等，找出角色应该要添加的GA。
	void AddSlottedGameplayAbilities();//添加角色能学会的所有GA.根据FillSlottedAbilitySpecs函数的结论
	void RemoveSlottedGameplayAbilities(bool bRemoveAll);//移除技能，此处bool为false则针对性移除，为true则全量移除。
	
	
	void RefreshEquippedWeaponVisual();//武器模型刷新
	void RefreshEquippedWeaponEffects();//武器GE刷新。

	ARPGCharacterBase* GetOwnerCharacter() const;
	UPROPERTY()
	TScriptInterface<IRPGInventoryInterface> InventorySource;//通过接口获取背包中的武器。实现解耦。TScriptInterface是给需要被 UE 系统看见的接口引用，一般在声明一个接口变量时使用，而且能同时被c++和蓝图调用。
	//背包组件的两个委托的句柄，ClearInventorySource凭该变量清空。
	FDelegateHandle InventoryUpdateHandle;
	FDelegateHandle InventoryLoadedHandle;
	
	TArray<FActiveGameplayEffectHandle> EquippedWeaponEffectHandles;//移除GE的时候根据该数组里的元素回收，而非全量清除。

	FRPGItemKey EquippedWeaponKey;
};
