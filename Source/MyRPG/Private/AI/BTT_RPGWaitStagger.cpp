#include "AI/BTT_RPGWaitStagger.h"
#include "AI/RPGAITypes.h"
#include "AI/RPGEnemyBase.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

static void ClearStaggeredKey(UBehaviorTreeComponent& OwnerComp)
{
	if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
	{
		Blackboard->SetValueAsBool(RPGAIKeys::IsStaggered, false);
	}
}

UBTT_RPGWaitStagger::UBTT_RPGWaitStagger()
{
	bNotifyTick = true;
}

EBTNodeResult::Type UBTT_RPGWaitStagger::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	if (!AIController || !Enemy || !Enemy->IsStaggered())
	{
		ClearStaggeredKey(OwnerComp);
		return EBTNodeResult::Succeeded;
	}

	AIController->StopMovement();
	AIController->ClearFocus(EAIFocusPriority::Gameplay);
	return EBTNodeResult::InProgress;
}

void UBTT_RPGWaitStagger::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	if (!AIController || !Enemy || !Enemy->IsStaggered())
	{
		ClearStaggeredKey(OwnerComp);
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}
