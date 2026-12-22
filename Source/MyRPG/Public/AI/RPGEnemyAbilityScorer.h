#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class URPGEnemyCombatData;

struct FRPGGrantedAbilityCooldownSnapshot
{
	FGameplayTag AbilityTag;
	FGameplayTagContainer CooldownTags;
	bool bOnCooldown = false;
};

struct FRPGAbilityScoreContext
{
	float Distance2D = 0.f;
	float HeightDiff = 0.f;
	float AngleDegrees = 0.f;
	int32 CurrentPhase = 1;
	bool bTargetFleeing = false;
	float ChaseElapsed = 0.f;
	float CloseElapsed = 0.f;
	TArray<FRPGGrantedAbilityCooldownSnapshot> GrantedAbilities;
};

struct FRPGAbilityScoreResult
{
	bool bValid = false;
	FGameplayTag AbilityTag;
	float Score = 0.f;
};

class MYRPG_API FRPGEnemyAbilityScorer
{
public:
	static FRPGAbilityScoreResult SelectBestAbility(const FRPGAbilityScoreContext& Context, const URPGEnemyCombatData* CombatData);
};
