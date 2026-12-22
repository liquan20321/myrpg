#include "AI/BTS_RPGCombatContext.h"
#include "AI/RPGAITypes.h"
#include "AI/RPGEnemyBase.h"
#include "GameplayTags.h"
#include "AI/RPGEnemyCombatData.h"
#include "AI/RPGEnemyAbilityScorer.h"
#include "Abilities/RPGAbilitySystemComponent.h"
#include "Abilities/RPGGameplayAbility.h"
#include "RPGCharacterBase.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/World.h"
#include "GameplayAbilitySpec.h"

static FGameplayTag FindMostSpecificEnemyAbilityTag(const FGameplayTagContainer& AssetTags)
{
	static const FGameplayTag AbilityEnemyTag = FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy"));
	FGameplayTag BestTag;
	int32 BestDepth = -1;
	FString BestTagStr;
	for (const FGameplayTag& Tag : AssetTags)
	{
		if (Tag.MatchesTag(AbilityEnemyTag))
		{
			const FString TagStr = Tag.ToString();
			int32 DotCount = 0;
			for (TCHAR Ch : TagStr)
			{
				if (Ch == TEXT('.'))
				{
					++DotCount;
				}
			}
			if (DotCount > BestDepth || (DotCount == BestDepth && TagStr.Len() > BestTagStr.Len()))
			{
				BestDepth = DotCount;
				BestTag = Tag;
				BestTagStr = TagStr;
			}
		}
	}
	return BestTag;
}

UBTS_RPGCombatContext::UBTS_RPGCombatContext()
{
	Interval = 0.1f;
	RandomDeviation = 0.02f;
}

UBTS_RPGCombatContext::FBTMemory* UBTS_RPGCombatContext::GetMemory(uint8* NodeMemory)
{
	return reinterpret_cast<FBTMemory*>(NodeMemory);
}

void UBTS_RPGCombatContext::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FBTMemory>(NodeMemory, InitType);
}

