#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTT_RPGWaitStagger.generated.h"

UCLASS()
class MYRPG_API UBTT_RPGWaitStagger : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTT_RPGWaitStagger();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
