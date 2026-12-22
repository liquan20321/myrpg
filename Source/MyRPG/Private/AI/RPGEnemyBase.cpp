#include "AI/RPGEnemyBase.h"
#include "AI/RPGEnemyAIController.h"
#include "GameplayTags.h"
#include "AI/RPGEnemyCombatData.h"
#include "Combat/RPGWeaponTraceComponent.h"
#include "Combat/RPGEnemyStaggerComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Abilities/RPGAbilitySystemComponent.h"
#include "Abilities/RPGAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "TimerManager.h"

ARPGEnemyBase::ARPGEnemyBase()
{
	AIControllerClass = ARPGEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	WeaponTraceComponent = CreateDefaultSubobject<URPGWeaponTraceComponent>(TEXT("WeaponTraceComponent"));
	StaggerComponent = CreateDefaultSubobject<URPGEnemyStaggerComponent>(TEXT("StaggerComponent"));
	ResetHealthEffect = TSoftClassPtr<UGameplayEffect>(FSoftObjectPath(TEXT("/Game/Ability/Effects/GE_Revive.GE_Revive_C")));
}

ERPGEnemyCombatState ARPGEnemyBase::GetCombatState() const
{
	if (IsDead())
	{
		return ERPGEnemyCombatState::Dead;
	}
	if (AbilitySystemComponent)
	{
		static const FGameplayTag InCombatTag = FGameplayTag::RequestGameplayTag(TEXT("State.Enemy.InCombat"));
		static const FGameplayTag ReturningHomeTag = FGameplayTag::RequestGameplayTag(TEXT("State.Enemy.ReturningHome"));
		if (AbilitySystemComponent->HasMatchingGameplayTag(InCombatTag))
		{
			return ERPGEnemyCombatState::InCombat;
		}
		if (AbilitySystemComponent->HasMatchingGameplayTag(ReturningHomeTag))
		{
			return ERPGEnemyCombatState::ReturningHome;
		}
	}
	return ERPGEnemyCombatState::Idle;
}

void ARPGEnemyBase::SetCombatState(ERPGEnemyCombatState NewState)
{
	if (!AbilitySystemComponent)
	{
		return;
	}
	static const FGameplayTag IdleTag = FGameplayTag::RequestGameplayTag(TEXT("State.Enemy.Idle"));
	static const FGameplayTag InCombatTag = FGameplayTag::RequestGameplayTag(TEXT("State.Enemy.InCombat"));
	static const FGameplayTag ReturningHomeTag = FGameplayTag::RequestGameplayTag(TEXT("State.Enemy.ReturningHome"));
	AbilitySystemComponent->RemoveLooseGameplayTag(IdleTag);
	AbilitySystemComponent->RemoveLooseGameplayTag(InCombatTag);
	AbilitySystemComponent->RemoveLooseGameplayTag(ReturningHomeTag);
	switch (NewState)
	{
	case ERPGEnemyCombatState::Idle:
		AbilitySystemComponent->AddLooseGameplayTag(IdleTag);
		break;
	case ERPGEnemyCombatState::InCombat:
		AbilitySystemComponent->AddLooseGameplayTag(InCombatTag);
		break;
	case ERPGEnemyCombatState::ReturningHome:
		AbilitySystemComponent->AddLooseGameplayTag(ReturningHomeTag);
		break;
	default:
		break;
	}
}

void ARPGEnemyBase::BeginPlay()
{
	Super::BeginPlay();
	HomeLocation = GetActorLocation();
	SetCombatState(ERPGEnemyCombatState::Idle);
	PreloadCombatAssets();
	if (UWorld* World = GetWorld())
	{
		TWeakObjectPtr<ARPGEnemyBase> WeakThis(this);
		World->GetTimerManager().SetTimerForNextTick([WeakThis]()
		{
			ARPGEnemyBase* Enemy = WeakThis.Get();
			if (Enemy && Enemy->GetMoveSpeed() < 50.f)
			{
				UE_LOG(LogMyRPG, Warning, TEXT("%s: MoveSpeed attribute is %.1f, so chase speed will be near zero until a stats effect sets MoveSpeed"), *Enemy->GetName(), Enemy->GetMoveSpeed());
			}
		});
	}
}

