#include "AI/BTT_RPGChaseTarget.h"
#include "AI/RPGAITypes.h"
#include "AI/RPGEnemyBase.h"
#include "AI/RPGEnemyCombatData.h"
#include "RPGCharacterBase.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Navigation/PathFollowingComponent.h"

UBTT_RPGChaseTarget::UBTT_RPGChaseTarget()
{
	bNotifyTick = true;
}

UBTT_RPGChaseTarget::FBTMemory* UBTT_RPGChaseTarget::GetMemory(uint8* NodeMemory)
{
	return reinterpret_cast<FBTMemory*>(NodeMemory);
}

void UBTT_RPGChaseTarget::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FBTMemory>(NodeMemory, InitType);
}

EBTNodeResult::Type UBTT_RPGChaseTarget::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!AIController || !Enemy || !Blackboard || Enemy->IsStaggered())
	{
		return EBTNodeResult::Failed;
	}

	ARPGCharacterBase* Target = Cast<ARPGCharacterBase>(Enemy->GetCombatTarget());
	if (!IsValid(Target) || Target->GetHealth() <= 0.f || !ARPGCharacterBase::AreHostile(Enemy, Target))
	{
		return EBTNodeResult::Failed;
	}

	FBTMemory* Memory = GetMemory(NodeMemory);
	Memory->RepathRemaining = 0.f;
	Memory->LastRepathTargetLocation = FVector::ZeroVector;
	Memory->bHasLastRepathTargetLocation = false;
	Memory->bWaitingAtStopDistance = false;

	if (!Enemy->HasAttackSuperArmor())
	{
		AIController->SetFocus(Target);
	}
	return EBTNodeResult::InProgress;
}

void UBTT_RPGChaseTarget::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!AIController || !Enemy || !Blackboard)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (Enemy->IsStaggered())
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	ARPGCharacterBase* Target = Cast<ARPGCharacterBase>(Enemy->GetCombatTarget());
	const bool bTargetValid = IsValid(Target) && Target->GetHealth() > 0.f && ARPGCharacterBase::AreHostile(Enemy, Target);
	const float LeaveDistance = bTargetValid ? FVector::Distance(Enemy->GetActorLocation(), Target->GetActorLocation()) : -1.f;
	const URPGEnemyCombatData* CombatData = Enemy->GetCombatData();
	const float LeaveCombatDistance = CombatData ? CombatData->LeaveCombatDistance : RPGEnemyCombatDefaults::LeaveCombatDistance;
	if (!bTargetValid || LeaveDistance > LeaveCombatDistance)
	{
		AIController->StopMovement();
		Enemy->EnterReturnHomeState();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (Blackboard->GetValueAsBool(RPGAIKeys::HasSelectedAbility))
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	const float ChaseStopDistance = CombatData ? CombatData->ChaseStopDistance : RPGEnemyCombatDefaults::ChaseStopDistance;
	const float ChaseHysteresis = CombatData ? CombatData->ChaseHysteresis : RPGEnemyCombatDefaults::ChaseHysteresis;
	const float StopDistance = StopDistanceOverride > 0.f ? StopDistanceOverride : ChaseStopDistance;
	const float StartOffset = StartDistanceOffsetOverride >= 0.f ? StartDistanceOffsetOverride : ChaseHysteresis;
	const float Distance2D = FVector::DistXY(Enemy->GetActorLocation(), Target->GetActorLocation());

	FBTMemory* Memory = GetMemory(NodeMemory);
	const bool bWithinStopDistance = Distance2D <= StopDistance;
	const bool bWithinHysteresis = Memory->bWaitingAtStopDistance && Distance2D <= StopDistance + StartOffset;

	if (bWithinStopDistance || bWithinHysteresis)
	{
		AIController->StopMovement();
		if (!Enemy->HasAttackSuperArmor())
		{
			AIController->SetFocus(Target);
		}
		Memory->bWaitingAtStopDistance = true;
		Memory->RepathRemaining = 0.f;
		Memory->bHasLastRepathTargetLocation = false;
		return;
	}

	Memory->bWaitingAtStopDistance = false;

	if (!Enemy->HasAttackSuperArmor())
	{
		AIController->SetFocus(Target);
	}

	Memory->RepathRemaining -= DeltaSeconds;
	if (Memory->RepathRemaining <= 0.f)
	{
		const float ChaseAcceptanceRadius = CombatData ? CombatData->ChaseAcceptanceRadius : RPGEnemyCombatDefaults::ChaseAcceptanceRadius;
		const float ChaseRepathInterval = CombatData ? CombatData->ChaseRepathInterval : RPGEnemyCombatDefaults::ChaseRepathInterval;
		const float ChaseRepathDistance = CombatData ? CombatData->ChaseRepathDistance : RPGEnemyCombatDefaults::ChaseRepathDistance;
		const bool bMoveStopped = AIController->GetMoveStatus() == EPathFollowingStatus::Idle;
		const bool bTargetMoved = Memory->bHasLastRepathTargetLocation
			&& FVector::DistSquared(Target->GetActorLocation(), Memory->LastRepathTargetLocation) > FMath::Square(ChaseRepathDistance);
		if (bMoveStopped || !Memory->bHasLastRepathTargetLocation || bTargetMoved)
		{
			EPathFollowingRequestResult::Type Result = AIController->MoveToActor(Target, ChaseAcceptanceRadius, true, true, true);
			if (Result == EPathFollowingRequestResult::Failed)
			{
				AIController->MoveToActor(Target, ChaseAcceptanceRadius, true, false, true);
			}
			Memory->LastRepathTargetLocation = Target->GetActorLocation();
			Memory->bHasLastRepathTargetLocation = true;
			Memory->RepathRemaining = ChaseRepathInterval;
		}
	}
}

EBTNodeResult::Type UBTT_RPGChaseTarget::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}
	return EBTNodeResult::Aborted;
}
