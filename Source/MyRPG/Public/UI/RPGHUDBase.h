#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RPGHUDBase.generated.h"

class ARPGBossEnemy;
class URPGBossHealthBarBase;
class URPGBossEncounterSubsystem;

UCLASS(Abstract)
class MYRPG_API URPGHUDBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<URPGBossHealthBarBase> BossHealthBar;

	UFUNCTION(BlueprintPure, Category = "RPG|HUD")
	ARPGBossEnemy* GetCurrentTrackedBoss() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BindEncounterSubsystem();
	void UnbindEncounterSubsystem();
	void ShowForBoss(ARPGBossEnemy* Boss);
	void HandleBossFadeOutFinished(TWeakObjectPtr<ARPGBossEnemy> FadedBoss);

	void HandleBossEngaged(ARPGBossEnemy* Boss);
	void HandleBossDisengaged(ARPGBossEnemy* Boss);
	void HandleBossDied(ARPGBossEnemy* Boss);
	void HandleBossUnregistered(ARPGBossEnemy* Boss);

	TWeakObjectPtr<URPGBossEncounterSubsystem> BoundSubsystem;
	FDelegateHandle EngagedHandle;
	FDelegateHandle DisengagedHandle;
	FDelegateHandle DiedHandle;
	FDelegateHandle UnregisteredHandle;
	FDelegateHandle FadeOutFinishedHandle;
};
