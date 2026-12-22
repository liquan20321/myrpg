#pragma once

#include "CoreMinimal.h"
#include "RPGAITypes.generated.h"


UENUM(BlueprintType)
enum class ERPGEnemyCombatState : uint8
{
	Idle = 0 UMETA(DisplayName = "Idle"),
	InCombat = 1 UMETA(DisplayName = "InCombat"),
	ReturningHome = 2 UMETA(DisplayName = "ReturningHome"),
	Dead = 3 UMETA(DisplayName = "Dead")
};

//C++节点与蓝图黑板资产必须一致
namespace RPGAIKeys
{
	inline constexpr const TCHAR* TargetActor = TEXT("TargetActor");
	inline constexpr const TCHAR* HasValidTarget = TEXT("HasValidTarget");
	inline constexpr const TCHAR* IsStaggered = TEXT("IsStaggered");
	inline constexpr const TCHAR* IsReturningHome = TEXT("IsReturningHome");
	inline constexpr const TCHAR* SelectedAbilityTag = TEXT("SelectedAbilityTag");
	inline constexpr const TCHAR* HasSelectedAbility = TEXT("HasSelectedAbility");
	inline constexpr const TCHAR* SelectedAbilityIsPhaseTransition = TEXT("SelectedAbilityIsPhaseTransition");
}
