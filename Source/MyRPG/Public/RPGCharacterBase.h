
#pragma once

#include "MyRPG.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GenericTeamAgentInterface.h"
#include "GameplayTags.h"
#include "Abilities/RPGAbilitySet.h"
#include "RPGCharacterBase.generated.h"

class URPGAbilitySystemComponent;
class URPGAttributeSet;
class URPGAbilitySet;
class URPGEquipmentComponent;
class URPGGameplayAbility;
class UGameplayEffect;
class URPGCombatFeelComponent;
struct FOnAttributeChangeData;

UCLASS()
class MYRPG_API ARPGCharacterBase : public ACharacter, public IAbilitySystemInterface, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:

	ARPGCharacterBase();
	virtual void PossessedBy(AController* NewController) override;//实现在有controller接管后立刻就能获取背包，装备等等信息。
	virtual void UnPossessed() override;//在无controller接管时清空属性（指的是依赖外部的属性，不是指技能这种）。

	UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure)//pure适用于这种蓝图只读取不能改动的。
	virtual float GetHealth() const;
	UFUNCTION(BlueprintPure)
	virtual float GetMaxHealth() const;
	UFUNCTION(BlueprintPure)
	virtual float GetMana() const;
	UFUNCTION(BlueprintPure)
	virtual float GetMaxMana() const;
	UFUNCTION(BlueprintPure)
	virtual float GetMoveSpeed() const;
	UFUNCTION(BlueprintPure)
	virtual int32 GetCharacterLevel() const;
	//
	UFUNCTION(BlueprintCallable)
	virtual bool SetCharacterLevel(int32 NewLevel);//等级系统。

	UFUNCTION(BlueprintCallable, Category = "Abilities")
	bool ActivateAbilitiesWithTags(const FGameplayTagContainer& AbilityTags, bool bAllowRemoteActivation = true);//把tag和技能绑定.
	bool HasActiveAbilityWithTag(const FGameplayTag& AbilityTag) const;

	UFUNCTION(BlueprintPure, Category = "RPG|Death")
	bool IsDead() const;

	UFUNCTION(BlueprintPure, Category = "RPG|Team")
	static bool AreHostile(const ARPGCharacterBase* A, const ARPGCharacterBase* B);

	
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	URPGEquipmentComponent* GetEquipmentComponent() const { return EquipmentComponent; }//蓝图接口，可在蓝图里面调用该函数拿到equipment组件。

	UFUNCTION(BlueprintPure, Category = "RPG|Feel")
	URPGCombatFeelComponent* GetCombatFeelComponent() const { return CombatFeelComponent; }

	URPGAttributeSet* GetAttributeSet() const { return AttributeSet; }

	bool AreAbilitiesInitialized() const { return bAbilitiesInitialized; }//目前该值有构造函数里面，AddStartupGameplayAbilities，RemoveStartupGameplayAbilities三个函数会调用。便捷的返回技能是否配置完成。
	
protected:

	UPROPERTY(EditAnywhere, Category = Abilities)
	int32 CharacterLevel;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	TArray<TObjectPtr<URPGAbilitySet>> AbilitySets;//配置方法：在蓝图类的默认值中添加角色的默认Ability。

	UPROPERTY()
	URPGAbilitySystemComponent* AbilitySystemComponent;

	UPROPERTY()
	URPGAttributeSet* AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Equipment")
	TObjectPtr<URPGEquipmentComponent> EquipmentComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Feel")
	TObjectPtr<URPGCombatFeelComponent> CombatFeelComponent;

	UPROPERTY()
	bool bAbilitiesInitialized;

	bool bAttributeDelegatesBound = false;

	
	TWeakObjectPtr<ARPGCharacterBase> LastDamageInstigator;//最后伤害的来源方，这里用weakObject是为了防止这个伤害的来源方被提前销毁了。
    //以下四行是给蓝图作通知的事件，通知UI变化等等的。
	UFUNCTION(BlueprintImplementableEvent)
	void OnDamaged(float DamageAmount, const FHitResult& HitInfo, const struct FGameplayTagContainer& DamageTags, ARPGCharacterBase* InstigatorCharacter, AActor* DamageCauser);

	UFUNCTION(BlueprintImplementableEvent)
	void OnHealthChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags);

	UFUNCTION(BlueprintImplementableEvent)
	void OnManaChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags);

	UFUNCTION(BlueprintImplementableEvent)
	void OnMoveSpeedChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags);

	//
	UFUNCTION(BlueprintCallable, Category = "RPG|Death")
	virtual void Die();//角色死亡，状态切换
	void MarkDead();
	void FinishDeath();

	UPROPERTY(EditDefaultsOnly, Category = "RPG|Death")
	TSubclassOf<UGameplayEffect> ReviveEffect;

	UFUNCTION(BlueprintCallable, Category = "RPG|Death")
	void Revive(bool bRespawnAtPlayerStart = true);//
	//表现层：给蓝图触发对应的死亡特性。
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Death")
	void OnDied();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Death")
	void OnRevived();//
    // 保证每个GA只授予一遍,只删除一遍的实现层
	virtual void AddStartupGameplayAbilities();

	virtual void RemoveStartupGameplayAbilities();
   //属性变化回调接口
	virtual void HandleDamage(float DamageAmount, const FHitResult& HitInfo, const struct FGameplayTagContainer& DamageTags, ARPGCharacterBase* InstigatorCharacter, AActor* DamageCauser);
	virtual void HandleHealthChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags);
	virtual void HandleManaChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags);
	virtual void HandleMoveSpeedChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags);

	void InitializeAttributeDelegates();
	void OnHealthAttributeChanged(const FOnAttributeChangeData& Data);
	void OnManaAttributeChanged(const FOnAttributeChangeData& Data);
	void OnMoveSpeedAttributeChanged(const FOnAttributeChangeData& Data);

	virtual FGenericTeamId GetGenericTeamId() const override;//阵营分类，用于ai判定

private:
	TArray<struct FRPGAbilitySetGrantedHandles> StartupSetHandles;//记录角色授予的GA,方便回收以及授予。
};