void UBTS_RPGCombatContext::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	static const FGameplayTag AbilityEnemyTag = FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy"));
	static const FGameplayTag AbilityRoarTag = FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy.Roar"));

	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	AAIController* AIController = OwnerComp.GetAIOwner();
	ARPGEnemyBase* Enemy = AIController ? Cast<ARPGEnemyBase>(AIController->GetPawn()) : nullptr;
	if (!Blackboard || !Enemy)
	{
		return;
	}

	FBTMemory* Memory = GetMemory(NodeMemory);

	Blackboard->SetValueAsBool(RPGAIKeys::HasSelectedAbility, false);
	Blackboard->SetValueAsName(RPGAIKeys::SelectedAbilityTag, NAME_None);
	Blackboard->SetValueAsBool(RPGAIKeys::SelectedAbilityIsPhaseTransition, false);

	if (Enemy->GetCombatState() == ERPGEnemyCombatState::Dead || Enemy->GetHealth() <= 0.f)
	{
		Blackboard->SetValueAsObject(RPGAIKeys::TargetActor, nullptr);
		Blackboard->SetValueAsBool(RPGAIKeys::HasValidTarget, false);
		Blackboard->SetValueAsBool(RPGAIKeys::IsStaggered, false);
		Blackboard->SetValueAsBool(RPGAIKeys::IsReturningHome, false);
		Memory->bWasChasing = false;
		Memory->CloseTime = 0.f;
		Memory->LastLoggedAbilityTag = FGameplayTag();
		Memory->bLastLoggedValid = false;
		return;
	}

	if (Enemy->GetCombatState() == ERPGEnemyCombatState::ReturningHome)
	{
		Blackboard->SetValueAsBool(RPGAIKeys::HasValidTarget, false);
		Blackboard->SetValueAsBool(RPGAIKeys::IsStaggered, Enemy->IsStaggered());
		Blackboard->SetValueAsBool(RPGAIKeys::IsReturningHome, true);
		Memory->bWasChasing = false;
		Memory->CloseTime = 0.f;
		Memory->LastLoggedAbilityTag = FGameplayTag();
		Memory->bLastLoggedValid = false;
		return;
	}

	const URPGEnemyCombatData* CombatData = Enemy->GetCombatData();
	ARPGCharacterBase* ExistingTarget = Cast<ARPGCharacterBase>(Enemy->GetCombatTarget());
	if (IsValid(ExistingTarget))
	{
		const bool bTargetAlive = ExistingTarget->GetHealth() > 0.f && ARPGCharacterBase::AreHostile(Enemy, ExistingTarget);
		const float LeaveDistance = FVector::Distance(Enemy->GetActorLocation(), ExistingTarget->GetActorLocation());
		const float LeaveCombatDistance = CombatData ? CombatData->LeaveCombatDistance : RPGEnemyCombatDefaults::LeaveCombatDistance;
		if (!bTargetAlive || LeaveDistance > LeaveCombatDistance)
		{
			Enemy->EnterReturnHomeState();
			Blackboard->SetValueAsObject(RPGAIKeys::TargetActor, nullptr);
			Blackboard->SetValueAsBool(RPGAIKeys::HasValidTarget, false);
			Blackboard->SetValueAsBool(RPGAIKeys::IsStaggered, Enemy->IsStaggered());
			Blackboard->SetValueAsBool(RPGAIKeys::IsReturningHome, Enemy->IsReturningHome());
			Memory->bWasChasing = false;
			Memory->CloseTime = 0.f;
			Memory->LastLoggedAbilityTag = FGameplayTag();
			Memory->bLastLoggedValid = false;
			return;
		}
	}

	if (Enemy->HasActiveAbilityWithTag(AbilityEnemyTag))
	{
		if (Enemy->HasActiveAbilityWithTag(AbilityRoarTag))
		{
			Memory->CloseTime = 0.f;
		}
		return;
	}

	ARPGCharacterBase* Target = Cast<ARPGCharacterBase>(Enemy->GetCombatTarget());
	const bool bHasValidTarget = IsValid(Target) && Target->GetHealth() > 0.f && ARPGCharacterBase::AreHostile(Enemy, Target);
	const bool bIsStaggered = Enemy->IsStaggered();

	if (!bHasValidTarget)
	{
		Blackboard->SetValueAsObject(RPGAIKeys::TargetActor, nullptr);
		Blackboard->SetValueAsBool(RPGAIKeys::HasValidTarget, false);
		Blackboard->SetValueAsBool(RPGAIKeys::IsStaggered, bIsStaggered);
		Blackboard->SetValueAsBool(RPGAIKeys::IsReturningHome, Enemy->IsReturningHome());
		Memory->bWasChasing = false;
		Memory->CloseTime = 0.f;
		Memory->LastLoggedAbilityTag = FGameplayTag();
		Memory->bLastLoggedValid = false;
		if (Enemy->GetCombatState() == ERPGEnemyCombatState::InCombat)
		{
			Enemy->EnterReturnHomeState();
		}
		return;
	}

	const UWorld* World = Enemy->GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	const float Distance2D = FVector::DistXY(Enemy->GetActorLocation(), Target->GetActorLocation());
	const float HeightDiff = FMath::Abs(Target->GetActorLocation().Z - Enemy->GetActorLocation().Z);
	const float CloseRange = CombatData ? CombatData->CloseRange : 350.f;

	const FVector ToTarget2D = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
	const FVector EnemyForward2D = Enemy->GetActorForwardVector().GetSafeNormal2D();
	const float ForwardDot = (!ToTarget2D.IsNearlyZero() && !EnemyForward2D.IsNearlyZero())
		? FMath::Clamp(FVector::DotProduct(EnemyForward2D, ToTarget2D), -1.f, 1.f)
		: 1.f;
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(ForwardDot));

	if (Distance2D <= CloseRange)
	{
		Memory->CloseTime += DeltaSeconds;
		Memory->bWasChasing = false;
	}
	else
	{
		Memory->CloseTime = 0.f;
		if (!Memory->bWasChasing)
		{
			Memory->bWasChasing = true;
			Memory->ChaseStartTime = Now;
		}
	}

	const float ChaseElapsed = Memory->bWasChasing ? FMath::Max(0.f, Now - Memory->ChaseStartTime) : 0.f;
	const float FleeThreshold = CombatData ? CombatData->FleeSpeedThreshold : 150.f;
	const FVector TargetVelocity = Target->GetVelocity();
	const bool bTargetFleeing = TargetVelocity.SizeSquared2D() > FMath::Square(FleeThreshold)
		&& FVector::DotProduct(ToTarget2D, TargetVelocity.GetSafeNormal2D()) > 0.5f;

	Blackboard->SetValueAsBool(RPGAIKeys::HasValidTarget, true);
	Blackboard->SetValueAsBool(RPGAIKeys::IsStaggered, bIsStaggered);
	Blackboard->SetValueAsBool(RPGAIKeys::IsReturningHome, false);

	if (Enemy->HasPhaseTransitionRequest())
	{
		const FGameplayTag TransitionTag = Enemy->GetPendingPhaseTransitionAbilityTag();
		if (Enemy->HasGrantedAbilityWithTag(TransitionTag))
		{
			Blackboard->SetValueAsBool(RPGAIKeys::HasSelectedAbility, true);
			Blackboard->SetValueAsName(RPGAIKeys::SelectedAbilityTag, TransitionTag.GetTagName());
			Blackboard->SetValueAsBool(RPGAIKeys::SelectedAbilityIsPhaseTransition, true);

			if (Enemy->bLogAIDebug && (!Memory->bLastLoggedValid || Memory->LastLoggedAbilityTag != TransitionTag))
			{
				Memory->bLastLoggedValid = true;
				Memory->LastLoggedAbilityTag = TransitionTag;
				UE_LOG(LogMyRPG, Log, TEXT("%s: selected phase transition ability '%s'"), *Enemy->GetName(), *TransitionTag.ToString());
			}
			return;
		}
	}

	if (!CombatData)
	{
		Memory->LastLoggedAbilityTag = FGameplayTag();
		Memory->bLastLoggedValid = false;
		return;
	}

	FRPGAbilityScoreContext ScoreContext;
	ScoreContext.Distance2D = Distance2D;
	ScoreContext.HeightDiff = HeightDiff;
	ScoreContext.AngleDegrees = AngleDegrees;
	ScoreContext.CurrentPhase = Enemy->GetCombatPhase();
	ScoreContext.bTargetFleeing = bTargetFleeing;
	ScoreContext.ChaseElapsed = ChaseElapsed;
	ScoreContext.CloseElapsed = Memory->CloseTime;

	if (const URPGAbilitySystemComponent* RPGASC = Cast<URPGAbilitySystemComponent>(Enemy->GetAbilitySystemComponent()))
	{
		TSet<FGameplayTag> SeenTags;
		for (const FGameplayAbilitySpec& Spec : RPGASC->GetActivatableAbilities())
		{
			if (!Spec.Ability)
			{
				continue;
			}
			const FGameplayTag AbilityTag = FindMostSpecificEnemyAbilityTag(Spec.Ability->GetAssetTags());
			if (!AbilityTag.IsValid() || SeenTags.Contains(AbilityTag))
			{
				continue;
			}
			SeenTags.Add(AbilityTag);

			FRPGGrantedAbilityCooldownSnapshot Snapshot;
			Snapshot.AbilityTag = AbilityTag;
			if (const FGameplayTagContainer* CooldownTags = Spec.Ability->GetCooldownTags())
			{
				Snapshot.CooldownTags = *CooldownTags;
				for (const FGameplayTag& CooldownTag : Snapshot.CooldownTags)
				{
					if (RPGASC->IsOnTagCooldown(CooldownTag))
					{
						Snapshot.bOnCooldown = true;
						break;
					}
				}
			}
			ScoreContext.GrantedAbilities.Add(Snapshot);
		}
	}

	const FRPGAbilityScoreResult Selected = FRPGEnemyAbilityScorer::SelectBestAbility(ScoreContext, CombatData);
	Blackboard->SetValueAsBool(RPGAIKeys::HasSelectedAbility, Selected.bValid);
	Blackboard->SetValueAsName(RPGAIKeys::SelectedAbilityTag, Selected.bValid ? Selected.AbilityTag.GetTagName() : NAME_None);

	if (Enemy->bLogAIDebug && (Selected.bValid != Memory->bLastLoggedValid || Selected.AbilityTag != Memory->LastLoggedAbilityTag))
	{
		Memory->bLastLoggedValid = Selected.bValid;
		Memory->LastLoggedAbilityTag = Selected.AbilityTag;
		UE_LOG(LogMyRPG, Log, TEXT("%s: selected ability '%s' (score %.2f, dist %.0f, phase %d)"),
			*Enemy->GetName(),
			Selected.bValid ? *Selected.AbilityTag.ToString() : TEXT("None"),
			Selected.Score,
			Distance2D,
			Enemy->GetCombatPhase());
	}
}
