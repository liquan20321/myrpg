#include "AI/BTT_RPGReturnHome.h"
#include "AI/RPGAITypes.h"
#include "AI/RPGEnemyBase.h"
#include "AI/RPGEnemyCombatData.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/World.h"
#include "Navigation/PathFollowingComponent.h"

UBTT_RPGReturnHome::UBTT_RPGReturnHome()
{
	bNotifyTick = true;
}

EBTNodeResult::Type UBTT_RPGReturnHome::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!AIController || !Enemy || !Blackboard)
	{
		return EBTNodeResult::Failed;
	}

	if (Enemy->GetCombatTarget() != nullptr)
	{
		return EBTNodeResult::Failed;
	}

	AIController->ClearFocus(EAIFocusPriority::Gameplay);
	Blackboard->SetValueAsObject(RPGAIKeys::TargetActor, nullptr);

	const URPGEnemyCombatData* CombatData = Enemy->GetCombatData();
	const float HomeResetRadius = CombatData ? CombatData->HomeResetRadius : RPGEnemyCombatDefaults::HomeResetRadius;
	const float ChaseAcceptanceRadius = CombatData ? CombatData->ChaseAcceptanceRadius : RPGEnemyCombatDefaults::ChaseAcceptanceRadius;
	const FVector HomeLocation = Enemy->GetHomeLocation();
	const bool bAtHome = FVector::DistSquared2D(Enemy->GetActorLocation(), HomeLocation) <= FMath::Square(HomeResetRadius);
	if (bAtHome)
	{
		AIController->StopMovement();
		Enemy->ResetHomeState();
		return EBTNodeResult::Succeeded;
	}

	if (!Enemy->IsReturningHome())
	{
		Enemy->EnterReturnHomeState();
	}

	const float AcceptanceRadius = FMath::Max(ChaseAcceptanceRadius, HomeResetRadius * 0.5f);
	if (AIController->MoveToLocation(HomeLocation, AcceptanceRadius, true, true, false) == EPathFollowingRequestResult::Failed)
	{
		if (AIController->MoveToLocation(HomeLocation, AcceptanceRadius, true, false, false) == EPathFollowingRequestResult::Failed)
		{
			Enemy->MarkReturnHomeMoveRetried();
		}
	}
	return EBTNodeResult::InProgress;
}

void UBTT_RPGReturnHome::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	if (!AIController || !Enemy)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (Enemy->GetCombatTarget() != nullptr)
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	const URPGEnemyCombatData* CombatData = Enemy->GetCombatData();
	const float HomeResetRadius = CombatData ? CombatData->HomeResetRadius : RPGEnemyCombatDefaults::HomeResetRadius;
	const FVector HomeLocation = Enemy->GetHomeLocation();
	const bool bAtHome = FVector::DistSquared2D(Enemy->GetActorLocation(), HomeLocation) <= FMath::Square(HomeResetRadius);
	if (bAtHome || !Enemy->IsReturningHome())
	{
		AIController->StopMovement();
		if (bAtHome)
		{
			Enemy->ResetHomeState();
		}
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	const bool bMoveIdle = AIController->GetMoveStatus() == EPathFollowingStatus::Idle;
	if (bMoveIdle && !Enemy->HasRetriedReturnHomeMove())
	{
		Enemy->MarkReturnHomeMoveRetried();
		const float ChaseAcceptanceRadius = CombatData ? CombatData->ChaseAcceptanceRadius : RPGEnemyCombatDefaults::ChaseAcceptanceRadius;
		const float AcceptanceRadius = FMath::Max(ChaseAcceptanceRadius, HomeResetRadius * 0.5f);
		AIController->MoveToLocation(HomeLocation, AcceptanceRadius, true, false, false);
		return;
	}

	if (const UWorld* World = Enemy->GetWorld())
	{
		const float DistToHome = FVector::Dist2D(Enemy->GetActorLocation(), HomeLocation);
		const float EffectiveSpeed = FMath::Max(100.f, Enemy->GetMoveSpeed());
		const float ReturnHomeTimeout = CombatData ? CombatData->ReturnHomeTimeout : RPGEnemyCombatDefaults::ReturnHomeTimeout;
		const float DynamicTimeout = FMath::Max(ReturnHomeTimeout, (DistToHome / EffectiveSpeed) * 2.5f);
		const bool bTimedOut = World->GetTimeSeconds() - Enemy->GetReturnHomeStartTime() >= DynamicTimeout;
		if (bMoveIdle || bTimedOut)
		{
			Enemy->SetActorLocation(HomeLocation, false, nullptr, ETeleportType::TeleportPhysics);
			AIController->StopMovement();
			Enemy->ResetHomeState();
			FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		}
	}
}

EBTNodeResult::Type UBTT_RPGReturnHome::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}
	return EBTNodeResult::Aborted;
}
