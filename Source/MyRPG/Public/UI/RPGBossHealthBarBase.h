#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RPGBossHealthBarBase.generated.h"

class ARPGBossEnemy;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnRPGBossHealthBarFadeOutFinished, TWeakObjectPtr<ARPGBossEnemy>);

UENUM(BlueprintType)
enum class ERPGBossBarState : uint8
{
	Unbound = 0,
	Active = 1,
	FadingOut = 2
};

UCLASS(Blueprintable)
class MYRPG_API URPGBossHealthBarBase : public UUserWidget
{
	GENERATED_BODY()

public:
	void Init(ARPGBossEnemy* InEnemy);

	UFUNCTION(BlueprintCallable, Category = "RPG|BossBar")
	void NotifyBossDisengaged();

	UFUNCTION(BlueprintCallable, Category = "RPG|BossBar")
	void ClearBoss();

	UFUNCTION(BlueprintPure, Category = "RPG|BossBar")
	ARPGBossEnemy* GetTrackedBoss() const { return Enemy.Get(); }

	UFUNCTION(BlueprintPure, Category = "RPG|BossBar")
	bool IsFadingOut() const { return BarState == ERPGBossBarState::FadingOut; }

	UFUNCTION(BlueprintPure, Category = "RPG|BossBar")
	ERPGBossBarState GetBarState() const { return BarState; }

	UFUNCTION(BlueprintPure, Category = "RPG|BossBar")
	FText GetBossTitle() const { return BossTitle; }

	UFUNCTION(BlueprintPure, Category = "RPG|BossBar")
	float GetHealthRatio() const { return HealthRatio; }

	UFUNCTION(BlueprintPure, Category = "RPG|BossBar")
	float GetGhostRatio() const { return GhostRatio; }

	UFUNCTION(BlueprintPure, Category = "RPG|BossBar")
	int32 GetBossPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure, Category = "RPG|BossBar")
	float GetFadeOpacity() const;

	FOnRPGBossHealthBarFadeOutFinished OnFadeOutFinished;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|BossBar")
	FText BossTitle;

	UPROPERTY(EditAnywhere, Category = "RPG|BossBar", meta = (ClampMin = "0"))
	float GhostDelay = 0.5f;

	UPROPERTY(EditAnywhere, Category = "RPG|BossBar", meta = (ClampMin = "0.01"))
	float GhostDrainTime = 0.6f;

	UPROPERTY(EditAnywhere, Category = "RPG|BossBar", meta = (ClampMin = "0"))
	float DisengageFadeTime = 0.5f;

	UPROPERTY(EditAnywhere, Category = "RPG|BossBar", meta = (ClampMin = "0"))
	float DeathFadeTime = 2.f;

protected:
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|BossBar")
	void BP_OnBossBound(ARPGBossEnemy* InBoss);

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|BossBar")
	void BP_OnBossUnbound();

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|BossBar")
	void BP_OnBossHealthChanged(float NewHealthRatio, int32 CombatPhase);

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|BossBar")
	void BP_OnBossFadeOutFinished();

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|BossBar")
	void BP_OnBossBarTick(float DeltaTime);

private:
	void EnterUnboundState(bool bNotifyUnbound);
	void FinishFadeOut();

	ERPGBossBarState BarState = ERPGBossBarState::Unbound;
	TWeakObjectPtr<ARPGBossEnemy> Enemy;
	TWeakObjectPtr<ARPGBossEnemy> FadingBoss;

	float HealthRatio = 1.f;
	float GhostRatio = 1.f;
	float GhostHoldRemaining = 0.f;
	float FadeRemaining = -1.f;
	float FadeDuration = 1.f;
	int32 CurrentPhase = 1;
};
