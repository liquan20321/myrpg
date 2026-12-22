#include "AI/RPGEnemyAbilityScorer.h"
#include "AI/RPGEnemyCombatData.h"

static const FRPGGrantedAbilityCooldownSnapshot* FindAbilitySnapshot(const TArray<FRPGGrantedAbilityCooldownSnapshot>& Snapshots, const FGameplayTag& AbilityTag)
{
	for (const FRPGGrantedAbilityCooldownSnapshot& Snapshot : Snapshots)
	{
		if (Snapshot.AbilityTag == AbilityTag)
		{
			return &Snapshot;
		}
	}
	return nullptr;
}

FRPGAbilityScoreResult FRPGEnemyAbilityScorer::SelectBestAbility(const FRPGAbilityScoreContext& Context, const URPGEnemyCombatData* CombatData)
{
	FRPGAbilityScoreResult Result;
	if (!CombatData)
	{
		return Result;
	}

	const TArray<FRPGEnemyMoveEntry> CandidateMoves = CombatData->GetMovesForPhase(Context.CurrentPhase);
	const float JitterRange = FMath::Max(0.f, CombatData->ScoreJitter);

	for (const FRPGEnemyMoveEntry& Move : CandidateMoves)
	{
		if (!Move.bEnabled || !Move.AbilityTag.IsValid())
		{
			continue;
		}
		if (Context.CurrentPhase < Move.MinPhase || Context.CurrentPhase > Move.MaxPhase)
		{
			continue;
		}
		if (Context.Distance2D < Move.MinDistance || Context.Distance2D > Move.MaxDistance)
		{
			continue;
		}
		if (Context.HeightDiff > Move.MaxHeightDiff)
		{
			continue;
		}
		if (Context.AngleDegrees > Move.MaxAngleDegrees)
		{
			continue;
		}

		const FRPGGrantedAbilityCooldownSnapshot* Snapshot = FindAbilitySnapshot(Context.GrantedAbilities, Move.AbilityTag);
		if (!Snapshot || Snapshot->bOnCooldown)
		{
			continue;
		}

		const float RangeSpan = FMath::Max(1.f, Move.MaxDistance - Move.MinDistance);
		const float DistRatio = 1.f - FMath::Clamp((Context.Distance2D - Move.MinDistance) / RangeSpan, 0.f, 1.f);
		float Score = Move.BaseWeight + DistRatio * Move.DistanceScoreMultiplier;

		if (Context.bTargetFleeing)
		{
			Score += Move.TargetFleeingBonus;
		}
		if (Move.ChaseTimeBonus > 0.f && Context.ChaseElapsed >= Move.ChaseTimeThreshold)
		{
			Score += Move.ChaseTimeBonus;
		}
		if (Move.CloseTimeBonus > 0.f && Context.CloseElapsed >= Move.CloseTimeThreshold)
		{
			Score += Move.CloseTimeBonus;
		}
		if (JitterRange > 0.f)
		{
			Score += FMath::FRandRange(0.f, JitterRange);
		}

		if (Score >= CombatData->MinScoreToSelect && (!Result.bValid || Score > Result.Score))
		{
			Result.bValid = true;
			Result.AbilityTag = Move.AbilityTag;
			Result.Score = Score;
		}
	}

	return Result;
}