void ARPGEnemyBase::Die()
{
	if (IsDead())
	{
		return;
	}
	MarkDead();
	CombatTarget.Reset();

	if (StaggerComponent)
	{
		StaggerComponent->Reset();
		StaggerComponent->ClearStaggerTag();
		StaggerComponent->ClearSuperArmorSources();
	}
	if (ARPGEnemyAIController* AIController = GetController<ARPGEnemyAIController>())
	{
		AIController->DisablePerception();
		AIController->StopMovement();
		AIController->ClearFocus(EAIFocusPriority::Gameplay);
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("EnemyDied"));
		}
		if (UBlackboardComponent* Blackboard = GetEnemyBlackboard())
		{
			Blackboard->SetValueAsObject(RPGAIKeys::TargetActor, nullptr);
			WriteCombatFlagsToBlackboard();
			ClearSelectedAbilityBlackboard(Blackboard);
		}
	}
	else if (AAIController* FallbackAIController = Cast<AAIController>(GetController()))
	{
		FallbackAIController->StopMovement();
		FallbackAIController->ClearFocus(EAIFocusPriority::Gameplay);
		if (UBrainComponent* Brain = FallbackAIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("EnemyDied"));
		}
	}

	OnEnemyDied();
	FinishDeath();
}

void ARPGEnemyBase::HandleDamage(float DamageAmount, const FHitResult& HitInfo, const struct FGameplayTagContainer& DamageTags, ARPGCharacterBase* InstigatorCharacter, AActor* DamageCauser)
{
	Super::HandleDamage(DamageAmount, HitInfo, DamageTags, InstigatorCharacter, DamageCauser);
	if (!IsDead() && GetHealth() > 0.f && IsValid(InstigatorCharacter) && InstigatorCharacter->GetHealth() > 0.f && AreHostile(this, InstigatorCharacter))
	{
		AActor* CurrentTarget = GetCombatTarget();
		const ARPGCharacterBase* CurrentTargetChar = Cast<ARPGCharacterBase>(CurrentTarget);
		if (GetCombatState() != ERPGEnemyCombatState::InCombat || !IsValid(CurrentTargetChar) || CurrentTargetChar->GetHealth() <= 0.f)
		{
			SetDetectedTarget(InstigatorCharacter);
		}
	}
	if (!IsDead() && GetHealth() > 0.f)
	{
		UpdatePhaseStateOnDamage();
		if (StaggerComponent && StaggerComponent->NotifyDamaged(DamageAmount, InstigatorCharacter))
		{
			OnHealthChanged(-DamageAmount, DamageTags);
		}
	}
}

void ARPGEnemyBase::HandleHealthChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags)
{
	if (DeltaValue < 0.f)
	{
		return;
	}
	Super::HandleHealthChanged(DeltaValue, EventTags);
}

float ARPGEnemyBase::GetHealthRatio() const
{
	const float MaxHealth = GetMaxHealth();
	return MaxHealth > 0.f ? GetHealth() / MaxHealth : 0.f;
}

bool ARPGEnemyBase::HasAttackSuperArmor() const
{
	return StaggerComponent && StaggerComponent->HasSuperArmor();
}

AActor* ARPGEnemyBase::GetCombatTarget() const
{
	return CombatTarget.Get();
}

void ARPGEnemyBase::SetDetectedTarget(APawn* Target)
{
	if (IsDead() || GetHealth() <= 0.f)
	{
		return;
	}

	ARPGCharacterBase* TargetCharacter = Cast<ARPGCharacterBase>(Target);
	if (!IsValid(TargetCharacter) || TargetCharacter->GetHealth() <= 0.f || !AreHostile(this, TargetCharacter))
	{
		return;
	}

	const ERPGEnemyCombatState PreviousState = GetCombatState();
	SetCombatState(ERPGEnemyCombatState::InCombat);
	bReturnHomeMoveRetried = false;
	CombatTarget = TargetCharacter;
	if (UBlackboardComponent* Blackboard = GetEnemyBlackboard())
	{
		Blackboard->SetValueAsObject(RPGAIKeys::TargetActor, TargetCharacter);
		WriteCombatFlagsToBlackboard();
	}

	if (bLogAIDebug && PreviousState != ERPGEnemyCombatState::InCombat)
	{
		UE_LOG(LogMyRPG, Log, TEXT("%s: enter combat with %s (dist %.0f)"),
			*GetName(),
			*TargetCharacter->GetName(),
			FVector::Distance(GetActorLocation(), TargetCharacter->GetActorLocation()));
	}

	if (PreviousState != ERPGEnemyCombatState::InCombat)
	{
		OnEnemyCombatStarted(TargetCharacter);
	}
}

void ARPGEnemyBase::PreloadCombatAssets()
{
	if (!ResetHealthEffect.IsNull())
	{
		CachedResetHealthEffect = ResetHealthEffect.LoadSynchronous();
	}
}

UBlackboardComponent* ARPGEnemyBase::GetEnemyBlackboard() const
{
	ARPGEnemyAIController* AIController = GetController<ARPGEnemyAIController>();
	return AIController ? AIController->GetBlackboardComponent() : nullptr;
}

