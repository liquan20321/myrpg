#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "GameplayTagContainer.h"
#include "BTS_RPGCombatContext.generated.h"

UCLASS()
class MYRPG_API UBTS_RPGCombatContext : public UBTService
{
	GENERATED_BODY()

public:
	UBTS_RPGCombatContext();

	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FBTMemory); }
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

private:
	struct FBTMemory
	{
		float ChaseStartTime = 0.f;
		float CloseTime = 0.f;
		bool bWasChasing = false;
		FGameplayTag LastLoggedAbilityTag;
		bool bLastLoggedValid = false;
	};

	static FBTMemory* GetMemory(uint8* NodeMemory);
};
