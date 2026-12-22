#include "UI/RPGBossHealthBarBase.h"

#include "AI/RPGBossEnemy.h"
#include "RPGCharacterBase.h"

void URPGBossHealthBarBase::EnterUnboundState(bool bNotifyUnbound)
{
	const bool bHadBoss = Enemy.IsValid();
	BarState = ERPGBossBarState::Unbound;
	Enemy.Reset();
	FadingBoss.Reset();
	FadeRemaining = -1.f;
	FadeDuration = 1.f;
	GhostHoldRemaining = 0.f;

	if (bNotifyUnbound && bHadBoss)
	{
		BP_OnBossUnbound();
	}
}

void URPGBossHealthBarBase::Init(ARPGBossEnemy* InEnemy)
{
	if (!IsValid(InEnemy))
	{
		ClearBoss();
		return;
	}

	const bool bSwitchingBoss = Enemy.IsValid() && Enemy.Get() != InEnemy;
	if (bSwitchingBoss)
	{
		BP_OnBossUnbound();
	}

	BarState = ERPGBossBarState::Active;
	Enemy = InEnemy;
	FadingBoss.Reset();
	BossTitle = InEnemy->BossTitle;
	HealthRatio = FMath::Clamp(InEnemy->GetHealthRatio(), 0.f, 1.f);
	GhostRatio = HealthRatio;
	GhostHoldRemaining = 0.f;
	FadeRemaining = -1.f;
	FadeDuration = 1.f;
	CurrentPhase = InEnemy->GetCombatPhase();

	BP_OnBossBound(InEnemy);
	BP_OnBossHealthChanged(HealthRatio, CurrentPhase);
}

void URPGBossHealthBarBase::NotifyBossDisengaged()
{
	if (BarState != ERPGBossBarState::Active || !Enemy.IsValid())
	{
		return;
	}

	ARPGBossEnemy* Boss = Enemy.Get();
	const bool bAlive = Boss && Boss->GetHealth() > 0.f;
	BarState = ERPGBossBarState::FadingOut;
	FadingBoss = Boss;
	FadeDuration = FMath::Max(0.01f, bAlive ? DisengageFadeTime : DeathFadeTime);
	FadeRemaining = FadeDuration;
}

void URPGBossHealthBarBase::ClearBoss()
{
	EnterUnboundState(true);
}

void URPGBossHealthBarBase::NativeDestruct()
{
	EnterUnboundState(true);
	Super::NativeDestruct();
}

float URPGBossHealthBarBase::GetFadeOpacity() const
{
	if (BarState == ERPGBossBarState::FadingOut)
	{
		return FMath::Clamp(FadeRemaining / FMath::Max(FadeDuration, KINDA_SMALL_NUMBER), 0.f, 1.f);
	}
	return BarState == ERPGBossBarState::Active ? 1.f : 0.f;
}

void URPGBossHealthBarBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (BarState == ERPGBossBarState::Unbound)
	{
		return;
	}

	const bool bFadingOut = BarState == ERPGBossBarState::FadingOut;
	if (bFadingOut)
	{
		FadeRemaining -= InDeltaTime;
		if (FadeRemaining <= 0.f)
		{
			FinishFadeOut();
			return;
		}
	}

	ARPGBossEnemy* Boss = Enemy.Get();
	if (!Boss)
	{
		if (!bFadingOut)
		{
			EnterUnboundState(true);
		}
		BP_OnBossBarTick(InDeltaTime);
		return;
	}

	const float PreviousRatio = HealthRatio;
	const float TargetRatio = FMath::Clamp(Boss->GetHealthRatio(), 0.f, 1.f);
	const int32 CombatPhase = Boss->GetCombatPhase();
	if (TargetRatio < PreviousRatio)
	{
		GhostHoldRemaining = GhostDelay;
	}
	else if (TargetRatio > PreviousRatio)
	{
		GhostRatio = TargetRatio;
	}
	HealthRatio = TargetRatio;

	if (GhostHoldRemaining > 0.f)
	{
		GhostHoldRemaining -= InDeltaTime;
	}
	else if (GhostRatio > HealthRatio)
	{
		GhostRatio = FMath::Max(HealthRatio, GhostRatio - InDeltaTime / FMath::Max(GhostDrainTime, KINDA_SMALL_NUMBER));
	}

	if (!FMath::IsNearlyEqual(PreviousRatio, HealthRatio) || CombatPhase != CurrentPhase)
	{
		CurrentPhase = CombatPhase;
		BP_OnBossHealthChanged(HealthRatio, CurrentPhase);
	}

	BP_OnBossBarTick(InDeltaTime);
}

void URPGBossHealthBarBase::FinishFadeOut()
{
	const TWeakObjectPtr<ARPGBossEnemy> CompletedBoss = FadingBoss.IsValid() ? FadingBoss : Enemy;
	EnterUnboundState(true);
	BP_OnBossFadeOutFinished();
	OnFadeOutFinished.Broadcast(CompletedBoss);
}
