#include "AI/RPGEnemyCombatData.h"

#include "Misc/DataValidation.h"

static bool ValidateMoveEntry(const FRPGEnemyMoveEntry& Move, const FString& Prefix, TSet<FGameplayTag>& SeenTags, FDataValidationContext& Context)
{
	bool bValid = true;
	if (!Move.AbilityTag.IsValid())
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("%s has no AbilityTag"), *Prefix)));
		bValid = false;
	}
	else if (SeenTags.Contains(Move.AbilityTag))
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("%s has duplicate AbilityTag '%s'"), *Prefix, *Move.AbilityTag.ToString())));
		bValid = false;
	}
	else
	{
		SeenTags.Add(Move.AbilityTag);
	}

	if (Move.MinDistance < 0.f || Move.MinDistance > Move.MaxDistance)
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("%s invalid distance range [%.1f, %.1f]"), *Prefix, Move.MinDistance, Move.MaxDistance)));
		bValid = false;
	}
	if (Move.MaxHeightDiff < 0.f)
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("%s invalid MaxHeightDiff (%.1f)"), *Prefix, Move.MaxHeightDiff)));
		bValid = false;
	}
	if (Move.MaxAngleDegrees < 0.f || Move.MaxAngleDegrees > 180.f)
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("%s invalid MaxAngleDegrees (%.1f)"), *Prefix, Move.MaxAngleDegrees)));
		bValid = false;
	}
	if (Move.MinPhase < 1 || Move.MinPhase > Move.MaxPhase)
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("%s invalid phase range [%d, %d]"), *Prefix, Move.MinPhase, Move.MaxPhase)));
		bValid = false;
	}
	return bValid;
}

EDataValidationResult URPGEnemyCombatData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (BaseMoves.Num() == 0)
	{
		Context.AddError(FText::FromString(TEXT("URPGEnemyCombatData: BaseMoves must not be empty")));
		Result = EDataValidationResult::Invalid;
	}

	TSet<FGameplayTag> SeenBaseTags;
	for (int32 Index = 0; Index < BaseMoves.Num(); ++Index)
	{
		const FString Prefix = FString::Printf(TEXT("BaseMoves[%d]"), Index);
		if (!ValidateMoveEntry(BaseMoves[Index], Prefix, SeenBaseTags, Context))
		{
			Result = EDataValidationResult::Invalid;
		}
	}

	if (Phases.Num() > 0)
	{
		if (!FMath::IsNearlyEqual(Phases[0].HealthRatioThreshold, 1.f, 0.001f))
		{
			Context.AddError(FText::FromString(FString::Printf(TEXT("Phases[0] HealthRatioThreshold must be 1.0 (got %.3f)"), Phases[0].HealthRatioThreshold)));
			Result = EDataValidationResult::Invalid;
		}

		float PreviousThreshold = 2.f;
		for (int32 Index = 0; Index < Phases.Num(); ++Index)
		{
			const FRPGEnemyPhaseConfig& Phase = Phases[Index];
			const int32 ExpectedPhaseIndex = Index + 1;
			if (Phase.PhaseIndex != ExpectedPhaseIndex)
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("Phases[%d] PhaseIndex must be %d (got %d)"), Index, ExpectedPhaseIndex, Phase.PhaseIndex)));
				Result = EDataValidationResult::Invalid;
			}

			if (Index > 0 && Phase.HealthRatioThreshold >= PreviousThreshold)
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("Phases[%d] HealthRatioThreshold (%.3f) must be strictly less than previous (%.3f)"), Index, Phase.HealthRatioThreshold, PreviousThreshold)));
				Result = EDataValidationResult::Invalid;
			}
			PreviousThreshold = Phase.HealthRatioThreshold;

			if (Phase.TelegraphTimeScale < 0.1f)
			{
				Context.AddError(FText::FromString(FString::Printf(TEXT("Phases[%d] TelegraphTimeScale must be >= 0.1"), Index)));
				Result = EDataValidationResult::Invalid;
			}

			TSet<FGameplayTag> SeenPhaseTags;
			for (int32 MoveIdx = 0; MoveIdx < Phase.PhaseMoves.Num(); ++MoveIdx)
			{
				const FString Prefix = FString::Printf(TEXT("Phases[%d].PhaseMoves[%d]"), Index, MoveIdx);
				if (!ValidateMoveEntry(Phase.PhaseMoves[MoveIdx], Prefix, SeenPhaseTags, Context))
				{
					Result = EDataValidationResult::Invalid;
				}
			}
		}
	}

	return Result;
}

const FRPGEnemyPhaseConfig* URPGEnemyCombatData::FindPhaseConfigForHealthRatio(float HealthRatio) const
{
	if (Phases.Num() == 0)
	{
		return nullptr;
	}

	const FRPGEnemyPhaseConfig* BestPhase = nullptr;
	for (const FRPGEnemyPhaseConfig& Phase : Phases)
	{
		if (HealthRatio <= Phase.HealthRatioThreshold)
		{
			if (!BestPhase || Phase.PhaseIndex > BestPhase->PhaseIndex)
			{
				BestPhase = &Phase;
			}
		}
	}

	if (!BestPhase)
	{
		for (const FRPGEnemyPhaseConfig& Phase : Phases)
		{
			if (Phase.PhaseIndex == 1)
			{
				return &Phase;
			}
		}
		return &Phases[0];
	}
	return BestPhase;
}

const FRPGEnemyPhaseConfig* URPGEnemyCombatData::FindPhaseConfigByIndex(int32 PhaseIndex) const
{
	for (const FRPGEnemyPhaseConfig& Phase : Phases)
	{
		if (Phase.PhaseIndex == PhaseIndex)
		{
			return &Phase;
		}
	}
	return nullptr;
}

TArray<FRPGEnemyMoveEntry> URPGEnemyCombatData::GetMovesForPhase(int32 PhaseIndex) const
{
	TArray<FRPGEnemyMoveEntry> MergedMoves = BaseMoves;
	const FRPGEnemyPhaseConfig* PhaseConfig = FindPhaseConfigByIndex(PhaseIndex);
	if (!PhaseConfig || PhaseConfig->PhaseMoves.Num() == 0)
	{
		return MergedMoves;
	}

	for (const FRPGEnemyMoveEntry& PhaseMove : PhaseConfig->PhaseMoves)
	{
		bool bReplaced = false;
		for (FRPGEnemyMoveEntry& Existing : MergedMoves)
		{
			if (Existing.AbilityTag == PhaseMove.AbilityTag)
			{
				Existing = PhaseMove;
				bReplaced = true;
				break;
			}
		}
		if (!bReplaced)
		{
			MergedMoves.Add(PhaseMove);
		}
	}
	return MergedMoves;
}
