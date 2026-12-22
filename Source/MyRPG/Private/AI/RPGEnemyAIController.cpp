#include "AI/RPGEnemyAIController.h"
#include "AI/RPGEnemyBase.h"
#include "RPGCharacterBase.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"

ARPGEnemyAIController::ARPGEnemyAIController()
{
	AIPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComponent"));
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
}

void ARPGEnemyAIController::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (AIPerceptionComponent)
	{
		AIPerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(this, &ARPGEnemyAIController::HandleTargetPerceptionUpdated);
		if (SightConfig)
		{
			SightConfig->SightRadius = FMath::Max(0.f, SightRadius);
			SightConfig->LoseSightRadius = FMath::Max(SightConfig->SightRadius, LoseSightRadius);
			SightConfig->PeripheralVisionAngleDegrees = FMath::Clamp(PeripheralVisionAngleDegrees, 0.f, 180.f);
			SightConfig->SetMaxAge(FMath::Max(0.f, SightMaxAge));
			SightConfig->DetectionByAffiliation.bDetectEnemies = true;
			SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
			SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
			AIPerceptionComponent->ConfigureSense(*SightConfig);
			AIPerceptionComponent->SetDominantSense(SightConfig->GetSenseImplementation());
			AIPerceptionComponent->SetSenseEnabled(UAISense_Sight::StaticClass(), bEnableSight);
			AIPerceptionComponent->RequestStimuliListenerUpdate();
		}
	}
}

void ARPGEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ARPGEnemyBase* Enemy = Cast<ARPGEnemyBase>(InPawn);
	if (!Enemy)
	{
		return;
	}

	const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(Enemy);
	SetGenericTeamId(TeamAgent ? TeamAgent->GetGenericTeamId() : FGenericTeamId(1));

	if (AIPerceptionComponent)
	{
		if (Enemy->GetHealth() > 0.f)
		{
			AIPerceptionComponent->SetSenseEnabled(UAISense_Sight::StaticClass(), bEnableSight);
		}
		else
		{
			DisablePerception();
		}
	}

	if (!Enemy->BehaviorTree)
	{
		UE_LOG(LogMyRPG, Warning, TEXT("%s: 身上没有配置 BehaviorTree，行为树未启动"), *GetNameSafe(InPawn));
		return;
	}
	RunBehaviorTree(Enemy->BehaviorTree);
}

void ARPGEnemyAIController::DisablePerception()
{
	if (!AIPerceptionComponent)
	{
		return;
	}
	AIPerceptionComponent->SetSenseEnabled(UAISense_Sight::StaticClass(), false);
	AIPerceptionComponent->ForgetAll();
}

void ARPGEnemyAIController::ClearPerceptionMemory()
{
	if (AIPerceptionComponent)
	{
		AIPerceptionComponent->ForgetAll();
	}
}

void ARPGEnemyAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Stimulus.WasSuccessfullySensed() || Stimulus.Type != UAISense::GetSenseID<UAISense_Sight>())
	{
		return;
	}

	ARPGEnemyBase* Enemy = Cast<ARPGEnemyBase>(GetPawn());
	if (!Enemy || Enemy->GetHealth() <= 0.f)
	{
		return;
	}
	const ERPGEnemyCombatState CombatState = Enemy->GetCombatState();
	if (CombatState != ERPGEnemyCombatState::Idle && CombatState != ERPGEnemyCombatState::InCombat)
	{
		return;
	}

	ARPGCharacterBase* TargetCharacter = Cast<ARPGCharacterBase>(Actor);
	if (!IsValid(TargetCharacter) || TargetCharacter->GetHealth() <= 0.f || !ARPGCharacterBase::AreHostile(Enemy, TargetCharacter))
	{
		return;
	}

		Enemy->SetDetectedTarget(TargetCharacter);
}
