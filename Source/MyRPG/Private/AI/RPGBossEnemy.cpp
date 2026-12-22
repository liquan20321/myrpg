#include "AI/RPGBossEnemy.h"
#include "AI/RPGEnemyCombatData.h"
#include "AI/RPGBossEncounterSubsystem.h"
#include "Engine/World.h"

ARPGBossEnemy::ARPGBossEnemy()
{
	BossTitle = NSLOCTEXT("MyRPG", "EnemyDefaultBossTitle", "BOSS");
}

int32 ARPGBossEnemy::GetCombatPhase() const
{
	if (CombatData && CombatData->Phases.Num() > 0)
	{
		if (const FRPGEnemyPhaseConfig* Phase = CombatData->FindPhaseConfigForHealthRatio(GetHealthRatio()))
		{
			return FMath::Max(1, Phase->PhaseIndex);
		}
	}
	return 1;
}

float ARPGBossEnemy::GetAttackPaceScale() const
{
	if (CombatData && CombatData->Phases.Num() > 0)
	{
		if (const FRPGEnemyPhaseConfig* Phase = CombatData->FindPhaseConfigByIndex(GetCombatPhase()))
		{
			return FMath::Max(0.1f, Phase->TelegraphTimeScale);
		}
	}
	return 1.f;
}

FGameplayTag ARPGBossEnemy::GetPendingPhaseTransitionAbilityTag() const
{
	return PendingPhaseTransitionAbilityTag;
}

bool ARPGBossEnemy::ConsumePhaseTransitionRequest(const FGameplayTag& MatchedAbilityTag)
{
	if (!MatchedAbilityTag.IsValid() || PendingPhaseTransitionAbilityTag != MatchedAbilityTag)
	{
		return false;
	}
	PendingPhaseTransitionAbilityTag = FGameplayTag();
	return true;
}

void ARPGBossEnemy::UpdatePhaseStateOnDamage()
{
	const int32 CurrentPhase = GetCombatPhase();
	if (CurrentPhase <= HighestAnnouncedPhase)
	{
		return;
	}

	const int32 PreviousPhase = HighestAnnouncedPhase;
	HighestAnnouncedPhase = CurrentPhase;

	if (!CombatData)
	{
		return;
	}

	FGameplayTag TriggeredTag;
	for (int32 PhaseIdx = PreviousPhase + 1; PhaseIdx <= CurrentPhase; ++PhaseIdx)
	{
		if (const FRPGEnemyPhaseConfig* PhaseConfig = CombatData->FindPhaseConfigByIndex(PhaseIdx))
		{
			if (PhaseConfig->PhaseTransitionAbilityTag.IsValid())
			{
				TriggeredTag = PhaseConfig->PhaseTransitionAbilityTag;
			}
		}
	}
	if (TriggeredTag.IsValid())
	{
		PendingPhaseTransitionAbilityTag = TriggeredTag;
	}
}

void ARPGBossEnemy::ResetPhaseState()
{
	HighestAnnouncedPhase = 1;
	PendingPhaseTransitionAbilityTag = FGameplayTag();
}

void ARPGBossEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (URPGBossEncounterSubsystem* Subsystem = World->GetSubsystem<URPGBossEncounterSubsystem>())
		{
			Subsystem->UnregisterBoss(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ARPGBossEnemy::OnEnemyCombatStarted(AActor* Target)
{
	Super::OnEnemyCombatStarted(Target);
	if (UWorld* World = GetWorld())
	{
		if (URPGBossEncounterSubsystem* Subsystem = World->GetSubsystem<URPGBossEncounterSubsystem>())
		{
			Subsystem->NotifyBossEngaged(this);
		}
	}
}

void ARPGBossEnemy::OnEnemyCombatEnded()
{
	Super::OnEnemyCombatEnded();
	if (UWorld* World = GetWorld())
	{
		if (URPGBossEncounterSubsystem* Subsystem = World->GetSubsystem<URPGBossEncounterSubsystem>())
		{
			Subsystem->NotifyBossDisengaged(this);
		}
	}
}

void ARPGBossEnemy::OnEnemyDied()
{
	Super::OnEnemyDied();
	if (UWorld* World = GetWorld())
	{
		if (URPGBossEncounterSubsystem* Subsystem = World->GetSubsystem<URPGBossEncounterSubsystem>())
		{
			Subsystem->NotifyBossDied(this);
		}
	}
}
