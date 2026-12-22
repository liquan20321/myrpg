#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RPGBossEncounterSubsystem.generated.h"

class ARPGBossEnemy;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnRPGBossEncounterEvent, ARPGBossEnemy*);

UCLASS()
class MYRPG_API URPGBossEncounterSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	FOnRPGBossEncounterEvent OnBossUnregistered;
	FOnRPGBossEncounterEvent OnBossEngaged;
	FOnRPGBossEncounterEvent OnBossDisengaged;
	FOnRPGBossEncounterEvent OnBossDied;

	void UnregisterBoss(ARPGBossEnemy* Boss);
	void NotifyBossEngaged(ARPGBossEnemy* Boss);
	void NotifyBossDisengaged(ARPGBossEnemy* Boss);
	void NotifyBossDied(ARPGBossEnemy* Boss);
	void ClearActiveBossIfMatches(ARPGBossEnemy* Boss);

	UFUNCTION(BlueprintPure, Category = "RPG|Boss")
	ARPGBossEnemy* GetActiveBoss() const { return ActiveBoss.Get(); }

	UFUNCTION(BlueprintPure, Category = "RPG|Boss")
	bool IsActiveBossPendingFadeOut() const { return bActiveBossPendingFadeOut; }

private:
	TWeakObjectPtr<ARPGBossEnemy> ActiveBoss;
	bool bActiveBossPendingFadeOut = false;
};
