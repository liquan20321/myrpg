#include "AI/RPGBossEncounterSubsystem.h"
#include "AI/RPGBossEnemy.h"

void URPGBossEncounterSubsystem::UnregisterBoss(ARPGBossEnemy* Boss)
{
	if (!Boss)
	{
		return;
	}

	if (ActiveBoss.Get() == Boss)
	{
		ActiveBoss.Reset();
		bActiveBossPendingFadeOut = false;
	}

	OnBossUnregistered.Broadcast(Boss);
}

void URPGBossEncounterSubsystem::NotifyBossEngaged(ARPGBossEnemy* Boss)
{
	if (!IsValid(Boss) || Boss->GetHealth() <= 0.f)
	{
		return;
	}

	if (ActiveBoss.Get() == Boss && !bActiveBossPendingFadeOut)
	{
		return;
	}

	ActiveBoss = Boss;
	bActiveBossPendingFadeOut = false;
	OnBossEngaged.Broadcast(Boss);
}

void URPGBossEncounterSubsystem::NotifyBossDisengaged(ARPGBossEnemy* Boss)
{
	if (!Boss || ActiveBoss.Get() != Boss || bActiveBossPendingFadeOut)
	{
		return;
	}

	bActiveBossPendingFadeOut = true;
	OnBossDisengaged.Broadcast(Boss);
}

void URPGBossEncounterSubsystem::NotifyBossDied(ARPGBossEnemy* Boss)
{
	if (!Boss)
	{
		return;
	}

	if (ActiveBoss.Get() == Boss)
	{
		bActiveBossPendingFadeOut = true;
	}

	OnBossDied.Broadcast(Boss);
}

void URPGBossEncounterSubsystem::ClearActiveBossIfMatches(ARPGBossEnemy* Boss)
{
	if (!Boss || ActiveBoss.Get() != Boss)
	{
		return;
	}

	ActiveBoss.Reset();
	bActiveBossPendingFadeOut = false;
}
