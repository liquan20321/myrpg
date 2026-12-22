#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTT_RPGChaseTarget.generated.h"

UCLASS()
class MYRPG_API UBTT_RPGChaseTarget : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTT_RPGChaseTarget();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FBTMemory); }
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;

protected:
	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "0"))
	float StopDistanceOverride = 0.f;

	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "-1"))
	float StartDistanceOffsetOverride = -1.f;

private:
	struct FBTMemory
	{
		float RepathRemaining = 0.f;
		FVector LastRepathTargetLocation = FVector::ZeroVector;
		bool bHasLastRepathTargetLocation = false;
		bool bWaitingAtStopDistance = false;
	};

	static FBTMemory* GetMemory(uint8* NodeMemory);
};