void ARPGEnemyBase::WriteCombatFlagsToBlackboard() const
{
	UBlackboardComponent* Blackboard = GetEnemyBlackboard();
	if (!Blackboard)
	{
		return;
	}
	const bool bDead = IsDead();
	Blackboard->SetValueAsBool(RPGAIKeys::IsStaggered, !bDead && IsStaggered());
	Blackboard->SetValueAsBool(RPGAIKeys::IsReturningHome, IsReturningHome());
	Blackboard->SetValueAsBool(RPGAIKeys::HasValidTarget, !bDead && GetCombatTarget() != nullptr);
}

void ARPGEnemyBase::ClearSelectedAbilityBlackboard(UBlackboardComponent* Blackboard) const
{
	if (!Blackboard)
	{
		return;
	}
	Blackboard->SetValueAsBool(RPGAIKeys::HasSelectedAbility, false);
	Blackboard->SetValueAsName(RPGAIKeys::SelectedAbilityTag, NAME_None);
	Blackboard->SetValueAsBool(RPGAIKeys::SelectedAbilityIsPhaseTransition, false);
}

void ARPGEnemyBase::EnterReturnHomeState()
{
	if (GetCombatState() != ERPGEnemyCombatState::InCombat)
	{
		return;
	}
	SetCombatState(ERPGEnemyCombatState::ReturningHome);
	CombatTarget.Reset();
	bReturnHomeMoveRetried = false;
	if (const UWorld* World = GetWorld())
	{
		ReturnHomeStartTime = World->GetTimeSeconds();
	}

	CancelAllEnemyAbilities();
	if (ARPGEnemyAIController* AIController = GetController<ARPGEnemyAIController>())
	{
		AIController->StopMovement();
		AIController->ClearFocus(EAIFocusPriority::Gameplay);
		AIController->ClearPerceptionMemory();
		if (UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent())
		{
			Blackboard->SetValueAsObject(RPGAIKeys::TargetActor, nullptr);
			WriteCombatFlagsToBlackboard();
			ClearSelectedAbilityBlackboard(Blackboard);
		}
	}

	OnEnemyCombatEnded();
}

void ARPGEnemyBase::ResetHomeState()
{
	if (GetCombatState() != ERPGEnemyCombatState::ReturningHome)
	{
		return;
	}
	SetCombatState(ERPGEnemyCombatState::Idle);
	bReturnHomeMoveRetried = false;
	ReturnHomeStartTime = 0.f;
	ResetPhaseState();

	if (StaggerComponent)
	{
		StaggerComponent->Reset();
	}

	CancelAllEnemyAbilities();
	ClearCooldowns();
	if (StaggerComponent)
	{
		StaggerComponent->ClearStaggerTag();
		StaggerComponent->ClearSuperArmorSources();
	}

	if (ARPGEnemyAIController* AIController = GetController<ARPGEnemyAIController>())
	{
		AIController->ClearPerceptionMemory();
		if (UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent())
		{
			WriteCombatFlagsToBlackboard();
			ClearSelectedAbilityBlackboard(Blackboard);
		}
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (CachedResetHealthEffect)
		{
			FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
			EffectContext.AddSourceObject(this);
			const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(CachedResetHealthEffect, GetCharacterLevel(), EffectContext);
			if (SpecHandle.IsValid())
			{
				ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
		}
		else if (URPGAttributeSet* Attributes = GetAttributeSet())
		{
			UE_LOG(LogMyRPG, Warning, TEXT("%s: ResetHealthEffect is not set, falling back to direct Health reset"), *GetName());
			Attributes->SetHealth(Attributes->GetMaxHealth());
		}
	}
	UE_LOG(LogMyRPG, Log, TEXT("%s: returned home, health and combat state reset"), *GetName());
}

bool ARPGEnemyBase::HasGrantedAbilityWithTag(const FGameplayTag& AbilityTag) const
{
	if (!AbilityTag.IsValid())
	{
		return false;
	}
	if (const UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			if (Spec.Ability && Spec.Ability->GetAssetTags().HasTag(AbilityTag))
			{
				return true;
			}
		}
	}
	return false;
}

void ARPGEnemyBase::CancelAllEnemyAbilities() const
{
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		FGameplayTagContainer CancelTags;
		CancelTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Enemy")));
		ASC->CancelAbilities(&CancelTags);
	}
}

void ARPGEnemyBase::ClearCooldowns()
{
	if (URPGAbilitySystemComponent* RPGASC = Cast<URPGAbilitySystemComponent>(GetAbilitySystemComponent()))
	{
		RPGASC->ClearCooldownsWithTag(FGameplayTag::RequestGameplayTag(TEXT("Cooldown.Ability.Enemy")));
	}
}

bool ARPGEnemyBase::IsStaggered() const
{
	if (IsDead() || GetHealth() <= 0.f)
	{
		return false;
	}
	return StaggerComponent && StaggerComponent->IsStaggered();
}
