#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "GameplayTagContainer.h"
#include "BTT_RPGActivateEnemyAbility.generated.h"

UCLASS()
class MYRPG_API UBTT_RPGActivateEnemyAbility : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTT_RPGActivateEnemyAbility();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FBTMemory); }
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;

protected:
	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "0.1"))
	float WaitTimeout = 8.f;

private:
	struct FBTMemory
	{
		FGameplayTag ResolvedAbilityTag;
		bool bResolvedIsPhaseTransition = false;
		float Elapsed = 0.f;
	};

	static FBTMemory* GetMemory(uint8* NodeMemory);
	static void ClearSelectionKeys(UBlackboardComponent* Blackboard);
	void CancelAbility(UBehaviorTreeComponent& OwnerComp, const FGameplayTag& Tag) const;
	void FinishStateCleanup(UBehaviorTreeComponent& OwnerComp) const;
};
