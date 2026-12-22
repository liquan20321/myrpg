#include "AI/BTT_RPGActivateEnemyAbility.h"
#include "AI/RPGAITypes.h"
#include "AI/RPGEnemyBase.h"
#include "Abilities/RPGAbilitySystemComponent.h"
#include "Abilities/RPGGameplayAbility.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/World.h"
#include "GameplayAbilitySpec.h"

UBTT_RPGActivateEnemyAbility::UBTT_RPGActivateEnemyAbility()
{
	bNotifyTick = true;
}

UBTT_RPGActivateEnemyAbility::FBTMemory* UBTT_RPGActivateEnemyAbility::GetMemory(uint8* NodeMemory)
{
	return reinterpret_cast<FBTMemory*>(NodeMemory);
}

void UBTT_RPGActivateEnemyAbility::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FBTMemory>(NodeMemory, InitType);
}

void UBTT_RPGActivateEnemyAbility::ClearSelectionKeys(UBlackboardComponent* Blackboard)
{
	if (!Blackboard)
	{
		return;
	}
	Blackboard->SetValueAsBool(RPGAIKeys::HasSelectedAbility, false);
	Blackboard->SetValueAsName(RPGAIKeys::SelectedAbilityTag, NAME_None);
	Blackboard->SetValueAsBool(RPGAIKeys::SelectedAbilityIsPhaseTransition, false);
}

void UBTT_RPGActivateEnemyAbility::CancelAbility(UBehaviorTreeComponent& OwnerComp, const FGameplayTag& Tag) const
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	if (!Enemy || !Tag.IsValid())
	{
		return;
	}
	if (UAbilitySystemComponent* ASC = Enemy->GetAbilitySystemComponent())
	{
		FGameplayTagContainer CancelTags(Tag);
		ASC->CancelAbilities(&CancelTags);
	}
}

void UBTT_RPGActivateEnemyAbility::FinishStateCleanup(UBehaviorTreeComponent& OwnerComp) const
{
	if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
	{
		ClearSelectionKeys(Blackboard);
	}
}

EBTNodeResult::Type UBTT_RPGActivateEnemyAbility::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	FBTMemory* Memory = GetMemory(NodeMemory);
	Memory->ResolvedAbilityTag = FGameplayTag();
	Memory->bResolvedIsPhaseTransition = false;
	Memory->Elapsed = 0.f;

	if (!AIController || !Enemy || !Blackboard || Enemy->IsStaggered() || Enemy->GetHealth() <= 0.f || Enemy->GetCombatState() != ERPGEnemyCombatState::InCombat)
	{
		ClearSelectionKeys(Blackboard);
		return EBTNodeResult::Failed;
	}

	const bool bHasSelection = Blackboard->GetValueAsBool(RPGAIKeys::HasSelectedAbility);
	const FName SelectedTagName = Blackboard->GetValueAsName(RPGAIKeys::SelectedAbilityTag);
	const bool bIsPhaseTransition = Blackboard->GetValueAsBool(RPGAIKeys::SelectedAbilityIsPhaseTransition);
	if (!bHasSelection || SelectedTagName == NAME_None)
	{
		ClearSelectionKeys(Blackboard);
		return EBTNodeResult::Failed;
	}

	const FGameplayTag SelectedTag = FGameplayTag::RequestGameplayTag(SelectedTagName, false);
	if (!SelectedTag.IsValid())
	{
		ClearSelectionKeys(Blackboard);
		return EBTNodeResult::Failed;
	}

	if (bIsPhaseTransition)
	{
		if (!Enemy->HasPhaseTransitionRequestFor(SelectedTag))
		{
			ClearSelectionKeys(Blackboard);
			return EBTNodeResult::Failed;
		}
		if (URPGAbilitySystemComponent* RPGASC = Cast<URPGAbilitySystemComponent>(Enemy->GetAbilitySystemComponent()))
		{
			for (const FGameplayAbilitySpec& Spec : RPGASC->GetActivatableAbilities())
			{
				if (Spec.Ability && Spec.Ability->GetAssetTags().HasTag(SelectedTag))
				{
					if (const FGameplayTagContainer* CooldownTags = Spec.Ability->GetCooldownTags())
					{
						for (const FGameplayTag& CooldownTag : *CooldownTags)
						{
							RPGASC->ClearCooldownsWithTag(CooldownTag);
						}
					}
				}
			}
		}
	}
	else if (const URPGAbilitySystemComponent* RPGASC = Cast<URPGAbilitySystemComponent>(Enemy->GetAbilitySystemComponent()))
	{
		for (const FGameplayAbilitySpec& Spec : RPGASC->GetActivatableAbilities())
		{
			if (Spec.Ability && Spec.Ability->GetAssetTags().HasTag(SelectedTag))
			{
				if (const FGameplayTagContainer* CooldownTags = Spec.Ability->GetCooldownTags())
				{
					for (const FGameplayTag& Tag : *CooldownTags)
					{
						if (RPGASC->IsOnTagCooldown(Tag))
						{
							ClearSelectionKeys(Blackboard);
							return EBTNodeResult::Failed;
						}
					}
				}
			}
		}
	}

	AIController->StopMovement();
	if (AActor* Target = Enemy->GetCombatTarget())
	{
		AIController->SetFocus(Target);
	}

	if (!Enemy->ActivateAbilitiesWithTags(FGameplayTagContainer(SelectedTag)))
	{
		ClearSelectionKeys(Blackboard);
		return EBTNodeResult::Failed;
	}

	Memory->ResolvedAbilityTag = SelectedTag;
	Memory->bResolvedIsPhaseTransition = bIsPhaseTransition;
	Memory->Elapsed = 0.f;
	ClearSelectionKeys(Blackboard);
	return EBTNodeResult::InProgress;
}

void UBTT_RPGActivateEnemyAbility::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	FBTMemory* Memory = GetMemory(NodeMemory);
	if (!AIController || !Enemy)
	{
		FinishStateCleanup(OwnerComp);
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	Memory->Elapsed += DeltaSeconds;
	if (Memory->Elapsed >= WaitTimeout)
	{
		CancelAbility(OwnerComp, Memory->ResolvedAbilityTag);
		FinishStateCleanup(OwnerComp);
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (!Enemy->HasActiveAbilityWithTag(Memory->ResolvedAbilityTag))
	{
		const bool bInterrupted = Enemy->IsStaggered() || Enemy->GetHealth() <= 0.f || Enemy->GetCombatState() != ERPGEnemyCombatState::InCombat;
		if (!bInterrupted && Memory->bResolvedIsPhaseTransition)
		{
			Enemy->ConsumePhaseTransitionRequest(Memory->ResolvedAbilityTag);
		}
		FinishStateCleanup(OwnerComp);
		FinishLatentTask(OwnerComp, bInterrupted ? EBTNodeResult::Failed : EBTNodeResult::Succeeded);
	}
}

EBTNodeResult::Type UBTT_RPGActivateEnemyAbility::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FBTMemory* Memory = GetMemory(NodeMemory);
	CancelAbility(OwnerComp, Memory->ResolvedAbilityTag);
	FinishStateCleanup(OwnerComp);
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}
	return EBTNodeResult::Aborted;
}
