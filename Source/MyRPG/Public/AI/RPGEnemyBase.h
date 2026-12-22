#pragma once

#include "CoreMinimal.h"
#include "RPGCharacterBase.h"
#include "AI/RPGAITypes.h"
#include "GameplayTagContainer.h"
#include "Quests/RPGKillQuestTargetInterface.h"
#include "RPGEnemyBase.generated.h"

class UBehaviorTree;
class UBlackboardComponent;
class UBlackboardData;
class ARPGEnemyAIController;
class URPGWeaponTraceComponent;
class URPGEnemyCombatData;
class UGameplayEffect;
class URPGEnemyStaggerComponent;

// 继承自 RPGCharacterBase，与玩家角色共用GAS以及两者都有的一些行为.数值与攻击 GA 统一配在 AbilitySets
UCLASS()
class MYRPG_API ARPGEnemyBase : public ARPGCharacterBase, public IRPGKillQuestTargetInterface
{
	GENERATED_BODY()

public:
	ARPGEnemyBase();

	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	UPROPERTY(EditDefaultsOnly, Category = "AI|Combat")
	TObjectPtr<URPGEnemyCombatData> CombatData;

	UPROPERTY(EditDefaultsOnly, Category = "AI|Combat")
	TSoftClassPtr<UGameplayEffect> ResetHealthEffect;

	UPROPERTY(EditAnywhere, Category = "AI|Debug")
	bool bLogAIDebug = false;

	// 玩家击杀敌人的时候按这个加进度。
	UPROPERTY(EditAnywhere, Category = "RPG|Quest")
	FName QuestTargetId;

	virtual FName GetKillQuestTargetId() const override { return QuestTargetId; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|WeaponTrace")
	TObjectPtr<URPGWeaponTraceComponent> WeaponTraceComponent;

	UFUNCTION(BlueprintPure, Category = "RPG|WeaponTrace")
	URPGWeaponTraceComponent* GetWeaponTraceComponent() const { return WeaponTraceComponent; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Stagger")
	TObjectPtr<URPGEnemyStaggerComponent> StaggerComponent;

	UFUNCTION(BlueprintPure, Category = "RPG|Stagger")
	URPGEnemyStaggerComponent* GetStaggerComponent() const { return StaggerComponent; }

	UFUNCTION(BlueprintPure, Category = "AI")
	ERPGEnemyCombatState GetCombatState() const;

	UFUNCTION(BlueprintPure, Category = "AI")
	bool IsReturningHome() const { return GetCombatState() == ERPGEnemyCombatState::ReturningHome; }

	UFUNCTION(BlueprintPure, Category = "AI")
	virtual int32 GetCombatPhase() const { return 1; }

	UFUNCTION(BlueprintPure, Category = "AI")
	virtual float GetAttackPaceScale() const { return 1.f; }

	UFUNCTION(BlueprintPure, Category = "AI")
	virtual FGameplayTag GetPendingPhaseTransitionAbilityTag() const { return FGameplayTag(); }

	UFUNCTION(BlueprintPure, Category = "AI")
	bool HasPhaseTransitionRequest() const { return GetPendingPhaseTransitionAbilityTag().IsValid(); }

	UFUNCTION(BlueprintPure, Category = "AI")
	bool HasPhaseTransitionRequestFor(const FGameplayTag& AbilityTag) const { return AbilityTag.IsValid() && GetPendingPhaseTransitionAbilityTag() == AbilityTag; }

	UFUNCTION(BlueprintCallable, Category = "AI")
	virtual bool ConsumePhaseTransitionRequest(const FGameplayTag& MatchedAbilityTag) { return false; }

	UFUNCTION(BlueprintPure, Category = "AI")
	URPGEnemyCombatData* GetCombatData() const { return CombatData; }

	UFUNCTION(BlueprintPure, Category = "AI")
	float GetHealthRatio() const;

	UFUNCTION(BlueprintPure, Category = "AI")
	bool HasAttackSuperArmor() const;

	UFUNCTION(BlueprintPure, Category = "AI")
	AActor* GetCombatTarget() const;

	UFUNCTION(BlueprintCallable, Category = "AI")
	void SetDetectedTarget(APawn* Target);

	void EnterReturnHomeState();
	void ResetHomeState();

	FVector GetHomeLocation() const { return HomeLocation; }
	bool IsStaggered() const;
	float GetReturnHomeStartTime() const { return ReturnHomeStartTime; }
	bool HasRetriedReturnHomeMove() const { return bReturnHomeMoveRetried; }
	void MarkReturnHomeMoveRetried() { bReturnHomeMoveRetried = true; }

	UFUNCTION(BlueprintPure, Category = "AI|Combat")
	bool HasGrantedAbilityWithTag(const FGameplayTag& AbilityTag) const;

	UFUNCTION(BlueprintCallable, Category = "AI|Combat")
	void CancelAllEnemyAbilities() const;

	UFUNCTION(BlueprintCallable, Category = "AI|Combat")
	void ClearCooldowns();

protected:
	virtual void BeginPlay() override;
	virtual void Die() override;
	virtual void HandleDamage(float DamageAmount, const FHitResult& HitInfo, const struct FGameplayTagContainer& DamageTags, ARPGCharacterBase* InstigatorCharacter, AActor* DamageCauser) override;
	virtual void HandleHealthChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags) override;
	virtual void UpdatePhaseStateOnDamage() {}
	virtual void ResetPhaseState() {}
	virtual void OnEnemyCombatStarted(AActor* Target) {}
	virtual void OnEnemyCombatEnded() {}
	virtual void OnEnemyDied() {}

private:
	FVector HomeLocation = FVector::ZeroVector;
	TWeakObjectPtr<AActor> CombatTarget;
	float ReturnHomeStartTime = 0.f;
	bool bReturnHomeMoveRetried = false;

	UPROPERTY(Transient)
	TSubclassOf<UGameplayEffect> CachedResetHealthEffect;

	void SetCombatState(ERPGEnemyCombatState NewState);
	void PreloadCombatAssets();
	UBlackboardComponent* GetEnemyBlackboard() const;
	void WriteCombatFlagsToBlackboard() const;
	void ClearSelectedAbilityBlackboard(UBlackboardComponent* Blackboard) const;
};
