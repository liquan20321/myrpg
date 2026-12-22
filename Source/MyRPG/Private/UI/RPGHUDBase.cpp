#include "UI/RPGHUDBase.h"
#include "UI/RPGBossHealthBarBase.h"
#include "AI/RPGBossEncounterSubsystem.h"
#include "AI/RPGBossEnemy.h"
#include "Engine/World.h"

void URPGHUDBase::NativeConstruct()
{
	Super::NativeConstruct();
	if (BossHealthBar)
	{
		FadeOutFinishedHandle = BossHealthBar->OnFadeOutFinished.AddUObject(this, &URPGHUDBase::HandleBossFadeOutFinished);
	}
	BindEncounterSubsystem();

	if (URPGBossEncounterSubsystem* Subsystem = BoundSubsystem.Get())
	{
		if (ARPGBossEnemy* ActiveBoss = Subsystem->GetActiveBoss())
		{
			if (IsValid(ActiveBoss) && (ActiveBoss->GetHealth() > 0.f || Subsystem->IsActiveBossPendingFadeOut()))
			{
				ShowForBoss(ActiveBoss);
				if (Subsystem->IsActiveBossPendingFadeOut() && BossHealthBar)
				{
					BossHealthBar->NotifyBossDisengaged();
				}
			}
		}
	}
}

void URPGHUDBase::NativeDestruct()
{
	UnbindEncounterSubsystem();
	if (BossHealthBar)
	{
		BossHealthBar->OnFadeOutFinished.Remove(FadeOutFinishedHandle);
	}
	FadeOutFinishedHandle.Reset();
	Super::NativeDestruct();
}

ARPGBossEnemy* URPGHUDBase::GetCurrentTrackedBoss() const
{
	return BossHealthBar ? BossHealthBar->GetTrackedBoss() : nullptr;
}

void URPGHUDBase::BindEncounterSubsystem()
{
	UnbindEncounterSubsystem();

	UWorld* World = GetWorld();
	URPGBossEncounterSubsystem* Subsystem = World ? World->GetSubsystem<URPGBossEncounterSubsystem>() : nullptr;
	if (!Subsystem)
	{
		return;
	}

	BoundSubsystem = Subsystem;
	EngagedHandle = Subsystem->OnBossEngaged.AddUObject(this, &URPGHUDBase::HandleBossEngaged);
	DisengagedHandle = Subsystem->OnBossDisengaged.AddUObject(this, &URPGHUDBase::HandleBossDisengaged);
	DiedHandle = Subsystem->OnBossDied.AddUObject(this, &URPGHUDBase::HandleBossDied);
	UnregisteredHandle = Subsystem->OnBossUnregistered.AddUObject(this, &URPGHUDBase::HandleBossUnregistered);
}

void URPGHUDBase::UnbindEncounterSubsystem()
{
	if (URPGBossEncounterSubsystem* Subsystem = BoundSubsystem.Get())
	{
		Subsystem->OnBossEngaged.Remove(EngagedHandle);
		Subsystem->OnBossDisengaged.Remove(DisengagedHandle);
		Subsystem->OnBossDied.Remove(DiedHandle);
		Subsystem->OnBossUnregistered.Remove(UnregisteredHandle);
	}
	EngagedHandle.Reset();
	DisengagedHandle.Reset();
	DiedHandle.Reset();
	UnregisteredHandle.Reset();
	BoundSubsystem.Reset();
}

void URPGHUDBase::ShowForBoss(ARPGBossEnemy* Boss)
{
	if (!IsValid(Boss) || !BossHealthBar)
	{
		return;
	}
	BossHealthBar->Init(Boss);
}

void URPGHUDBase::HandleBossFadeOutFinished(TWeakObjectPtr<ARPGBossEnemy> FadedBoss)
{
	if (ARPGBossEnemy* Boss = FadedBoss.Get())
	{
		if (URPGBossEncounterSubsystem* Subsystem = BoundSubsystem.Get())
		{
			Subsystem->ClearActiveBossIfMatches(Boss);
		}
	}
}

void URPGHUDBase::HandleBossEngaged(ARPGBossEnemy* Boss)
{
	ShowForBoss(Boss);
}

void URPGHUDBase::HandleBossDisengaged(ARPGBossEnemy* Boss)
{
	if (BossHealthBar && BossHealthBar->GetTrackedBoss() == Boss)
	{
		BossHealthBar->NotifyBossDisengaged();
	}
}

void URPGHUDBase::HandleBossDied(ARPGBossEnemy* Boss)
{
	if (BossHealthBar && BossHealthBar->GetTrackedBoss() == Boss)
	{
		BossHealthBar->NotifyBossDisengaged();
	}
}

void URPGHUDBase::HandleBossUnregistered(ARPGBossEnemy* Boss)
{
	if (!BossHealthBar)
	{
		return;
	}
	ARPGBossEnemy* Tracked = BossHealthBar->GetTrackedBoss();
	if (Tracked == Boss || !Tracked || !Boss)
	{
		BossHealthBar->ClearBoss();
	}
}
