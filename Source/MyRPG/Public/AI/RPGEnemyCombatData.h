#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "RPGEnemyCombatData.generated.h"

namespace RPGEnemyCombatDefaults
{
	inline constexpr float LeaveCombatDistance = 1500.f;
	inline constexpr float ChaseStopDistance = 200.f;
	inline constexpr float ChaseHysteresis = 80.f;
	inline constexpr float ChaseAcceptanceRadius = 20.f;
	inline constexpr float ChaseRepathInterval = 0.5f;
	inline constexpr float ChaseRepathDistance = 100.f;
	inline constexpr float HomeResetRadius = 200.f;
	inline constexpr float ReturnHomeTimeout = 15.f;
}

USTRUCT(BlueprintType)
struct FRPGEnemyMoveEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Move", meta = (Categories = "Ability.Enemy"))
	FGameplayTag AbilityTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Move")
	bool bEnabled = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Range", meta = (ClampMin = "0"))
	float MinDistance = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Range", meta = (ClampMin = "0"))
	float MaxDistance = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Range", meta = (ClampMin = "0"))
	float MaxHeightDiff = 250.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Range", meta = (ClampMin = "0", ClampMax = "180"))
	float MaxAngleDegrees = 180.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "1"))
	int32 MinPhase = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "1"))
	int32 MaxPhase = 99;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score", meta = (ClampMin = "0"))
	float BaseWeight = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score", meta = (ClampMin = "0"))
	float DistanceScoreMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score", meta = (ClampMin = "0"))
	float TargetFleeingBonus = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score", meta = (ClampMin = "0"))
	float ChaseTimeBonus = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score", meta = (ClampMin = "0"))
	float ChaseTimeThreshold = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score", meta = (ClampMin = "0"))
	float CloseTimeBonus = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score", meta = (ClampMin = "0"))
	float CloseTimeThreshold = 4.f;
};

USTRUCT(BlueprintType)
struct FRPGEnemyPhaseConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "1"))
	int32 PhaseIndex = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0.01", ClampMax = "1"))
	float HealthRatioThreshold = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0.1", ClampMax = "2"))
	float TelegraphTimeScale = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (Categories = "Ability.Enemy"))
	FGameplayTag PhaseTransitionAbilityTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase")
	TArray<FRPGEnemyMoveEntry> PhaseMoves;
};

UCLASS(BlueprintType)
class MYRPG_API URPGEnemyCombatData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	TArray<FRPGEnemyMoveEntry> BaseMoves;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	TArray<FRPGEnemyPhaseConfig> Phases;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0"))
	float CloseRange = 350.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0"))
	float FleeSpeedThreshold = 150.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0"))
	float ScoreJitter = 0.15f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0"))
	float MinScoreToSelect = 0.01f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Chase", meta = (ClampMin = "0"))
	float LeaveCombatDistance = RPGEnemyCombatDefaults::LeaveCombatDistance;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Chase", meta = (ClampMin = "0"))
	float ChaseStopDistance = RPGEnemyCombatDefaults::ChaseStopDistance;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Chase", meta = (ClampMin = "0"))
	float ChaseHysteresis = RPGEnemyCombatDefaults::ChaseHysteresis;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Chase", meta = (ClampMin = "0"))
	float ChaseAcceptanceRadius = RPGEnemyCombatDefaults::ChaseAcceptanceRadius;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Chase", meta = (ClampMin = "0.05"))
	float ChaseRepathInterval = RPGEnemyCombatDefaults::ChaseRepathInterval;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Chase", meta = (ClampMin = "0"))
	float ChaseRepathDistance = RPGEnemyCombatDefaults::ChaseRepathDistance;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|ReturnHome", meta = (ClampMin = "0"))
	float HomeResetRadius = RPGEnemyCombatDefaults::HomeResetRadius;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|ReturnHome", meta = (ClampMin = "0"))
	float ReturnHomeTimeout = RPGEnemyCombatDefaults::ReturnHomeTimeout;

	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;

	const FRPGEnemyPhaseConfig* FindPhaseConfigForHealthRatio(float HealthRatio) const;
	const FRPGEnemyPhaseConfig* FindPhaseConfigByIndex(int32 PhaseIndex) const;
	TArray<FRPGEnemyMoveEntry> GetMovesForPhase(int32 PhaseIndex) const;
};
